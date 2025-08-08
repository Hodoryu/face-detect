#ifndef CPUDECODER_HPP
#define CPUDECODER_HPP

struct cpuinputdata:public GeneralInput
{
    std::vector<uint8_t> dst_data;
    //uint64_t packet_index;
};
struct cpudecodermetadata:public InputMetadata
{
    cpudecodermetadata(int ow,int oh):oriwidth(ow),oriheight(oh)
    {

    }
    int oriwidth;
    int oriheight;
};
class cpudecoder
{
public:
    cv::Mat PutPath(const char *filpath);
    static std::shared_ptr<GeneralInput> ModelPrepost(cv::Mat img,int dstw,int dsth);
    static std::shared_ptr<GeneralInput> ModelPrepostNopadding(cv::Mat img,int dstw,int dsth);
    static std::shared_ptr<GeneralInput> ModelPrepostTobgrP(cv::Mat img);
    static std::shared_ptr<GeneralInput> ImageQulitypreProcess(const cv::Mat& inputImage,int dstw,int dsth);
    static std::tuple<std::shared_ptr<GeneralInput>, float, int, int> Letterbox_pre_processing(const cv::Mat& img, int dstw, int dsth);
};



#endif