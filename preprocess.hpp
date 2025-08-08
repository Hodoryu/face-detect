#ifndef PREPROCESS_HPP
#define PREPROCESS_HPP
#include "imgproci.hpp"
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>

class faceaprep
{
public:
    virtual cv::Mat align_face(cv::Mat image,MXPoint<float> imgsize,std::vector<MXPoint<float>> landmark,std::vector<MXPoint<float>> &outlandmaks)=0;
};
faceaprep *CreatePreProcess(std::string name);
#endif