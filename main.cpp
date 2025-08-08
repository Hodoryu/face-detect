#include <stdio.h>
#include <stdlib.h>
#define __STDC_FORMAT_MACROS
#include <inttypes.h>
#include <stdint.h>
#include <vector>
#include <list>
#include <map>
#include <mutex>
#include <thread>
#include <unistd.h>
#include <string>
#include <functional>
#include <algorithm>
#include <queue>
#include <dirent.h>
#include <atomic>
#include <condition_variable>
#include <iostream>     
#include <sstream>
#include <math.h>

#include "mediadef.hpp"
//#include "sourcei.hpp"
#include "decoderdef.hpp"
#include "decoder_i.hpp"
#include "Inferencei.hpp"
#include "imgproci.hpp"
//#include "postprocess.hpp"
#include "encoderi.hpp"
#include "mis_async.hpp"
using namespace mis_decoder_engin;
using namespace msi_dla_engin;
using namespace mis_g2d_engin;

#include "face_decoder.hpp"
#include "postprocess.hpp"

#include "preprocess.hpp"

#include "pipeline.hpp"
#include "staticnum.h"
#include "cpudecoder.hpp"
#include <httplib.h>
#include "json11.hpp"
#include "metax_json_parse.hh"
#include "base64.h"
#include "command_parser.hpp"
#include "multispdlog.hpp"
#include "pipeline_factory.hpp"
#include "NumCpp.hpp"
#include "similaritytransform.hpp"

using namespace httplib;
using namespace  maca;
using namespace std;

std::atomic<uint64_t> g_picindex=0; 
targetscoreresult ImageInfer(uint8_t *paddr,size_t len,int width,int height, const DstTypeEnum& type)
{
    if(paddr == nullptr || len <= 0) {
        targetscoreresult errorresult;
        LOG_ERROR("ImageInfer func image data is null  or imgdata len:{0}.", len);
        errorresult.errorcode = MX_ERROR_DATA_INVALID;
        return errorresult;
    }

    auto packet =  std::make_shared<PicPacket>(0);
    std::vector<uint8_t> picbuffer(paddr,paddr+len);
    packet->matimg = cv::imdecode(cv::Mat(picbuffer),cv::IMREAD_COLOR); 
    if(packet->matimg.empty())
    {
        targetscoreresult errorresult;
        LOG_ERROR("ImageInfer func image data is Invalid when generate cv::mat by img addr and img len.{0}", len);
        errorresult.errorcode = MX_ERROR_DATA_INVALID;
        return errorresult;
    }

    std::shared_ptr<Pipeline> pipeline = nullptr;
    if(type == DstTypeEnum::DST_TYPE_PERSION){
        pipeline = PipelineFactory::GetPipeline("human");
    }else if(type == DstTypeEnum::DST_TYPE_FACE){
        pipeline = PipelineFactory::GetPipeline("face");
    }else if(type == DstTypeEnum::DST_TYPE_FOUR_WHEELER){
        pipeline = PipelineFactory::GetPipeline("car");
    }else if(type == DstTypeEnum::DST_TYPE_TWO_WHEELER || type == DstTypeEnum::DST_TYPE_THREE_WHEELER){
        pipeline = PipelineFactory::GetPipeline("bicycle");
    }else {
        targetscoreresult errorresult;
        LOG_ERROR("ImageInfer func image type invalid {}.", (int)type);
        errorresult.errorcode = MX_ERROR_PIPELINE_TYPE;
        return errorresult;
    }

    uint64_t pichandl =  g_picindex++;
    std::promise<targetscoreresult> promsp;
    auto result = promsp.get_future();
    pipeline->SetPromise(pichandl,std::move(promsp));

    pipeline->PushJpegPaket(pichandl,packet);
    auto bgrpdata = cpudecoder::ImageQulitypreProcess(packet->matimg,224,224);  
    std::vector<std::shared_ptr<GeneralInput>> inputs;
    inputs.emplace_back(bgrpdata);
    auto metadata = std::make_shared<InputMetadata>();
    metadata->inputindex = pichandl;
    metadata->type = (int)type;
    pipeline->imagequlity_infer->Inferrence(inputs,metadata);
    if(type == DstTypeEnum::DST_TYPE_PERSION){
        auto humanpipeline = (HumanScorePipeline*)pipeline.get();
        auto bgrpdata_facedetect = cpudecoder::ModelPrepost(packet->matimg,320,320); 
        std::vector<std::shared_ptr<GeneralInput>> inputs_face;
        inputs_face.emplace_back(bgrpdata_facedetect);
        humanpipeline->pfacedetect_infer->Inferrence(inputs_face,metadata);
    }else if(type == DstTypeEnum::DST_TYPE_FACE){
        auto facepipeline = (FaceScorePipeline*)pipeline.get();
        auto bgrpdata_face = cpudecoder::ModelPrepost(packet->matimg,112,112); 
        std::vector<std::shared_ptr<GeneralInput>> inputs_face;
        inputs_face.emplace_back(bgrpdata_face);
        facepipeline->facequlity_infer->Inferrence(inputs_face,metadata);

    }else if(type == DstTypeEnum::DST_TYPE_FOUR_WHEELER){
        auto carpipeline = (CarScorePipeline*)pipeline.get();
        auto tuple_bgrpdata = cpudecoder::Letterbox_pre_processing(packet->matimg,640,640);
        metadata->rate =   std::get<1>(tuple_bgrpdata);
        metadata->left =   std::get<2>(tuple_bgrpdata);
        metadata->top =   std::get<3>(tuple_bgrpdata);
        std::vector<std::shared_ptr<GeneralInput>> inputs_car;
        inputs_car.emplace_back(std::get<0>(tuple_bgrpdata));
        if(carpipeline->plate_detectinfer){
            carpipeline->plate_detectinfer->Inferrence(inputs_car, metadata);
        }else if(carpipeline == nullptr || carpipeline->plate_detectinfer == nullptr){
            LOG_ERROR("car detect model infer resouce is nullptr.");
            targetscoreresult result;
            result.type = PipeTypeEnum::PIPELINE_CAR_TYPE;
            result.errorcode = MX_ERROR_MODEL_RESOUCE_NULL;
            CarScoreResultStruct carreuslt;
            result.targetresult.carresult= carreuslt;
            carpipeline->SetResultValue(pichandl, result);
            carpipeline->SetPlateScoreAndLength(pichandl, 0.0f, 0);
        }



    }else if(type == DstTypeEnum::DST_TYPE_TWO_WHEELER || type == DstTypeEnum::DST_TYPE_THREE_WHEELER){
        auto bicyclepipeline = (BicyleScorePipeline*)pipeline.get();
        //nothing todo
    }
    
    return result.get();
}

