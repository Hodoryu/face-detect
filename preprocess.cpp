#include <stdio.h>
#include <stdlib.h>
#define __STDC_FORMAT_MACROS
#include <inttypes.h>
#include <stdint.h>
#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#include <math.h>
#include <functional>
#include <iostream>

#include "imgproci.hpp"

#include "similaritytransform.hpp"
using namespace mis_g2d_engin;
#include "preprocess.hpp"
class facealign:public faceaprep
{
public:
    cv::Mat align_face(cv::Mat image,MXPoint<float> imgsize,std::vector<MXPoint<float>> landmark,std::vector<MXPoint<float>> &outlandmaks)
    {
        float  base_w = 96;
        float  base_h = 112;
        float base_lmk[]={30.2946, 51.6963, 65.5318, 51.5014, 48.0252, 71.7366, 33.5493, 92.3655,
        62.7299, 92.2041}; 
        if(imgsize.x != base_w)
        {
            auto slide =  (imgsize.x-base_w)/2;
            for(int i=0;i<5;i++)
            {
                base_lmk[i*2] +=slide;
            }
        }
        if(imgsize.y !=base_h)
        {
            auto slide =  (imgsize.y-base_h)/2;
            for(int i=0;i<5;i++)
            {
                base_lmk[i*2+1] +=slide;
            }
        }
        cv::Mat dst(5,2,CV_32FC1, base_lmk); 
        //memcpy(dst.data, base_lmk, 2 * 5 * sizeof(float));
        cv::Mat src(5,2,CV_32FC1, landmark.data());
        //memcpy(src.data, landmark.data(), 2 * 5 * sizeof(float));

        cv::Mat M = FacePreprocess::similarTransform(src,dst );  // skimage.transform.SimilarityTransform
        cv::Mat warpImg;
        try
        {
            cv::Mat M23 = M.rowRange(0, 2).clone() ;
            float *ptempdata = (float *)M23.data;
            #if 0
            for(int i=0;i<6;i++)
            {
                std::cout<<" "<<ptempdata[i]<< " ";//std::endl;
            }
            std::cout<<std::endl;
            #endif
            cv::warpAffine(image, warpImg, M23, cv::Size(112, 112));
            //cv::warpPerspective(image, warpImg, M, cv::Size(112, 112));
        }
        catch(const cv::Exception& e)
        {
            std::cerr << e.what() << '\n';
        }
        catch (const std::exception& e)
        {
            std::cout << "error: "  << e.what() << std::endl, 1;
        }
        catch(...)
        {
            std::cout << "unknown exception" <<std::endl, 1;
        }
        
        
        GetAffinePoints(landmark,M,outlandmaks);
        return warpImg;
    }
    void GetAffinePoints(std::vector<MXPoint<float>> &landmark, cv::Mat trans, std::vector<MXPoint<float>> &outlandmarks)
    {
        for(int i=0;i<landmark.size();i++)
        {
            MXPoint<float> point;
            point.x = landmark[i].x * trans.at<float>(0,0) + landmark[i].y *  trans.at<float>(0,1) +  trans.at<float>(0,2);
            point.y = landmark[i].x * trans.at<float>(1,0) + landmark[i].y *  trans.at<float>(1,1) +  trans.at<float>(1,2);
            outlandmarks.emplace_back(point);

        }
    }
};

faceaprep *CreatePreProcess(std::string name)
{
    if(name.compare("facequlity")==0)
    {
        return new facealign();
    }
    return nullptr;
}