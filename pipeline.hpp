#ifndef PIPELINE_HPP
#define PIPELINE_HPP
#include <future> 
#include "staticnum.h"
#include <iostream>
#include <fstream>
#include <common.hpp>

typedef enum PipeTypeEnum_{

    PIPELINE_FACE_TYPE = 0xffa0,
    PIPELINE_HUMAN_TYPE,
    PIPELINE_CAR_TYPE,
    PIPELINE_BICYCLE_TYPE
}PipeTypeEnum;


struct FaceScoreResultStruct
{
    FaceScoreResultStruct()
    : facequlity(0.0f)
    {}
    float facequlity;
};

struct HumanScoreResultStruct
{
    HumanScoreResultStruct()
    : facequlity(0.0f)
    , faceconf(0.0f)
    {}

    float facequlity;
    float faceconf;
};

struct CarScoreResultStruct
{
    CarScoreResultStruct()
    : plateconfidence(0.0f)
    , platelength(0)
    {}
    float plateconfidence;
    int platelength;
};

typedef struct targetscoreresult_
{
    PipeTypeEnum type;
    float imagescore;
    union{
        FaceScoreResultStruct faceresult;
        HumanScoreResultStruct humanresult;
        CarScoreResultStruct carresult;
    }targetresult;
    int errorcode;
    targetscoreresult_() : type(PipeTypeEnum::PIPELINE_FACE_TYPE), imagescore(0.0f), targetresult{}, errorcode(0) {}
}targetscoreresult, * targetscoreresultptr;
typedef std::shared_ptr<targetscoreresult> targetscoreresultsptr;

struct facequlityinfo
{
    float qulityscore=0.0;
    bool besetscore =false;
    float image_score = 0;
    bool b_set_image_score = false;
    
};

class Pipeline
{
public:
    Pipeline():imagequlity_infer(nullptr),pipetype(PIPELINE_FACE_TYPE)
    {

    }
    virtual ~Pipeline()
    {

    }

    void PushJpegPaket(uint64_t imghandle,std::shared_ptr<PicPacket> p)
    {
        writelock wlock(inferres_mtx);
        m_jpegpackets[imghandle] = p;
    }
    std::shared_ptr<PicPacket> FindPacket(uint64_t imghandle)
    {
        readlock rlock(inferres_mtx);
        auto it = m_jpegpackets.find(imghandle);
        if(it != m_jpegpackets.end())
        {
            return it->second;
        }
        else
        {
            return std::shared_ptr<PicPacket>(nullptr);
        }
    }
    std::shared_ptr<PicPacket> PopPacket(uint64_t imghandle)
    {
        writelock wlock(inferres_mtx);
        auto it = m_jpegpackets.find(imghandle);
        if(it != m_jpegpackets.end())
        {
            auto p =  it->second;
            m_jpegpackets.erase(it);
            return p;
        }
        else
        {
            return std::shared_ptr<PicPacket>(nullptr);
        }
    }
    size_t  PacketNum()
    {
        readlock rlock(inferres_mtx);
        return m_jpegpackets.size();
    }

    
    void SetPromise(uint64_t imghandle,std::promise<targetscoreresult>proms)
    {
        writelock wlock(inferres_mtx);
        m_promise[imghandle]=std::move(proms);
    }

    void SetResultValue(uint64_t imghandle,targetscoreresult& faceinfo)
    {
        auto it = m_promise.find(imghandle);
        if(it != m_promise.end())
        {
            it->second.set_value(faceinfo);
            m_promise.erase(it);
        }
    }

    PipeTypeEnum GetType() const
    {
        return pipetype;
    }

    void SetType(const PipeTypeEnum& type)
    {
        pipetype = type;
    }

    void SetVideoHW(int w , int h)
    {
        weigth = w;
        height = h;
    }

    int GetVideoResolution() const
    {
        return weigth*height;
    }

public:
    virtual void NeedOutPut(uint64_t imghandle) = 0;
    virtual void End() = 0;

private:
    std::map<uint64_t,std::promise<targetscoreresult>>  m_promise;
    PipeTypeEnum pipetype;
    rw_mutex inferres_mtx;
    std::map<uint64_t,std::shared_ptr<PicPacket>> m_jpegpackets;
    int weigth;
    int height;
protected:
    st_numb fpsstatic;
public:
    std::shared_ptr<InferenceI> imagequlity_infer;
};

class FaceScorePipeline : public Pipeline
{
public:
    FaceScorePipeline(){    
    }

    virtual ~FaceScorePipeline()
    {}