int BatchProcImage(std::vector<ImageDetectStructSptr>& imgVec, const DstTypeEnum& type, std::vector<ImageQulityResultStructSptr>& resultVec) 
{
    int ret = MX_ERROR_OK;
    for(auto image : imgVec) {
        auto qulityresult = std::make_shared<ImageQulityResultStruct>();
        qulityresult->receivetime = GetLocalTime();
        auto result =  ImageInfer((uint8_t*)image->data.data(), image->dataLength, image->width, image->height, type);
        float area_rate =(float) ((float)(image->height*image->width)/((float)PipelineFactory::GetPipeline("human")->GetVideoResolution()));
        float final_score = 0.0f;
        if(result.type == PipeTypeEnum::PIPELINE_HUMAN_TYPE){
            final_score = GetTargetsScore(TARGET_HUMAN, result.imagescore, area_rate, result.targetresult.humanresult.faceconf,  result.targetresult.humanresult.facequlity);
        }else if(result.type == PipeTypeEnum::PIPELINE_FACE_TYPE){
            final_score = GetTargetsScore(TARGET_FACE, result.imagescore, area_rate, result.targetresult.faceresult.facequlity);
        }else if(result.type == PipeTypeEnum::PIPELINE_CAR_TYPE){
            final_score = GetTargetsScore(TARGET_CAR, result.imagescore, area_rate, result.targetresult.carresult.plateconfidence, result.targetresult.carresult.platelength);
        }else if(result.type == PipeTypeEnum::PIPELINE_BICYCLE_TYPE){
            final_score = GetTargetsScore(TARGET_BICYCLE, result.imagescore, area_rate);
        }else{
            LOG_ERROR("Invalid Image infer type: {}", (int)result.type);
            return MX_ERROR_FAIL;
        }
        qulityresult->score = final_score;
        qulityresult->detecttime = GetLocalTime();
        qulityresult->imageid = image->imageid;
        qulityresult->targettype = image->targettype;
        resultVec.push_back(qulityresult);
    }
    return MX_ERROR_OK;
}

