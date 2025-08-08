
#include <stdio.h>
#include <stdlib.h>
#define __STDC_FORMAT_MACROS
#include <inttypes.h>
#include <stdint.h>
#include <vector>
#include <list>
#include <map>
#include <mutex>
#include <thread>
#include <unistd.h>
#include <string>
#include <functional>
#include <algorithm>
#include <queue>
#include <dirent.h>
#include <atomic>
#include <condition_variable>
#include <iostream>     
#include <sstream>
#include <math.h>

#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>

#include "Inferencei.hpp"
using namespace msi_dla_engin;
#include "cpudecoder.hpp"
#include <tuple>
#include "common.hpp"


cv::Mat cpudecoder::PutPath(const char *filpath)
{
    auto matimag = cv::imread(filpath);
}
std::shared_ptr<GeneralInput> cpudecoder::ModelPrepost(cv::Mat matimg,int dstw,int dsth)
{
    int width = matimg.cols;
    int height =matimg.rows;
    if(matimg.cols != matimg.rows)
    {
        int maxhw= std::max(width,height);
        cv::Mat newimg = cv::Mat::zeros(maxhw,maxhw,CV_8UC3);

        cv::Mat img3 =newimg(cv::Range(0,matimg.rows),cv::Range(0,matimg.cols)); 
        matimg.copyTo(img3);
        //cv::copyTo(matimg,newimg);
        cv::Mat resizedmat;
        cv::resize(newimg,resizedmat,cv::Size(dstw,dsth));
        //BGR to BGRP 
        auto bgrpdata = std::make_shared<cpuinputdata>();
        //std::vector<float> dst_data;
        std::vector<cv::Mat> bgrChannels(3);
        cv::split(resizedmat, bgrChannels);
        for (auto i = 0; i < bgrChannels.size(); i++)
        {
            std::vector<uint8_t> data = std::vector<uint8_t>(bgrChannels[i].reshape(1, 1));
            bgrpdata->dst_data.insert(bgrpdata->dst_data.end(), data.begin(), data.end());
        }
        bgrpdata->datat    = MX_UINT8_;
        bgrpdata->data     = bgrpdata->dst_data.data();
        bgrpdata->datalen  = bgrpdata->dst_data.size();
        bgrpdata->memtype  = MX_HOST_MEM;

#if 0 
        snprintf(picname,32,"./%d_%d_%d_p.bgrp",dstw,dsth,picnun++);
        pstream =fopen(picname,"w+b");
        if(pstream)
        {
            fwrite(bgrpdata->dst_data.data(),1,bgrpdata->dst_data.size(),pstream);
            fclose(pstream);
        }
#endif
        return bgrpdata;
    }
    else
    {
        cv::Mat resizedmat;
        cv::resize(matimg,resizedmat,cv::Size(dstw,dsth));

        //BGR to BGRP 
        auto bgrpdata = std::make_shared<cpuinputdata>();
        //std::vector<float> dst_data;
        std::vector<cv::Mat> bgrChannels(3);
        cv::split(resizedmat, bgrChannels);
        for (auto i = 0; i < bgrChannels.size(); i++)
        {
            std::vector<float> data = std::vector<float>(bgrChannels[i].reshape(1, 1));
            bgrpdata->dst_data.insert(bgrpdata->dst_data.end(), data.begin(), data.end());
        }
        bgrpdata->datat    = MX_UINT8_;
        bgrpdata->data     = bgrpdata->dst_data.data();
        bgrpdata->datalen  = bgrpdata->dst_data.size();
        bgrpdata->memtype  = MX_HOST_MEM;
        return bgrpdata;
    }
}
std::shared_ptr<GeneralInput> cpudecoder::ModelPrepostNopadding(cv::Mat img,int dstw,int dsth)
{
    cv::Mat resizedmat;
    cv::resize(img,resizedmat,cv::Size(dstw,dsth));

    //BGR to BGRP 
    auto bgrpdata = std::make_shared<cpuinputdata>();
    //std::vector<float> dst_data;
    std::vector<cv::Mat> bgrChannels(3);
    cv::split(resizedmat, bgrChannels);
    for (auto i = 0; i < bgrChannels.size(); i++)
    {
        std::vector<uint8_t> data = std::vector<uint8_t>(bgrChannels[i].reshape(1, 1));
        bgrpdata->dst_data.insert(bgrpdata->dst_data.end(), data.begin(), data.end());
    }
    bgrpdata->datat    = MX_UINT8_;
    bgrpdata->data     = bgrpdata->dst_data.data();
    bgrpdata->datalen  = bgrpdata->dst_data.size();
    bgrpdata->memtype  = MX_HOST_MEM;
    return bgrpdata;
}
std::shared_ptr<GeneralInput> cpudecoder::ModelPrepostTobgrP(cv::Mat img)
{
    auto bgrpdata = std::make_shared<cpuinputdata>();
    //std::vector<float> dst_data;
    std::vector<cv::Mat> bgrChannels(3);
    cv::split(img, bgrChannels);
    for (auto i = 0; i < bgrChannels.size(); i++)
    {
        std::vector<uint8_t> data = std::vector<uint8_t>(bgrChannels[i].reshape(1, 1));
        bgrpdata->dst_data.insert(bgrpdata->dst_data.end(), data.begin(), data.end());
    }
    bgrpdata->datat    = MX_UINT8_;
    bgrpdata->data     = bgrpdata->dst_data.data();
    bgrpdata->datalen  = bgrpdata->dst_data.size();
    bgrpdata->memtype  = MX_HOST_MEM;
    return bgrpdata;
}

