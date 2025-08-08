#ifndef SOURCEI_HPP
#define SOURCEI_HPP

namespace mis_source_engin{
enum ERROR_CODE_SOURCE_ENGIN
{
    SOURCE_ENGIN_E_OK,
    SOURCE_ENGIN_E_NOVIDEO,
    SOURCE_ENGIN_E_NOBSF,
    SOURCE_ENGIN_E_FFMPEG_ERROR,
};


enum MACA_VIDEOSOURCEPROTOCOL
{
    MACA_UNKOWN_PROTOCOL,
    MACA_FILE,
    MACA_RTSP,
    MACA_RTMP,
    MACA_ONVIF,
    MACA_GB28181,
    MACA_JPEG_FILE_PATH,
};

enum SOURCE_STATUS
{
    SRC_STATUS_NULL,
    SRC_STATUS_OPENED,
    SRC_STATUS_RUNING,
    SRC_STATUS_STOPING,
    SRC_STATUS_END,
};

using SourceCallBackFun=std::function<void(std::shared_ptr<MXPacket> packet)>;
class SourceI{
public:
    virtual bool Open()=0;
    virtual bool bOpen()=0;
    virtual CODEC_FORMAT GetSourceVideoFmt()=0;
    virtual void SetUrl(std::string url,MACA_VIDEOSOURCEPROTOCOL protocol=MACA_FILE)=0;
    //sp:0 不限速度,1 根据源的fps 读取
    virtual void SetSpeed(float sp)=0;
    virtual bool SetParam(const char * name,std::string Value,int flags)=0;
    virtual bool SetParam(const char * name,int Value,int flags)=0;
    virtual bool SetParam(const char * name,float Value,int flags)=0;
    virtual bool SetParam(const char * name,double Value,int flags)=0;
    virtual void Close()=0;
    //异步接口，source factory 内部调度
    virtual void SetCallBack(SourceCallBackFun fun)=0;
    virtual void Run()=0;
    //同步接口，app thread 调度
    virtual std::shared_ptr<MXPacket> ReadPacket()=0;

    virtual SOURCE_STATUS Status()=0;
};
class SourceFactory_I
{
public:
    static ERROR_CODE_SOURCE_ENGIN Initialize(int ThreadNum);
    static ERROR_CODE_SOURCE_ENGIN UnInitialize();
    static std::shared_ptr<SourceI>  CreateSource(std::string url);
};

};


#endif