#ifndef SIMILARITYTRANSFORM_HPP
#define SIMILARITYTRANSFORM_HPP
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>
namespace FacePreprocess {
    cv::Mat similarTransform(cv::Mat src,cv::Mat dst);
}
#endif