std::vector<ImageQulityResultStructSptr> ProcessImages(std::vector<ImageDetectStructSptr> images)
{
    std::vector<ImageQulityResultStructSptr> resultVec;
    std::vector<ImageDetectStructSptr> faceimgVec;
    std::vector<ImageDetectStructSptr> humanimgVec;
    std::vector<ImageDetectStructSptr> carimgVec;
    std::vector<ImageDetectStructSptr> bicyleimgVec;
    SplitImageType(images, faceimgVec, humanimgVec, carimgVec, bicyleimgVec);
    EXPECT_EQ(BatchProcImage(faceimgVec, DstTypeEnum::DST_TYPE_FACE, resultVec), MX_ERROR_OK);
    EXPECT_EQ(BatchProcImage(humanimgVec, DstTypeEnum::DST_TYPE_PERSION, resultVec), MX_ERROR_OK);
    EXPECT_EQ(BatchProcImage(carimgVec, DstTypeEnum::DST_TYPE_FOUR_WHEELER, resultVec), MX_ERROR_OK);
    EXPECT_EQ(BatchProcImage(bicyleimgVec, DstTypeEnum::DST_TYPE_TWO_WHEELER, resultVec), MX_ERROR_OK);
    return resultVec;
}

void FaceQuityPreProcessFunMat(HumanScorePipeline *ppipeline,cv::Mat cropmage,uint64_t packetindex)
{
    //对齐图像：
    std::vector<MXPoint<float>> landmaks;
    ppipeline->GetFaceLandmaks(packetindex, landmaks);
    cv::Mat dstcvimag;
    std::shared_ptr<GeneralInput> bgrpdata;
    if(landmaks.size()>0)
    {
        MXPoint<float> imgaesize;
        imgaesize.x=112;
        imgaesize.y=112;
        std::vector<MXPoint<float>> outlandmaks;
        dstcvimag = ppipeline->facequlityprepro->align_face(cropmage,imgaesize,landmaks,outlandmaks);
        bgrpdata = cpudecoder::ModelPrepostTobgrP(dstcvimag);
    }
    else{
        bgrpdata = cpudecoder::ModelPrepost(cropmage,112,112); 
    }
    std::vector<std::shared_ptr<GeneralInput>> inputs;
    inputs.emplace_back(bgrpdata);
    auto metadata = std::make_shared<InputMetadata>();
    metadata->inputindex = packetindex;
    metadata->type = DstTypeEnum::DST_TYPE_PERSION;
    ppipeline->facequlity_infer->Inferrence(inputs,metadata);
}


//人脸检测推理回调函数
static void ImageQulityInfercallbackfun(std::shared_ptr<InputMetadata> metadata,std::shared_ptr<MXImage> oriimage,std::vector<std::shared_ptr<OutPutTensorData>> outputdata)
{   
    std::shared_ptr<Pipeline> pipeline = nullptr;
    if(metadata->type == DstTypeEnum::DST_TYPE_PERSION){
        pipeline = PipelineFactory::GetPipeline("human");
    }else if(metadata->type == DstTypeEnum::DST_TYPE_FACE){
        pipeline = PipelineFactory::GetPipeline("face");
    }else if(metadata->type == DstTypeEnum::DST_TYPE_FOUR_WHEELER){
        pipeline = PipelineFactory::GetPipeline("car");
    }else if(metadata->type == DstTypeEnum::DST_TYPE_TWO_WHEELER || metadata->type == DstTypeEnum::DST_TYPE_THREE_WHEELER){
        pipeline = PipelineFactory::GetPipeline("bicycle");
    }
    auto packet = pipeline->FindPacket(metadata->inputindex);
    float *boxdata = (float *)outputdata[0]->Data();
    auto image_score = boxdata[0];
    LOG_DEBUG("=====>ImageQulityInfercallbackfun pic index:{} image score:{}", metadata->inputindex, image_score);
    if(metadata->type == DstTypeEnum::DST_TYPE_PERSION){
        auto humanpipeline = (HumanScorePipeline*)pipeline.get();
        humanpipeline->SetImageQulity(metadata->inputindex, image_score);
    }else if(metadata->type == DstTypeEnum::DST_TYPE_FACE){
        auto facepipeline = (FaceScorePipeline*)pipeline.get();
        facepipeline->SetImageQulity(metadata->inputindex, image_score);
    }else if(metadata->type == DstTypeEnum::DST_TYPE_FOUR_WHEELER){
        auto carpipeline = (CarScorePipeline*)pipeline.get();
        carpipeline->SetImageQulity(metadata->inputindex, image_score);
    }else if(metadata->type == DstTypeEnum::DST_TYPE_TWO_WHEELER || metadata->type == DstTypeEnum::DST_TYPE_THREE_WHEELER){
        auto bicyclepipeline = (BicyleScorePipeline*)pipeline.get();
        bicyclepipeline->SetImageQulity(metadata->inputindex, image_score);
    }
}

