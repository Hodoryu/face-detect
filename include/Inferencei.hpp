#ifndef INERENCEI_HPP_
#define INERENCEI_HPP_
#include "mediadef.hpp"
namespace msi_dla_engin{
enum ERROR_CODER_DLA_ENGIN
{
    DLA_ENGIN_E_OK,
    DLA_ENGIN_E_NOMEM,
};
enum MXDataType{
        MX_FLOAT_,
        MX_INT8_,
        MX_UINT8_,
        MX_FP16_
};
#if 0
struct outputtensordata
{
    MXDataType type;
    void *data;
    size_t datalen;
    std::vector<int64_t>shape;
};
#endif
struct GeneralInput
{
    std::string inputname;
    MXDataType datat;
    void  *data;
    size_t datalen;
    MX_MEMTYPE memtype;
};
struct TensorInfo
{
    std::string name;
    std::vector<int64_t> dims;
    MXDataType datatype;
};
struct MXNetWorkInfo
{
    std::string modelname;
    std::vector<TensorInfo> inputs;
    std::vector<TensorInfo> outputs;
};
struct InputMetadata
{
    int type;
    uint64_t inputindex;
    float rate;
    int left;
    int top;
};

struct OutPutTensorData
{
    OutPutTensorData(TensorInfo &ti):tensorinfo(ti){

    }
    TensorInfo tensorinfo;
    virtual void *Data()=0;  
    virtual size_t Size()=0;
    virtual MX_MEMTYPE MemType()=0;
};
using InferencecallBackfun = std::function<void(std::shared_ptr<InputMetadata> metadata,std::shared_ptr<MXImage>,std::vector<std::shared_ptr<OutPutTensorData>>)>;
class InferenceI
{
public:
    virtual ERROR_CODER_DLA_ENGIN InferenceImg(std::shared_ptr<MXImage> image,std::vector<std::shared_ptr<GeneralInput>> inputs ,std::shared_ptr<InputMetadata> metadata=std::shared_ptr<InputMetadata>(nullptr)){return DLA_ENGIN_E_OK;};
    virtual ERROR_CODER_DLA_ENGIN Inferrence(std::vector<std::shared_ptr<GeneralInput>> inputs,std::shared_ptr<InputMetadata> metadata=std::shared_ptr<InputMetadata>(nullptr)){return DLA_ENGIN_E_OK;};
    virtual ERROR_CODER_DLA_ENGIN GetNetWorkInfo(MXNetWorkInfo &NetworkI){return DLA_ENGIN_E_OK;};
    virtual ERROR_CODER_DLA_ENGIN SetMean(int inputindex,float *mean,size_t mlen){return DLA_ENGIN_E_OK;};
    virtual ERROR_CODER_DLA_ENGIN SetStd(int inputindex,float *pstd,size_t stlen){return DLA_ENGIN_E_OK;};
    virtual ERROR_CODER_DLA_ENGIN SetOutPutMemIndev(){return DLA_ENGIN_E_OK;};
    virtual ERROR_CODER_DLA_ENGIN SetCBackFun(InferencecallBackfun cbfun){return DLA_ENGIN_E_OK;};
    virtual ERROR_CODER_DLA_ENGIN Close(){return DLA_ENGIN_E_OK;};
    virtual ERROR_CODER_DLA_ENGIN SetHWSameRadioResize(){return DLA_ENGIN_E_OK;};
};
class InferenceServer
{
public:
    static ERROR_CODER_DLA_ENGIN Initialize(int threadnb);
    static void UnInitialize();
    static std::shared_ptr<InferenceI> CreateInferenceInstance(std::string model,int devid);
};

}

#endif