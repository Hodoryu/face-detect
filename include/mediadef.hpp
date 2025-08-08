#ifndef MEDIADEF_HPP_
#define MEDIADEF_HPP_
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>

enum CODEC_FORMAT{
    PT_UNKNOW,
    PT_H264,
    PT_H265,
    PT_AV1,
    PT_AVS2,
    PT_JPEG,  
};
enum MXMediaType{
    MX_MEDIATYPE_UNKOWN,
    MX_MEDIATYPE_VIDEO,
    MX_MEDIATYPE_AUDIO,
    MX_MEDIATYPE_DATA
};
enum MX_COLORFORMAT
{
    MX_COLOR_UNKONOW,
    MX_COLOR_RGBA8888,	 ///< packed RGBA 8:8:8:8, 32bpp, RGBARGBA...
	MX_COLOR_R5G5B5A1,	 ///< packed RGBA 5:5:5:1, 16bpp, RGBARGBA...
	MX_COLOR_RGBA4444,	 ///< packed RGBA 4:4:4:4, 16bpp, RGBARGBA...
	MX_COLOR_BGR565,		 ///< packed BGR 5:6:5, 16bpp, BGRBGR...
	MX_COLOR_BGRA8888,	 ///< packed BGRA 8:8:8:8, 32bpp, BGRABGRA...
	MX_COLOR_BGRX8888,	 ///< packed BGR 8:8:8, 32bpp, BGRXBGRX...   X=unused/undefined
	MX_COLOR_B10G10R10A2, ///< packed BGRA 10:10:10:2, 32bpp, BGRABGRA...
	MX_COLOR_B5G5R5A1,	 ///< packed BGRA 5:5:5:1, 16bpp, BGRABGRA...
	MX_COLOR_B5G5R5X1,	 ///< packed BGRX 5:5:5, 16bpp, BGRXBGRX...   X=unused/undefined
	MX_COLOR_BGRA4444,	 ///< packed BGRA 4:4:4:4, 16bpp, BGRABGRA...
	MX_COLOR_BGRX4444,	 ///< packed BGRX 4:4:4, 16bpp, BGRBGR...   X=unused/undefined
	MX_COLOR_RGB565,		 ///< packed RGB 5:6:5, 16bpp, RGBRGB...
	MX_COLOR_ABGR8888,	 ///< packed ABGR 8:8:8:8, 32bpp, ABGRABGR...
	MX_COLOR_A1B5G5R5,	 ///< packed ABGR 1:5:5:5, 16bpp, ABGRABGR...
	MX_COLOR_ABGR4444,	 ///< packed ABGR 4:4:4:4, 16bpp, ABGRABGR...
	MX_COLOR_ARGB8888,	 ///< packed ARGB 8:8:8:8, 32bpp, ARGBARGB...
	MX_COLOR_A1R5G5B5,	 ///< packed ARGB 1:5:5:5, 16bpp, ARGBARGB...
	MX_COLOR_ARGB4444,	 ///< packed ARGB 4:4:4:4, 16bpp, ARGBARGB...

	/*yuv*/
	MX_COLOR_YUYV,	 ///< packed YUV 4:2:2, 16bpp, Y0 Cb Y1 Cr
	MX_COLOR_UYVY,	 ///< packed YUV 4:2:2, 16bpp, Cb Y0 Cr Y1
	MX_COLOR_YV12,	 ///< planar YUV 4:2:0, 12bpp, (1 Cb & Cr sample per 2x2 Y samples)
	MX_COLOR_I420,	 ///< planar YUV 4:2:0, 12bpp, (1 Cr & Cb sample per 2x2 Y samples)
	MX_COLOR_NV12,	 ///< planar YUV 4:2:0, 12bpp, 1 plane for Y and 1 plane for the UV components, which are
					 ///< interleaved (first byte U and the following byte V)
	MX_COLOR_NV21,	 ///< as above, but U and V bytes are swapped
	MX_COLOR_NV16,	 ///< interleaved chroma YUV 4:2:2, 16bpp, (1 Cr & Cb sample per 2x1 Y samples)
	MX_COLOR_NV61,	 ///< interleaved chroma YUV 4:2:2, 16bpp, (1 Cr & Cb sample per 2x1 Y samples)
	MX_COLOR_P010MSB, ///< P010 (YUV 4:2:0 2 planes 10 bits per component) with padding in LSBs.Y plane is an array of
					 ///< WORDs with an even number of lines; 16 Y pixels = 32 bytes.P010 UV plane is an array of DWORDs
					 ///< with padding in LSBs.Each UV component services 4 (2x2) contiguous Y components, 8 U/V pixels
					 ///< = 16.
	MX_COLOR_P010LSB, ///< As N2D_P010_MSB except 10 bit Y,U,V occupies bits 9:0 and 25:16 and the upper bits are not
					 ///< used.
	MX_COLOR_I010, ///< I010:10 bitYUV with 3 planes and each component in the lower bits and padding in the MSB of each
				  ///< WORD.Y plane is first and is an array of WORDs; 16 Y pixels = 32 bytes. Next plane is U plane
				  ///< then Y plane. For U and V planes, each WORD contains U or V pixels and padding in MSBs. 8 U + 8V
				  ///< pixels = 32 bytes.
	MX_COLOR_BGR888Planar, ///< planar BGR 8:8:8 24bpp, only output is supported
    MX_COLOR_RGB888,
	MX_COLOR_400P,
	MX_COLOR_400P10,
};
enum MX_MEMTYPE
{
    MX_DEV_MEM,
    MX_HOST_MEM,
};

struct MXPacket
{
    virtual ~MXPacket(){};
    uint8_t *paddr=0;
    uint32_t len=0;
    int64_t  pts=0;
    int64_t  dts=0; 
    MXMediaType datatype=MX_MEDIATYPE_VIDEO; 
	int flags=0;
};
struct MxImageMem
{
    int8_t      *paddr;
    uint32_t    len;
    int         mxpixfmt;
    int         width;
    int         height;
    uint8_t     *data[3]={0};
	uint32_t    line_size[3]={0};
	uint32_t    stride[3]={0};
    MX_MEMTYPE  memtype;
};
struct MXImage
{
    virtual ~MXImage(){};
    unsigned int vchl=0;
    uint64_t index=0;
    int64_t  i64time=0;//绝对时间，
	int devid; 
    MxImageMem imgmem;
	enum IMGTYPE{
		IMG_NORMOL,
		IMG_SURF,
		IMG_VPUD,
	};
	IMGTYPE imgtype=IMG_NORMOL;
    void Copy_props(MXImage &ori)
    {
        vchl = ori.vchl;
        index = ori.index;
        i64time = ori.i64time;
		devid = ori.devid;
    }
};

struct PicPacket:public  MXPacket
{
    PicPacket(size_t l){
        len = l;
        if(len>0)
            paddr =(uint8_t *)malloc(len);
        else
            paddr =nullptr;
    }
    virtual ~PicPacket()
    {
        if(paddr)
        {
            free(paddr);
        }
    }
    std::string picname;
    uint32_t width;
    uint32_t hegiht;
    cv::Mat matimg;
};

#endif