    void SetImageQulity(uint64_t imghandle, float imagescore)
    {
        writelock wlocker(face_rwmut);
        auto it = facequlityinfo_result.find(imghandle);
        if(it != facequlityinfo_result.end())
        {
            it->second.b_set_image_score = true;
            it->second.image_score = imagescore;

        }else{
            facequlityinfo_result[imghandle].b_set_image_score = true;
            facequlityinfo_result[imghandle].image_score = imagescore;
        }
        NeedOutPut(imghandle);
    }

    void SetFaceQulityScore(uint64_t imghandle,float score)
    {
        writelock wlocker(face_rwmut);
        auto it = facequlityinfo_result.find(imghandle);
        if(it != facequlityinfo_result.end())
        {
            it->second.qulityscore = score;
            it->second.besetscore=true;
        }
        else
        {
            facequlityinfo_result[imghandle].qulityscore = score;
            facequlityinfo_result[imghandle].besetscore = true;
        }
        NeedOutPut(imghandle);
    }

    void NeedOutPut(uint64_t imghandle)
    {
        auto it = facequlityinfo_result.find(imghandle);
        if(it != facequlityinfo_result.end())
        {
            if(it->second.besetscore && it->second.b_set_image_score)
            {
                facequlityinfo inferres= it->second;
                facequlityinfo_result.erase(it);
                decoderyuv packet;
                fpsstatic.nbinc();
                if(fpsstatic.nb()%100==0)
                {
                    LOG_INFO(" pipeline fps{0} all pic nb {1}",fpsstatic.presecondnb(),fpsstatic.nb());
                }
                if(!packet.packet)
                {
                    packet.packet = PopPacket(it->first);
                }
                else
                {
                    PopPacket(it->first);
                }
                targetscoreresult targetresult;
                targetresult.type = PipeTypeEnum::PIPELINE_FACE_TYPE;
                targetresult.imagescore = it->second.image_score;
                //FaceScoreResultStruct facereuslt;
                //facereuslt.facequlity = inferres.qulityscore;
                targetresult.targetresult.faceresult.facequlity = inferres.qulityscore;
                SetResultValue(it->first, targetresult);
            }
        }
    }

    void End()
    {
        while(true)
        {
           
            if(facequlityinfo_result.size()>0)
            {
                std::this_thread::sleep_for(std::chrono::microseconds(1000));
            }
            else
            {
                break;
            }
        }
        METAX_SAFE_RELEASE_POINT(facequlityprepro);
    }
public:
    std::shared_ptr<InferenceI> facequlity_infer;
    faceaprep *facequlityprepro;
private:
    rw_mutex face_rwmut;
    std::map<uint64_t,facequlityinfo> facequlityinfo_result;
};


struct humanqulityinfo
{
    std::vector<MXPoint<float>> landmaks;
    float face_confidence=0.0f;
    bool bsetfaceconf = false;
    float qulityscore=0.0;
    bool besetscore =false;
    float image_score = 0;
    bool b_set_image_score = false;
};

class HumanScorePipeline : public Pipeline
{
public:
    std::shared_ptr<InferenceI> pfacedetect_infer;
    postprocess *facedectpp;
    std::shared_ptr<InferenceI> facequlity_infer;
    faceaprep *facequlityprepro;
private:
    rw_mutex face_rwmut;
    std::map<uint64_t, humanqulityinfo> humanqulityinfo_result;
public:
    HumanScorePipeline()
    {    
    }

    virtual ~HumanScorePipeline()
    {}

    void SetImageQulity(uint64_t imghandle, float imagescore)
    {
        writelock wlocker(face_rwmut);
        auto it = humanqulityinfo_result.find(imghandle);
        if(it != humanqulityinfo_result.end())
        {
            it->second.b_set_image_score = true;
            it->second.image_score = imagescore;

        }else{
            humanqulityinfo_result[imghandle].b_set_image_score = true;
            humanqulityinfo_result[imghandle].image_score = imagescore;
        }
        try{
            NeedOutPut(imghandle);
        }catch(const std::exception& e){
            LOG_ERROR("caught exception NeedOutPut : {}", e.what());
        }
        
    }
    void SetFaceLandmaks(uint64_t imghandle,std::vector<Pp_MXPoint<float>> lmaks)
    {
        writelock wlocker(face_rwmut);
        auto it = humanqulityinfo_result.find(imghandle);
        if(it != humanqulityinfo_result.end())
        {
            for(auto il:lmaks)
            {
                it->second.landmaks.emplace_back(MXPoint<float>(il.x,il.y));
            }
        }
        else
        {
           for(auto il:lmaks)
            {
                humanqulityinfo_result[imghandle].landmaks.emplace_back(MXPoint<float>(il.x,il.y));
            }
        }
        NeedOutPut(imghandle);
    }