//人脸检测推理回调函数
void facecallbackfun(Pipeline *ppipeline,std::shared_ptr<InputMetadata> metadata,std::shared_ptr<MXImage> oriimage,std::vector<std::shared_ptr<OutPutTensorData>> outputdata)
{
    
    auto humanpipeline = (HumanScorePipeline*)ppipeline;
    std::vector<BaseObjectN> outbox;
    if(metadata)
    {
        //cpudecodermetadata* pmeta = (cpudecodermetadata*)metadata.get();
        auto packet = humanpipeline->FindPacket(metadata->inputindex);
        float face_confidence = 0.0f;
        humanpipeline->facedectpp->DoDetection(outputdata,outbox,packet->matimg.cols ,packet->matimg.rows, face_confidence);
        humanpipeline->SetFaceConfidenceScore(metadata->inputindex, face_confidence);
        if((outbox.size() ==0) || ((outbox[0].box.x<0)||(outbox[0].box.y<0)|| (outbox[0].box.w<0) || (outbox[0].box.h<0)
            || (outbox[0].box.x+outbox[0].box.w > packet->matimg.cols) || (outbox[0].box.y+outbox[0].box.h >packet->matimg.rows )))
        {
            //没有人脸或者坐标无效
            LOG_ERROR("face detect model cannot detect face on image or output box coordinate invalid. so no outbox putout.");
            humanpipeline->SetFaceConfidenceScore(metadata->inputindex, 0.0f);
            humanpipeline->SetFaceQulityScore(metadata->inputindex, 0.0f);
        }
        else
        {
            humanpipeline->SetFaceLandmaks(metadata->inputindex, outbox[0].m_point);
            auto cropimg = packet->matimg(cv::Rect((int)outbox[0].box.x,(int)outbox[0].box.y,(int)outbox[0].box.w,(int)outbox[0].box.h));
            mis_cpu_engin::mis_Async::Async(FaceQuityPreProcessFunMat,humanpipeline,cropimg,metadata->inputindex);  
        }

        
    }else{
        LOG_ERROR("facecallbackfun metadata is nullptr.may lead to hang when http request.");
    }
}

//人脸质量 分数推理结果
void faceQulityInfercallbackfun(std::shared_ptr<InputMetadata> metadata,std::shared_ptr<MXImage> oriimage,std::vector<std::shared_ptr<OutPutTensorData>> outputdata)
{
    if(metadata.get() == nullptr){
        LOG_ERROR("face qulity detect model callback func faceQulityInfercallbackfun metadata is nullptr.");
        return;
    }
    float *pscoredata =(float *) outputdata[0]->Data();
    float score = 0.0;
    for(int i=0;i<outputdata[0]->Size();i++ )
    {
        score += pscoredata[i];
    }
    score = score/(float)outputdata[0]->Size();
    if(score<0.101)
    {
        double dscore = score*100;
        score = std::fmod(dscore,10);
    }

    if(metadata->type == DstTypeEnum::DST_TYPE_PERSION){
        auto pipeline = PipelineFactory::GetPipeline("human").get();
        HumanScorePipeline* human_pipeline = (HumanScorePipeline*)pipeline;
        human_pipeline->SetFaceQulityScore(metadata->inputindex, score);
    }else if(metadata->type == DstTypeEnum::DST_TYPE_FACE){
        auto pipeline = PipelineFactory::GetPipeline("face").get();
        FaceScorePipeline* face_pipeline = (FaceScorePipeline*)pipeline;
        face_pipeline->SetFaceQulityScore(metadata->inputindex, score);
    }else {
        LOG_ERROR("ace qulity detect model callback func metadata have Invalid data type , case only face, human img need face qulite infer. errtype:{}", metadata->type);
    }
}