//letterbox
std::shared_ptr<GeneralInput>  cpudecoder::ImageQulitypreProcess(const cv::Mat& inputImage,int dstw,int dsth)
{
    int height = inputImage.rows;
    int width = inputImage.cols;
    int size = std::max(height, width);
    
    // 计算边框大小
    int top = 0;
    int bottom = 0;
    int left = 0;
    int right =0;
    if(height < size){
        top = (size - height) / 2;
        bottom = size - height - top;
    }

    if (width < size){
        left = (size - width) / 2;
        right = size - width - top;
    }

    // 添加边框使图像成为正方形
    cv::Mat squaredImg;
    cv::copyMakeBorder(inputImage, squaredImg, top, bottom, left, right, cv::BORDER_CONSTANT, cv::Scalar(0,0,0));
    //cv::imwrite("./squaredImg.jpg", squaredImg);
    //调整图像大小至目标尺寸
    cv::Mat resizedImg;
    cv::resize(squaredImg, resizedImg, cv::Size(dstw, dsth));
    //cv::imwrite("./resizedImg.jpg", resizedImg);
    //BGR to BGRP 
    auto bgrpdata = std::make_shared<cpuinputdata>();
    std::vector<cv::Mat> bgrChannels(3);
    cv::split(resizedImg, bgrChannels);
    for (auto i = 0; i < bgrChannels.size(); i++)
    {
        std::vector<uint8_t> data = std::vector<uint8_t>(bgrChannels[i].reshape(1, 1));
        bgrpdata->dst_data.insert(bgrpdata->dst_data.end(), data.begin(), data.end());
    }
    bgrpdata->datat    = MX_UINT8_;
    bgrpdata->data     = bgrpdata->dst_data.data();
    bgrpdata->datalen  = bgrpdata->dst_data.size();
    bgrpdata->memtype  = MX_HOST_MEM;
    
    return bgrpdata;
}


std::tuple<std::shared_ptr<GeneralInput>, float, int, int> cpudecoder::Letterbox_pre_processing(const cv::Mat& img, int dstw, int dsth) {
    // letter_box
    int h = img.rows;
    int w = img.cols;
    float r = std::min((float)dsth / h, (float)dstw / w);
    int new_h = static_cast<int>(h * r);
    int new_w = static_cast<int>(w * r);
    int top = static_cast<int>((dsth - new_h) / 2);
    int left = static_cast<int>((dstw - new_w) / 2);
    int bottom = dsth - new_h - top;
    int right = dstw - new_w - left;

    cv::Mat img_resize;
    cv::resize(img,img_resize,cv::Size(new_w,new_h));
    cv::Mat img_padded;
    cv::copyMakeBorder(img_resize, img_padded, top, bottom, left, right, cv::BORDER_CONSTANT, cv::Scalar(114, 114, 114));

    auto bgrpdata = std::make_shared<cpuinputdata>();
    std::vector<cv::Mat> bgrChannels(3);
    cv::split(img_padded, bgrChannels);
    for (auto i = 0; i < bgrChannels.size(); i++)
    {
       std::vector<uint8_t> data = std::vector<uint8_t>(bgrChannels[i].reshape(1, 1));
       bgrpdata->dst_data.insert(bgrpdata->dst_data.end(), data.begin(), data.end());
    }

    // std::ifstream fin("./img.bin", std::ios::binary);
    // if (!fin.is_open()) {
    //     std::cout<<"read img.bin file error"<<std::endl;
    // }
    // fin.seekg(0, std::ios::end);
    // size_t size = fin.tellg();
    // bgrpdata->dst_data.resize(size);
    // fin.seekg(0, std::ios::beg);
    // fin.read(bgrpdata->dst_data.data(), size);
    // fin.close();


    //auto mfstream = fopen("./cppdetectplate.bin", "ab+");
    //fwrite(bgrpdata->dst_data.data(), 1, bgrpdata->dst_data.size(), mfstream);
    //fclose(mfstream);
    bgrpdata->datat    = MX_UINT8_;
    bgrpdata->data     = bgrpdata->dst_data.data();
    bgrpdata->datalen  = bgrpdata->dst_data.size();
    bgrpdata->memtype  = MX_HOST_MEM;

    return std::make_tuple(bgrpdata, r, left, top);
}