    void SetFaceQulityScore(uint64_t imghandle,float qulity_score)
    {
        writelock wlocker(face_rwmut);
        auto it = humanqulityinfo_result.find(imghandle);
        if(it != humanqulityinfo_result.end())
        {
            it->second.qulityscore = qulity_score;
            it->second.besetscore=true;
        }
        else
        {
            humanqulityinfo_result[imghandle].qulityscore = qulity_score;
            humanqulityinfo_result[imghandle].besetscore = true;
        }
        NeedOutPut(imghandle);
    }

    void SetFaceConfidenceScore(uint64_t imghandle,float face_conf)
    {
        writelock wlocker(face_rwmut);
        auto it = humanqulityinfo_result.find(imghandle);
        if(it != humanqulityinfo_result.end())
        {
            it->second.face_confidence = face_conf;
            it->second.bsetfaceconf=true;
        }
        else
        {
            humanqulityinfo_result[imghandle].face_confidence = face_conf;
            humanqulityinfo_result[imghandle].bsetfaceconf = true;
        }
        NeedOutPut(imghandle);
    }

    void GetFaceLandmaks(uint64_t imghandle, std::vector<MXPoint<float>> &lmaks)
    {
        writelock wlocker(face_rwmut);
        auto it = humanqulityinfo_result.find(imghandle);
        if(it != humanqulityinfo_result.end())
        {
            lmaks.assign(it->second.landmaks.begin(),it->second.landmaks.end());
        }

    }

    void NeedOutPut(uint64_t imghandle)
    {
        auto it = humanqulityinfo_result.find(imghandle);
        if(it != humanqulityinfo_result.end())
        {
            if(it->second.besetscore && it->second.b_set_image_score && it->second.bsetfaceconf)
            {
                humanqulityinfo inferres= it->second;
                humanqulityinfo_result.erase(it);
                decoderyuv packet;
                fpsstatic.nbinc();
                if(fpsstatic.nb()%100==0)
                {
                    LOG_INFO(" pipeline fps{0} all pic nb {1}",fpsstatic.presecondnb(),fpsstatic.nb());
                }
                if(!packet.packet)
                {
                    packet.packet = PopPacket(it->first);
                }
                else
                {
                    PopPacket(it->first);
                }

                targetscoreresult targetresult;
                targetresult.type = PipeTypeEnum::PIPELINE_HUMAN_TYPE;
                targetresult.imagescore = it->second.image_score;
                HumanScoreResultStruct huamanreuslt;
                huamanreuslt.facequlity = it->second.qulityscore;
                huamanreuslt.faceconf = it->second.face_confidence;
                targetresult.targetresult.humanresult = huamanreuslt;
                SetResultValue(it->first, targetresult);
            }
        }
    }

    void End()
    {
        while(true)
        {
           
            if(humanqulityinfo_result.size()>0)
            {
                std::this_thread::sleep_for(std::chrono::microseconds(1000));
            }
            else
            {
                break;
            }
        }
        METAX_SAFE_RELEASE_POINT(facedectpp);
        METAX_SAFE_RELEASE_POINT(facequlityprepro);
    }
};



struct carqulityinfo
{
    int plate_lenght = 0;
    bool bsetplatelenght =false;
    float plate_confidence =0.0;
    bool bsetplateconfscore =false;
    float image_score = 0;
    bool b_set_image_score = false;
    
};

class CarScorePipeline : public Pipeline
{
public:
    std::shared_ptr<InferenceI> plate_detectinfer;
    std::shared_ptr<InferenceI> plate_qulityinfer;
    CarScorePipeline(){    
    }

    virtual ~CarScorePipeline()
    {}

    void SetImageQulity(uint64_t imghandle, float imagescore)
    {
        writelock wlocker(car_rwmut);
        auto it = carqulityinfo_result.find(imghandle);
        if(it != carqulityinfo_result.end())
        {
            it->second.b_set_image_score = true;
            it->second.image_score = imagescore;

        }else{
            carqulityinfo_result[imghandle].b_set_image_score = true;
            carqulityinfo_result[imghandle].image_score = imagescore;
        }
        NeedOutPut(imghandle);
    }

    void SetPlateScoreAndLength(uint64_t imghandle,float score, int plate_length)
    {
        writelock wlocker(car_rwmut);
        auto it = carqulityinfo_result.find(imghandle);
        if(it != carqulityinfo_result.end())
        {
            it->second.plate_confidence = score;
            it->second.bsetplateconfscore=true;
             it->second.bsetplatelenght=true;
            it->second.plate_lenght = plate_length;
        }
        else
        {
            carqulityinfo_result[imghandle].plate_confidence = score;
            carqulityinfo_result[imghandle].bsetplateconfscore = true;
            carqulityinfo_result[imghandle].bsetplatelenght = true;
            carqulityinfo_result[imghandle].plate_lenght = plate_length;
        }
        NeedOutPut(imghandle);
    }

