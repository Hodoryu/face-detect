#ifndef IMGPROCI_HPP_
#define IMGPROCI_HPP_
#include "mediadef.hpp"
namespace mis_g2d_engin{
struct ImgHWCF
{
    int pix_f;
    int width;
    int height;
    int desttype;//-1 cpu，0 1  2. . . 设备id
};

template<typename T=int>
struct MXPoint
{
    MXPoint():x(0),y(0){}
    MXPoint(T xx,T yy):x(xx),y(yy){}
    T x;
    T y;
};

struct MxRect
{
    MxRect():x(0),y(0),width(0),height(0){};
    MxRect(int l,int t,int w,int h):x(l),y(t),width(w),height(h){};
    int x;
    int y;
    int width;
    int height;
};
struct  MxColor
{
    MxColor(){};
    MxColor(uint8_t b,uint8_t g, uint8_t r,uint8_t a=255):
    R(r),G(g),B(b),A(a){

    }
    uint8_t R=0;
    uint8_t G=0;
    uint8_t B=0;
    uint8_t A=255;
};

struct Drawbox
{
    Drawbox(){}
    int x;
    int y;
    int width;
    int height;
    MxColor color;//std::string color;//https://ffmpeg.org/ffmpeg-utils.html#toc-Color
    int pixel;//t:
};

struct Mx_Text
{
    std::string text;
    int frontsize;
    //std::string color;//https://ffmpeg.org/ffmpeg-utils.html#toc-Color
    MxColor color;
    int pixel;//t:
    MXPoint<int> point;
    std::string frontpath;
};
struct CropResOutImg:public MXImage
{
    MxRect rect;
    //std::shared_ptr<MXImage> dstimg;
};
struct  OverlayDst
{
    MxRect dstpoint;//目标坐标位置和大小
    //MXPoint<> ltponit;
    std::shared_ptr<MXImage> overimg;
};

enum MX_CV_ERROR
{
    MX_CV_OK,
    MX_CV_PARAM_ERROR,
    MX_CV_BLIT_ERROR,
};
enum TRANSDIR
{
   TRANSDIR_H2D,
   TRANSDIR_D2H,
   TRANSDIR_D2D, 
};

struct MxImage_mcHbm:public MXImage
{
    MxImage_mcHbm(int w,int h,int pix);
    virtual ~MxImage_mcHbm();
};



template<typename T=MXImage>
using ImgecallBackfun = std::function<void(int errorcode,std::shared_ptr<T> dstimage)>;

//初始化G2D 
//threadnum 线程池数量
int InitImgProc(int threadnum);

void UinitImgProc();
//创建设备内存池
//初始化内存池后 分配 surface 时使用内存池来分配,当项目中有很多的小图像的surface 的时候需要这样处理 性能更
//maxsize   内存池最大内存用量
//blocksize 内存池每一块的尺寸，>=2M,推荐2M的倍数
int CreateDevMemPool(size_t maxsize,size_t blocksize,int devid);
//

//创建一个surface imge
std::shared_ptr<MXImage> CreateImg(ImgHWCF imgdst);

//创建一张图像，适合创建2M 一下图像，创建这张图像时候 必须 CreateDevMemPool 创建了 mem pool
std::shared_ptr<MXImage> CreateImgWithPool(ImgHWCF imgdst);

//返回一张转换后的图像，接口只做相同类型和大小的图像搬运，不改变图像格式和尺寸
std::shared_ptr<MXImage> TransImage(std::shared_ptr<MXImage> oriimage,TRANSDIR transtype,bool align=true);
//copy  图像，dstimage 内存接口外分配
bool  TransImageE(MXImage &srcimage,MXImage &dstimage,TRANSDIR transtype,bool align=true,int devid=0);
//copy 图像，D2D 且去掉aligned;目标和源视频格式一样，此处只是去掉padding,供 dla 使用
bool  CopyImage(MXImage &srcimage,MXImage &dstimage,int devid=0);


//convert and Scaling
//G2D 根据inputimage 来选卡
std::shared_ptr<MXImage> ConvertScaling(std::shared_ptr<MXImage> inputimage,ImgHWCF dstf);
//convert and Scaling 异步接口
void ConvertScaling(std::shared_ptr<MXImage> inputimage,ImgHWCF dstf,ImgecallBackfun<MXImage> cbfun);

//pdp 目标图像在画布中的位置;etc: x=0,y=0, 表示右下填充
std::shared_ptr<MXImage> ConvertScaling_HW_SameRatio(std::shared_ptr<MXImage> inputimage,ImgHWCF dstf,MXPoint<> pdp);
//异步接口
void ConvertScaling_HW_SameRatio(std::shared_ptr<MXImage> inputimage,ImgHWCF dstf,MXPoint<> pdp,ImgecallBackfun<> cbfun);
//Crop
std::shared_ptr<MXImage> Crop(std::shared_ptr<MXImage> inputimage,MxRect cr);
void CropS(std::shared_ptr<MXImage> inputimage,std::vector<MxRect> crs,ImgecallBackfun<CropResOutImg> cbfun);
void CropS(std::shared_ptr<MXImage> inputimage,std::vector<MxRect> crs,std::vector<std::shared_ptr<MXImage>> outlist);

//Draw box
//返回画完图的 图像；如果输入图像是host mem 的则返回 dev mem 的画图后的图像，如果输入图像是dev mem，则在图像上画图；
std::shared_ptr<MXImage> DrawBox(std::shared_ptr<MXImage> inputimage,std::vector<Drawbox> boxs);
//异步函数
void DrawBox(std::shared_ptr<MXImage> inputimage,std::vector<Drawbox> boxs,ImgecallBackfun<> cbfun);

//ImgHWCF hw 背景图像信息 推荐创建BGRA 的图像 
std::shared_ptr<MXImage> CreateTextImage(std::vector<Mx_Text> texts,ImgHWCF hw);
//ImgHWCF hw 背景图像信息 if w=0;h=0; 则使用文字渲染出来的图像size 推荐创建BGRA 的图像
std::shared_ptr<MXImage> CreateOneTextImage(Mx_Text texts,ImgHWCF hw);
//两张图像融合 srcimage 必须是带alpha 通道的。  dstimg 必须是硬件内存上的图像
//srcpos  srcimage blend to dstdstimg 左上角的坐标
MX_CV_ERROR BlendOsdImage(std::shared_ptr<MXImage> dstimg,std::shared_ptr<MXImage> srcimage,MXPoint<int> srcpos);
////两张图像融合 srcimage 必须是带alpha 通道的。  dstimg 是host内存上的图像则返回一块硬件内存上的图像
std::shared_ptr<MXImage> BlendOsdImageHost(std::shared_ptr<MXImage> dstimg,std::shared_ptr<MXImage> srcimage,MXPoint<int> srcpos,int devid);
std::shared_ptr<MXImage> DrawText(std::shared_ptr<MXImage> inputimage,std::vector<Mx_Text> texts);

//这个函数还没实现
void  DrawText(std::shared_ptr<MXImage> inputimage,std::vector<Mx_Text> texts,ImgecallBackfun<> cbfun);

//Merge
void  Overlay(std::shared_ptr<MXImage> oriimg,std::vector<OverlayDst> &imgs,ImgecallBackfun<> cbfun);
//创建一个 text 的图片

//MxImage to CV Mat
//MxImage to avframe

}
#endif