//车辆检测推理
static void CarDetectInfercallbackfun(std::shared_ptr<InputMetadata> metadata,std::shared_ptr<MXImage> oriimage,std::vector<std::shared_ptr<OutPutTensorData>> outputdata)
{
    if(metadata.get() == nullptr){
        LOG_ERROR("car  detect model callback func CarDetectInfercallbackfun metadata is nullptr.");
        return;
    }

    auto pipeline = PipelineFactory::GetPipeline("car").get();
    CarScorePipeline* car_pipeline = (CarScorePipeline*)pipeline;
    
    float *pscoredata =(float *) outputdata[0]->Data();
    size_t datalen = outputdata[0]->Size();
    
    std::vector<BaseObjectN> confoutbox;
    for(int i = 0; i < outputdata[0]->Size(); i +=15){
        //先还原坐标
        if(pscoredata[i+4] < 0.5){
            continue;
        }
        pscoredata[i+13] = pscoredata[i+13] * pscoredata[i+4];
        pscoredata[i+14] = pscoredata[i+14] * pscoredata[i+4];
        if(pscoredata[i+4] > 0.5) {
            BaseObjectN bbox;
            bbox.box.w=pscoredata[i+2];
            bbox.box.h= pscoredata[i+3];
            bbox.box.x=pscoredata[i] - bbox.box.w*0.5;///inputwidth;
            bbox.box.y= pscoredata[i+1] -  bbox.box.h*0.5;///inputheight;
            if(pscoredata[i+13] >= pscoredata[i+14]) {
                //车牌的的类型0代表单层车牌，1代表双层车牌
                bbox.score = pscoredata[i+13];
                bbox.lableid = 0;
            }else{
                bbox.score = pscoredata[i+14];
                bbox.lableid = 1;
            }

            for(int count = 0; count < 4; count++){
                //先还原坐标
                auto f_xpoint = (float)(pscoredata[i+5+2*count] - metadata->left)/(float)metadata->rate;
                auto f_ypoint = (float)(pscoredata[i+5+2*count + 1] - metadata->top)/(float)metadata->rate;
                Pp_MXPoint<float> point(f_xpoint, f_ypoint);
                bbox.m_point.push_back(point);
            }
            confoutbox.push_back(bbox);
        }
    }

    if(confoutbox.size() <= 0){
        LOG_WARN("CarDetectInfercallbackfun cannot detect plate on this image. maybe no target` score bigger than 0.5");
        car_pipeline->SetPlateScoreAndLength(metadata->inputindex,  0, 0);
        return;
    }
    std::sort(confoutbox.begin(), confoutbox.end(),
            [](const BaseObjectN& a, const BaseObjectN& b)
            {
                return a.score > b.score;
    });
    //根据目标图片的宽高过滤
    auto box_best = confoutbox[0];
    if(box_best.box.w < 70 || box_best.box.h < 30) {
        LOG_WARN("CarDetectInfercallbackfun no vlid output plate box: {0}:{1}:{2}:{3}", box_best.box.x, box_best.box.y, box_best.box.w, box_best.box.h);
        car_pipeline->SetPlateScoreAndLength(metadata->inputindex,  box_best.score, 0);
        return;
    }
    //设置车牌分数
    car_pipeline->SetPlateScore(metadata->inputindex, box_best.score);
    LOG_DEBUG("====>CarDetectInfercallbackfun image index:{0} plate content:{1}", metadata->inputindex, box_best.score);

    auto rect = order_points(box_best.m_point);
    cv::Point2f tl = rect[0];
    cv::Point2f tr = rect[1];
    cv::Point2f br = rect[2];
    cv::Point2f bl = rect[3];

    // 计算新图像的宽度和高度
    //float widthA = cv::norm(br - bl);
    float widthA = nc::sqrt(std::pow((br.x - bl.x), 2) + std::pow((br.y - bl.y), 2));
    //float widthB = cv::norm(tr - tl);
    float widthB =  nc::sqrt(std::pow((tr.x - tl.x), 2) + std::pow((tr.y - tl.y), 2));
    int maxWidth = std::max(int(widthA), int(widthB));

    float heightA =  nc::sqrt(std::pow((tr.x - br.x), 2) + std::pow((tr.y - br.y), 2));
    float heightB =  nc::sqrt(std::pow((tl.x - bl.x), 2) + std::pow((tl.y - bl.y), 2));
    //float heightA = cv::norm(tr - br);
    //float heightB = cv::norm(tl - bl);
    int maxHeight = std::max(int(heightA), int(heightB));

    // 目标四个点的坐标
    std::vector<cv::Point2f> dst_points = {
        cv::Point2f(0, 0),
        cv::Point2f(maxWidth - 1, 0),
        cv::Point2f(maxWidth - 1, maxHeight - 1),
        cv::Point2f(0, maxHeight - 1)
    };

    cv::Mat dst(4,2,CV_32FC1, dst_points.data()); 
    cv::Mat src(4,2,CV_32FC1, rect.data());
    cv::Mat M = FacePreprocess::similarTransform(src, dst);  // skimage.transform.SimilarityTransform
    
    cv::Mat M23 = M.rowRange(0, 2).clone() ;

    auto packet = car_pipeline->FindPacket(metadata->inputindex);
    cv::Mat warpImg;
    cv::Mat roi_img;
    cv::warpAffine(packet->matimg, warpImg, M23, cv::Size(maxWidth, maxHeight));
    
    if(box_best.lableid == 1){
        //双层车牌
        roi_img  = getSplitMerge(warpImg);
    }else{
        roi_img = warpImg;
    }

    auto input_plate = cpudecoder::ModelPrepostNopadding(roi_img, 168, 48);
    //cv::imwrite("./roi_img.jpg", roi_img);
    std::vector<std::shared_ptr<GeneralInput>> inputs;
    inputs.emplace_back(input_plate);
    auto qulit_metadata = std::make_shared<InputMetadata>();
    qulit_metadata->inputindex = metadata->inputindex;
    qulit_metadata->type = (int)DstTypeEnum::DST_TYPE_FOUR_WHEELER;
    car_pipeline->plate_qulityinfer->Inferrence(inputs, qulit_metadata);
}