    void SetPlateLength(uint64_t imghandle,int plate_length)
    {
        writelock wlocker(car_rwmut);
        auto it = carqulityinfo_result.find(imghandle);
        if(it != carqulityinfo_result.end())
        {
             it->second.bsetplatelenght=true;
            it->second.plate_lenght = plate_length;
        }
        else
        {
            carqulityinfo_result[imghandle].bsetplatelenght = true;
            carqulityinfo_result[imghandle].plate_lenght = plate_length;
        }
        NeedOutPut(imghandle);
    }

    void SetPlateScore(uint64_t imghandle,float score)
    {
        writelock wlocker(car_rwmut);
        auto it = carqulityinfo_result.find(imghandle);
        if(it != carqulityinfo_result.end())
        {
            it->second.plate_confidence = score;
            it->second.bsetplateconfscore=true;
        }
        else
        {
            carqulityinfo_result[imghandle].plate_confidence = score;
            carqulityinfo_result[imghandle].bsetplateconfscore = true;
        }
        NeedOutPut(imghandle);
    }

    void NeedOutPut(uint64_t imghandle)
    {
        auto it = carqulityinfo_result.find(imghandle);
        if(it != carqulityinfo_result.end())
        {
            if(it->second.bsetplateconfscore && it->second.b_set_image_score && it->second.bsetplatelenght)
            {
                carqulityinfo inferres= it->second;
                carqulityinfo_result.erase(it);
                decoderyuv packet;
                fpsstatic.nbinc();
                if(fpsstatic.nb()%100==0)
                {
                    LOG_INFO(" pipeline fps{0} all pic nb {1}",fpsstatic.presecondnb(),fpsstatic.nb());
                }
                if(!packet.packet)
                {
                    packet.packet = PopPacket(it->first);
                }
                else
                {
                    PopPacket(it->first);
                }

                targetscoreresult targetresult;
                targetresult.type = PipeTypeEnum::PIPELINE_CAR_TYPE;
                targetresult.imagescore = it->second.image_score;
                CarScoreResultStruct carreuslt;
                carreuslt.plateconfidence = inferres.plate_confidence;
                carreuslt.platelength = inferres.plate_lenght;
                targetresult.targetresult.carresult= carreuslt;
                SetResultValue(it->first, targetresult);
            }
        }
    }

    void End()
    {
        while(true)
        {
           
            if(carqulityinfo_result.size()>0)
            {
                std::this_thread::sleep_for(std::chrono::microseconds(1000));
            }
            else
            {
                break;
            }
        }
    }
private:
    rw_mutex car_rwmut;
    std::map<uint64_t,carqulityinfo> carqulityinfo_result;
};


struct bicylequlityinfo
{
    float image_score = 0;
    bool b_set_image_score = false;
};
class BicyleScorePipeline : public Pipeline
{
public:
    BicyleScorePipeline(){    
    }

    virtual ~BicyleScorePipeline(){    
    }

    void SetImageQulity(uint64_t imghandle, float imagescore)
    {
        writelock wlocker(car_rwmut);
        auto it = bicylequlityinfo_result.find(imghandle);
        if(it != bicylequlityinfo_result.end())
        {
            it->second.b_set_image_score = true;
            it->second.image_score = imagescore;

        }else{
            bicylequlityinfo_result[imghandle].b_set_image_score = true;
            bicylequlityinfo_result[imghandle].image_score = imagescore;
        }
        NeedOutPut(imghandle);
    }

    void NeedOutPut(uint64_t imghandle)
    {
        auto it = bicylequlityinfo_result.find(imghandle);
        if(it != bicylequlityinfo_result.end())
        {
            if(it->second.b_set_image_score)
            {
                bicylequlityinfo inferres= it->second;
                bicylequlityinfo_result.erase(it);
                decoderyuv packet;
                fpsstatic.nbinc();
                if(fpsstatic.nb()%100==0)
                {
                    LOG_INFO(" pipeline fps{0} all pic nb {1}",fpsstatic.presecondnb(),fpsstatic.nb());
                }
                if(!packet.packet)
                {
                    packet.packet = PopPacket(it->first);
                }
                else
                {
                    PopPacket(it->first);
                }

                targetscoreresult targetresult;
                targetresult.type = PipeTypeEnum::PIPELINE_BICYCLE_TYPE;
                targetresult.imagescore = it->second.image_score;
                SetResultValue(it->first, targetresult);
            }
        }
    }

    void End()
    {
        while(true)
        {
           
            if(bicylequlityinfo_result.size()>0)
            {
                std::this_thread::sleep_for(std::chrono::microseconds(1000));
            }
            else
            {
                break;
            }
        }
    }
private:
    rw_mutex car_rwmut;
    std::map<uint64_t,bicylequlityinfo> bicylequlityinfo_result;
};

#endif