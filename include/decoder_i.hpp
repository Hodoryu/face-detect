#ifndef DECODER_I_HPP
#define DECODER_I_HPP
namespace mis_decoder_engin{
class DecoderI
{
public:
   virtual bool  Open(int devid)=0;
   virtual MACA_ERROR_DECODER Close()=0;
   virtual bool  SendPacket(std::shared_ptr<MXPacket> frame)=0;
   virtual std::shared_ptr<MXImage>  ReadFrame()=0;
   virtual void SetCodecFmt(CODEC_FORMAT cfmt)=0;
   virtual void SetExternBufNb(int incpdbnb)=0;
   virtual void SetOutPixelFmt(MX_COLORFORMAT pfmt)=0;
   virtual int  GetLastError()=0;
   virtual uint32_t Handle()=0;
   virtual MACA_STATUS_DECODER Status()=0;
   virtual void SetImageCallBackFun(std::function<void(std::shared_ptr<MXImage> img)> cbfun)=0;
};
class DecoderFactoryI
{
public:
    //static std::shared_ptr<MXImage>  HW_TransData(std::shared_ptr<MXImage> devimage);
    static MACA_ERROR_DECODER Initialize(int threadnb);
    static MACA_ERROR_DECODER UnInitialize();
    static std::shared_ptr<DecoderI> GetDecoderByChl(uint32_t vchl);
    static std::shared_ptr<DecoderI> CreateDecoder(int devid);
    static void ReleaseDecoder(uint32_t vchl);
};
}

#endif