////车辆质量检测
static void CarQulityInfercallbackfun(std::shared_ptr<InputMetadata> metadata,std::shared_ptr<MXImage> oriimage,std::vector<std::shared_ptr<OutPutTensorData>> outputdata)
{
    if(metadata.get() == nullptr){
        LOG_ERROR("car  detect model callback func CarQulityInfercallbackfun metadata is nullptr.");
        return;
    }

    auto pipeline = PipelineFactory::GetPipeline("car").get();
    CarScorePipeline* car_pipeline = (CarScorePipeline*)pipeline;
    
    float *pqulitydata =(float *) outputdata[0]->Data();
    size_t datalen = outputdata[0]->Size();
    //NdArray(pointer inPtr, uint32 numRows, uint32 numCols, BoolType takeOwnership) 
    nc::NdArray<float> ncOutdata(pqulitydata, 21, 78);
    auto qulity_result = PlateQulityPostProcess::decodePlate(ncOutdata);
    car_pipeline->SetPlateLength(metadata->inputindex, qulity_result.length());
    LOG_DEBUG("CarQulityInfercallbackfun image index:{0} plate content length:{1}", metadata->inputindex, qulity_result.length());

}

//抓取ctrl c 退出
#include <signal.h>
int stop_loop=0;
void sigint_handler(int sig_number){
    stop_loop = 1;
}
void setup_signal_handler(){

    struct sigaction sigint_action;

    sigint_action.sa_handler = sigint_handler;

    sigemptyset(&sigint_action.sa_mask);

    sigint_action.sa_flags=0;

    sigaction(SIGINT, &sigint_action, NULL);
}

string dump_headers(const Headers &headers) {
  string s;
  char buf[BUFSIZ];

  for (const auto &x : headers) {
    snprintf(buf, sizeof(buf), "%s: %s\n", x.first.c_str(), x.second.c_str());
    s += buf;
  }

  return s;
}

string dump_multipart_files(const MultipartFormDataMap &files) {
  string s;
  char buf[BUFSIZ];

  s += "--------------------------------\n";

  for (const auto &x : files) {
    const auto &name = x.first;
    const auto &file = x.second;

    snprintf(buf, sizeof(buf), "name: %s\n", name.c_str());
    s += buf;

    snprintf(buf, sizeof(buf), "filename: %s\n", file.filename.c_str());
    s += buf;

    snprintf(buf, sizeof(buf), "content type: %s\n", file.content_type.c_str());
    s += buf;

    snprintf(buf, sizeof(buf), "text length: %zu\n", file.content.size());
    s += buf;

    s += "----------------\n";
  }

  return s;
}

string log(const Request &req, const Response &res) {
  string s;
  char buf[BUFSIZ];

  s += "================================\n";

  snprintf(buf, sizeof(buf), "%s %s %s", req.method.c_str(),
           req.version.c_str(), req.path.c_str());
  s += buf;

  string query;
  for (auto it = req.params.begin(); it != req.params.end(); ++it) {
    const auto &x = *it;
    snprintf(buf, sizeof(buf), "%c%s=%s",
             (it == req.params.begin()) ? '?' : '&', x.first.c_str(),
             x.second.c_str());
    query += buf;
  }
  snprintf(buf, sizeof(buf), "%s\n", query.c_str());
  s += buf;

  s += dump_headers(req.headers);
  s += dump_multipart_files(req.files);

  s += "--------------------------------\n";

  snprintf(buf, sizeof(buf), "%d\n", res.status);
  s += buf;
  s += dump_headers(res.headers);

  return s;
}

std::string GenerateResponse(const std::string& data, const std::string& message, int code)
{
    json11::Json Response_json;
    json11::Json::object infer_json = json11::Json::object{};
    infer_json["code"] = code;
    infer_json["message"] = message;
    infer_json["data"] = data;
    Response_json = infer_json;
    return Response_json.dump();
}

std::string GenerateTargetsScoreResponse(std::vector<ImageQulityResultStructSptr> &imagesResult)
{
    json11::Json::object resp_json = json11::Json::object{ {"code",0}
                                                ,{"message", "successful"}
                                                ,{"data", json11::Json::object{}}
                                                };
    json11::Json::object &data_json = const_cast<json11::Json::object &>(resp_json["data"].object_items());
    data_json = {
        {"ImageResults", json11::Json::array{}}
    };
    json11::Json::array& resp_images = const_cast<json11::Json::array&>(data_json["ImageResults"].array_items());

    for(auto it : imagesResult){
        json11::Json::object image_json = json11::Json::object{
             {"imageid", it->imageid},
             {"score", it->score},
             {"detecttime", it->detecttime},
             {"receivetime", it->receivetime},
             {"targetType", it->targettype}
        };
        resp_images.push_back(image_json);
    }
    return json11::Json(resp_json).dump();
}

