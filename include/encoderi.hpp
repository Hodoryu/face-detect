#ifndef ENCODERI_HPP
#define ENCODERI_HPP
namespace mis_encoder_engin{
enum ENCODER_ERROR_CODE{
    EN_ERR_OK,
    EN_ERR_NOTHISPARAM,
    EN_ERR_OPEN,
    EN_ERR_CONFIGALL,
    EN_ERR_SDK_ERROR=0x1000,

};
struct RoiInfo
{
    int32_t tx;
    int32_t ty;
    int32_t bx;
    int32_t by;
    float   dqp;
};
class EncoderI
{
public:
    virtual ENCODER_ERROR_CODE Open()=0;
    virtual void SendFrame(std::shared_ptr<MXImage> image,std::vector<RoiInfo> roilist)=0;
    virtual std::shared_ptr<MXPacket> ReadPacket()=0;
    virtual void Close()=0;
    virtual void SetParam(const char * name,double value)=0;
    virtual void SetParam(const char * name,uint32_t value)=0;
    virtual void SetParam(const char * name,const char * value)=0;
    virtual void SetFrameCallBack(std::function<void(std::shared_ptr<MXPacket>)> cbfun)=0;
};
class EncoderEngin
{
public:
    static std::shared_ptr<EncoderI> CreateEncoder(int devid);
    static ENCODER_ERROR_CODE Initialize(int threadnb);
    static void UnInitialize();
};

}

#endif