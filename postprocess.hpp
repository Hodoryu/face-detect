#ifndef POSTPROCESS_HPP
#define POSTPROCESS_HPP
#include <NumCpp.hpp>
#include "multispdlog.hpp"

template<typename T>
struct MXBox{
    T x;
    T y;
    T w;
    T h;
};
template<typename T>
struct Pp_MXPoint{
    Pp_MXPoint(){};
    Pp_MXPoint(T xx,T yy):x(xx),y(yy){}
    T x;
    T y;
};
struct BaseObjectN
{
    int    lableid;
    float  score;
    MXBox<float> box;//归一化后的位置坐标
    std::vector<Pp_MXPoint<float>> m_point ;
    
};
void mx_nms(std::vector<BaseObjectN>& input, std::vector<BaseObjectN>& output, float nms_threshold, float width, float height);
class postprocess
{
public:
    virtual void init()=0;
    virtual void DoDetection(std::vector<std::shared_ptr<msi_dla_engin::OutPutTensorData>> & outputdata,std::vector<BaseObjectN> &output,int oriwidth,int oriheight, float& score){};
    virtual void DoDetectPoint(std::vector<std::shared_ptr<msi_dla_engin::OutPutTensorData>> & outputdata,int &iyaw,int &pitch,int &iroll,std::vector<Pp_MXPoint<float>> &landmark5points){};
    int inputwdth;
    int inputheight;
    float threshold=0.5;
};

class PlateQulityPostProcess : public postprocess
{
public:
    PlateQulityPostProcess() = default;
    virtual ~PlateQulityPostProcess(){}
    virtual void init()
    {

    }

    static std::string decodePlate(const nc::NdArray<float>& preds) {
      // pred label
    auto maxIndex = nc::argmax(preds, nc::Axis::COL);

    // softmax to get confidence
    //auto maxVals = nc::amax(preds, nc::Axis::COL);
    //auto predExp = nc::exp(preds - maxVals);
    //auto predSum = nc::sum(predExp, nc::Axis::ROW);
    //auto predConf = predExp / predSum;
    //auto conf = nc::amax(predConf, nc::Axis::ROW);

    // 识别后处理
    std::string plateName = "#京沪津渝冀晋蒙辽吉黑苏浙皖闽赣鲁豫鄂湘粤桂琼川贵云藏陕甘青宁新学警港澳挂使领民航深0123456789ABCDEFGHJKLMNPQRSTUVWXYZ";
    char pre = 0;
    std::string plate;
    //std::vector<std::pair<std::string, float>> confList;
    for (size_t i = 0; i < maxIndex.shape().cols; ++i) {
        auto index = static_cast<char>(maxIndex[i]);
        if (index != 0 && index != pre) {
            //LOG_INFO("plate chars content:{} index:{}", plateName[index], index);
            plate += plateName[index];
            //confList.emplace_back(std::make_pair(std::string(1, plateName[index]), conf[i]));
        }
        pre = index;
    }
    return plate;
    }

};
postprocess *CreatePostProcess(std::string ppname);
#endif 