int  main(int argc, char *argv[]){

    SPDLOG::getInstance().InitLogger();
    CommandLineParser parser;
    parser.AddArgument("image_qulity");
    parser.AddArgument("face_detect");
    parser.AddArgument("face_qulity");
    parser.AddArgument("plate_detect");
    parser.AddArgument("plate_qulity");
    parser.AddArgument("config_file");
    // parser.AddOption("--readpic_nums", 1, "-picnum",
    //                     "read pics for test", false);
    parser.Parse(argc, argv);

    LOG_DEBUG("parser face_detect: {}", parser["face_detect"].ToString().c_str());
    LOG_DEBUG(" facedetect model {} ",parser["face_detect"].ToString());
    std::string facedetectmodel = parser["face_detect"].ToString();
    std::string facequlitymodel = parser["face_qulity"].ToString();
    std::string platequlitymodel = parser["plate_qulity"].ToString();
    std::string platedetectmodel = parser["plate_detect"].ToString();
    std::string imagequlitymodel = parser["image_qulity"].ToString();

    //启动4个解码器吧,我们有4core；
    std::atomic_bool threadout_flag(false);
    //解码器就创建5个线程吧；
    //DecoderFactoryI::Initialize(4);
    //推理栈使用16 个线程吧
    InferenceServer::Initialize(16);
    //G2d 模块使用8个线程吧
    mis_g2d_engin::InitImgProc(8);
    //10 个公共线程吧
    mis_cpu_engin::mis_Async::SetAsyncMaxNb(16);
    //创建 一个内存池
    mis_g2d_engin::CreateDevMemPool(2000*1024*1024,2*1024*1024,0);

    std::vector<std::thread> m_ThreadQueue;

    LOG_INFO("##############start to httpserver###########");

    json11::Json config_json;
    int ret  = JsonParser::ParseJsonFromFile(config_json, parser["config_file"].ToString());
    if(ret != 0){
        LOG_INFO("cur dir no config.json file to parse");
        exit(0);
    }
    int bind_port = config_json["port"].int_value(); 
    int dev_id  =  config_json["deviceid"].int_value(); 
    int keepalive_maxcount = config_json["keepalive_maxcount"].int_value();
    int keepalive_intertime = config_json["keepalive_intertime"].int_value();
    LOG_INFO(" http bind port:{0} bind gpu dev id:{1}", bind_port, dev_id);
    //httpserver
    Server svr;

    if (!svr.is_valid()) {
        printf("server has an error...\n");
        return -1;
    }

    svr.Post("/api/targetQulityDetect", [](const Request &req, Response &res) {
        json11::Json data_json;
        int ret  = JsonParser::ParseJsonFromString(data_json, req.body);
        if(ret != 0){
            LOG_INFO("Request body not json fomat.");
            std::string body  = GenerateResponse(std::string(""), std::string("Parse request body not json format error"), 405);
            res.set_content(body, "application/json");
        }else{
            if(data_json.is_null() /*|| data_json["recogType"].is_null() || !data_json["recogType"].is_number()*/ ||
            data_json["images"].is_null() || !data_json["images"].is_array() || (data_json["images"].array_items().size() <= 0)) {
                LOG_INFO("Request body json format invlid.");
                std::string body = GenerateResponse("", "Parse request body json content not support error", 405);
                res.set_content(body, "application/json");
            }else{
                std::vector<ImageDetectStructSptr> imagedatavec;
                for(auto& it : data_json["images"].array_items()) {
                    if(!it["data"].is_null() && it["data"].is_string() &&  it["dataLength"].int_value() > 400 && CheckDstTypeEnum(it["targetType"].int_value())) {
                    auto imagedata = std::make_shared<ImageDetectStruct>();
                    imagedata->data = base64_decode(it["data"].string_value());
                    imagedata->dataLength = imagedata->data.length();
                    imagedata->imageid = it["imageid"].string_value();
                    imagedata->targettype = (DstTypeEnum)it["targetType"].int_value();
                    imagedata->imageType = it["imageType"].string_value();
                    imagedata->height = it["height"].int_value();
                    imagedata->width = it["width"].int_value();
                    imagedatavec.push_back(imagedata);
                    }else{
                        LOG_ERROR("Invalid image content: {}", it.dump().c_str());
                    }

                }
                auto result_vec = ProcessImages(imagedatavec);
                auto targets_result = GenerateTargetsScoreResponse(result_vec);
                res.set_content(targets_result, "application/json");
            }
        } 
    });

    svr.set_error_handler([](const Request & /*req*/, Response &res) {
        json11::Json::object infer_json = json11::Json::object{};
        infer_json["code"] = 410;
        infer_json["message"] = "status error";
        infer_json["data"] = "";
        res.set_content(json11::Json(infer_json).dump(), "application/json");
    });

    svr.set_exception_handler([](const Request & /*req*/, Response &res, std::exception ep) {
        json11::Json::object infer_json = json11::Json::object{};
        infer_json["code"] = 500;
        infer_json["data"] = "";
        infer_json["message"] = std::string(ep.what());
        res.status = 500;
        res.set_content(json11::Json(infer_json).dump(), "application/json"); 
    });

    svr.set_keep_alive_max_count(keepalive_maxcount);
    svr.set_keep_alive_timeout(keepalive_intertime);
    svr.set_logger([](const Request &req, const Response &res) {
        printf("%s", log(req, res).c_str());
    });

    auto thread = std::thread([&]() {
        LOG_INFO("##############start to http listen ###########");
        bool result = svr.listen("::", bind_port); 
        if(!result){
            LOG_INFO("##############fail to listen case port conflict ###########");
            exit(0);
        }
        LOG_INFO("##############end to http listen ###########");
    });
 
    LOG_INFO("##############end to http server###########");

    registerObjects();

    auto imagequlit_infer = InferenceServer::CreateInferenceInstance(imagequlitymodel,0);
    imagequlit_infer->SetCBackFun(std::bind(&ImageQulityInfercallbackfun, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));
    PipelineFactory::GetPipeline("face")->imagequlity_infer = imagequlit_infer;
    PipelineFactory::GetPipeline("human")->imagequlity_infer = imagequlit_infer;
    PipelineFactory::GetPipeline("car")->imagequlity_infer = imagequlit_infer;
    PipelineFactory::GetPipeline("bicycle")->imagequlity_infer = imagequlit_infer;
    //初始化 人脸检测模型
    auto human_pipeline = (HumanScorePipeline*)PipelineFactory::GetPipeline("human").get();
    human_pipeline->pfacedetect_infer = InferenceServer::CreateInferenceInstance(facedetectmodel,0);
    //设置 宽高同比列缩放
    human_pipeline->pfacedetect_infer->SetHWSameRadioResize();
    human_pipeline->pfacedetect_infer->SetCBackFun(std::bind(&facecallbackfun,human_pipeline,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));
    //后处理等下
    human_pipeline->facedectpp = CreatePostProcess("retinaface");
	MXNetWorkInfo networkinfo;
    human_pipeline->pfacedetect_infer->GetNetWorkInfo(networkinfo);
    human_pipeline->facedectpp->inputwdth   = networkinfo.inputs[0].dims[2];
    human_pipeline->facedectpp->inputheight = networkinfo.inputs[0].dims[3];
    human_pipeline->facedectpp->init();
    auto facequlity_inferptr = InferenceServer::CreateInferenceInstance(facequlitymodel,0);
    facequlity_inferptr->SetCBackFun(std::bind(&faceQulityInfercallbackfun, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));
    human_pipeline->facequlity_infer = facequlity_inferptr;
    human_pipeline->facequlityprepro = CreatePreProcess("facequlity");

    //face
    auto face_pipeline = (FaceScorePipeline*)PipelineFactory::GetPipeline("face").get();
    face_pipeline->facequlity_infer = facequlity_inferptr;

    //car plate
    auto car_pipeline = (CarScorePipeline*)PipelineFactory::GetPipeline("car").get();
    car_pipeline->plate_detectinfer = InferenceServer::CreateInferenceInstance(platedetectmodel,0);
    car_pipeline->plate_detectinfer->SetCBackFun(std::bind(&CarDetectInfercallbackfun, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));
    car_pipeline->plate_qulityinfer = InferenceServer::CreateInferenceInstance(platequlitymodel,0);
    car_pipeline->plate_qulityinfer->SetCBackFun(std::bind(&CarQulityInfercallbackfun, std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));

    LOG_INFO("########## models ware loaded successful.############");
    while(!stop_loop)
    {
        std::this_thread::sleep_for(std::chrono::microseconds(1000*1000));
    }
    LOG_INFO("##########starting main quit case signal############");
    threadout_flag.store(true);
    for(auto &it:m_ThreadQueue)
    {
        it.join();
    }
    PipelineFactory::UnRegister();
    DecoderFactoryI::UnInitialize();
    InferenceServer::UnInitialize();
    svr.stop();
    thread.join();
    LOG_INFO("##########main quit############");
}