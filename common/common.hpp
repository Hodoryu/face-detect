/*********************************************************************************************************
*
*    Copyright © 2022 MetaX Integrated Circuits (Shanghai) Co., Ltd. All Rights Reserved.
*
*    The information presented in this software and associated documentation files (hereinafter
*    collectively referred to as "Software") belongs to MetaX Integrated Circuits (Shanghai) Co., Ltd.
*    and/or its affiliates (hereinafter collectively referred to as "MetaX"). Without prior written
*    permission from MetaX, no entity or individual has the right to obtain a copy of this Software
*    to deal in the Software, including but not limited to use, copy, modify, merge, publish,
*    distribute, sublicense, and/or sell copies of the Software or substantial portions of the Software.
*
*    The Software is provided for reference only, without warranty of any kind, either express or
*    implied, including but not limited to the warranty of merchantability, fitness for any purpose
*    and/or noninfringement. In no case shall MetaX be liable for any claim, damage or other
*    liability arising from, out of or in connection with the Software. 
* 
*    MetaX reserves the right, at its sole discretion, to change, modify, add or remove portions of 
*    the Software, at any time. MetaX reserves all the right for the final explanation. 
* 
*    MetaX, 沐曦, and other MetaX icons are trademarks of MetaX Integrated Circuits (Shanghai) 
* 
*******************************************************************************************************/
#ifndef __METAX_COMMON_HH__
#define __METAX_COMMON_HH__
#include <cstring>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <dirent.h>
#include <string>
#include <chrono>
#include <vector>
#include <list>
#include <algorithm>
#include <functional>
#include <thread>
#include <unordered_map>
#include <mutex>
#include <shared_mutex>
#include <fstream>
#include <iostream>
#include <experimental/filesystem>
#include "atomic"
#include "uuid/uuid.h"
#include "multispdlog.hpp"
#include <opencv2/opencv.hpp>
#include "Inferencei.hpp"
#include "postprocess.hpp"

using namespace std;
typedef int metax_err_e;

#define METAX_SAFE_RELEASE_POINT(ptr) \
    if (ptr != nullptr) {                \
        delete ptr;                      \
        ptr = nullptr;                   \
    }

#define METAX_SAFE_RELEASE_POINT_ARRAY(ptr_array) \
    if (ptr_array != nullptr) {                      \
        delete[] ptr_array;                          \
        ptr_array = nullptr;                         \
    }

#define SMETAX_SAFE_RELEASE_SHAREPOINT(share_ptr) \
    if (share_ptr.get() != nullptr) {              \
        share_ptr.reset();                          \
    }

//write read lock
typedef std::shared_mutex rw_mutex;
typedef std::unique_lock<rw_mutex> writelock;
typedef std::shared_lock<rw_mutex> readlock;

typedef std::recursive_mutex recu_mutex;
typedef std::unique_lock<recu_mutex> recuLock;


typedef enum metax_error { MX_ERROR_OK = 0,
                        MX_ERROR_FAIL,
                        MX_ERROR_DATA_INVALID,
                        MX_ERROR_NULL,
                        MX_ERROR_PARAMS_INVALID,
                        MX_ERROR_COMMON,
                        MX_ERROR_NETWORK,
                        MX_ERROR_TYPE_ERROR,
                        MX_ERROR_PIPELINE_TYPE,
                        MX_ERROR_DATA_FORMAT,
                        MX_ERROR_FILE_NOTEXIST,
                        MX_ERROR_FILE_FORMAT,
                        MX_ERROR_MODEL_LOAD_FAIL,
                        MX_ERROR_MODEL_RESOUCE_NULL,
                        MX_ERROR_MODEL_NOT_EXIST } mx_error_e;



    #define CHECK_RESULT(ret)                                                     \
        do { 						                                              \
            if (ret != MX_ERROR_OK)   {                                           \
                LOG_ERROR("check result fail errcode:{}.", ret);  \
                return ret;                                                       \
            }                                                                     \
        } while(0)


    #define EXPECT_EQ(ret, result)                                               \
        do{                                                                      \
            if(ret != result) {                                                  \
                LOG_ERROR("check result fail errcode:{}.", ret); \
            }                                                                    \
        }while(0)

    #define EXPECT_EQ_RET(ret, result, funcname)                                                    \
        do{                                                                                         \
            if(ret != result) {                                                                     \
                LOG_ERROR("call func: {1} check result fail errcode:{0}.", ret, funcname);  \
                return ret;                                                                         \
            }                                                                                       \
        }while(0)

    #define FUNC_SAFE_CALL(func)                                                 \
        do {                                                                     \
            auto ret = func;                                                     \
            if (ret != MX_ERROR_OK) {                                            \
            LOG_ERROR("func call with error code :{}", ret);         \
            return ret;                                                          \
            }                                                                    \
        } while (0)


#define MEMORY_POOL_MAX_SIZE 2000
#define TARGET_HUMAN "human"
#define TARGET_FACE "face"
#define TARGET_CAR "car"
#define TARGET_BICYCLE "bicycle"

enum Priority {
    PRIORITY_LOWEST = 0,
    PRIORITY_LOW,
    PRIORITY_NORMAL,
    PRIORITY_HIGH,
    PRIORITY_HIGHEST
};

//10:人体 11:人脸 12:非机动车 13:三轮车  14:汽车
typedef enum DstTypeEnumTag
{
    DST_TYPE_PERSION = 10,
    DST_TYPE_FACE, //人脸
    DST_TYPE_TWO_WHEELER, //非机动车 
    DST_TYPE_THREE_WHEELER, //三轮测
    DST_TYPE_FOUR_WHEELER //汽车
}DstTypeEnum;

typedef struct ImageDetectStruct_{

    ImageDetectStruct_()
    : targettype(DstTypeEnum::DST_TYPE_FACE)
    , data(std::string(""))
    , imageType(std::string("jpeg"))
    , dataLength(0)
    , imageid(std::string(""))
    , width(0)
    , height(0)
    {};
    DstTypeEnum targettype;
    std::string data;
    std::string imageType;
    int dataLength;
    std::string imageid;
    int width;
    int height;

}ImageDetectStruct, *ImageDetectStructPtr;
typedef std::shared_ptr<ImageDetectStruct> ImageDetectStructSptr;


typedef struct ImageQulityResultStruct_{

    ImageQulityResultStruct_()
    : targettype(DstTypeEnum::DST_TYPE_FACE)
    , receivetime(std::string(""))
    , detecttime(std::string("jpeg"))
    , score(0.0f)
    , imageid(std::string(""))
    {

    };
    DstTypeEnum targettype;
    std::string receivetime;
    std::string detecttime;
    float score;
    std::string imageid;

}ImageQulityResultStruct, *ImageQulityResultStructPtr;
typedef std::shared_ptr<ImageQulityResultStruct> ImageQulityResultStructSptr;

long long GetTimeStamp();

std::string GetUTCTime(); //2021-05-18T23:09:06.000Z

std::string GetLocalTime();//2021-05-18T23:09:06.000

bool SetThreadName(const std::string& name);

metax_err_e GetFilesInDir(std::string& path, std::vector<std::string> &files);

bool ReadBinary(const std::string &path, std::vector<char> &content);

inline std::string GenUuid(void)
{
    uuid_t uuid;

    char buf[37] = { 0 };
    uuid_generate(uuid);
    uuid_unparse(uuid, buf);

    return std::string(buf);
}

void handle_directory(const std::experimental::filesystem::path& path);

void delete_directory_files(const std::experimental::filesystem::path& path);

int CalculateMillsToTimePoint(const std::string& time_point);

static std::vector<cv::Point2f> order_points(std::vector<Pp_MXPoint<float>>& pts)
{
    std::vector<cv::Point2f> rect(4);
    float sum[4];
    float diff[4];

    // 计算每个点的横纵坐标之和
    sum[0] = pts[0].x + pts[0].y;
    sum[1] = pts[1].x + pts[1].y;
    sum[2] = pts[2].x + pts[2].y;
    sum[3] = pts[3].x + pts[3].y;

    // 找到横纵坐标之和最小的点作为左上角点
    int min_sum_idx = 0;
    for (int i = 1; i < 4; ++i) {
        if (sum[i] < sum[min_sum_idx]) {
            min_sum_idx = i;
        }
    }
    rect[0] = cv::Point2f(pts[min_sum_idx].x, pts[min_sum_idx].y);

    // 找到横纵坐标之和最大的点作为右下角点
    int max_sum_idx = 0;
    for (int i = 1; i < 4; ++i) {
        if (sum[i] > sum[max_sum_idx]) {
            max_sum_idx = i;
        }
    }
    rect[2] = cv::Point2f(pts[max_sum_idx].x, pts[max_sum_idx].y);

    // 计算每个点的横纵坐标之差
    diff[0] = pts[0].x - pts[0].y;
    diff[1] = pts[1].x - pts[1].y;
    diff[2] = pts[2].x - pts[2].y;
    diff[3] = pts[3].x - pts[3].y;

    // 找到横纵坐标之差最小的点作为左下角点
    int min_diff_idx = 0;
    for (int i = 1; i < 4; ++i) {
        if (diff[i] < diff[min_diff_idx]) {
            min_diff_idx = i;
        }
    }
    rect[3] = cv::Point2f(pts[min_diff_idx].x, pts[min_diff_idx].y);

    // 找到横纵坐标之差最大的点作为右上角点
    int max_diff_idx = 0;
    for (int i = 1; i < 4; ++i) {
        if (diff[i] > diff[max_diff_idx]) {
            max_diff_idx = i;
        }
    }
    rect[1] = cv::Point2f(pts[max_diff_idx].x, pts[max_diff_idx].y);

    return rect;
}

static bool setPriority(Priority priority = PRIORITY_NORMAL, std::thread::native_handle_type threadId = 0) {
    static int Min = sched_get_priority_min(SCHED_OTHER);
    if (Min == -1) {
        return false;
    }
    static int Max = sched_get_priority_max(SCHED_OTHER);
    if (Max == -1) {
        return false;
    }
    static int Priorities[] = {Min, Min + (Max - Min) / 4, Min + (Max - Min) / 2, Min + (Max - Min) * 3 / 4, Max};

    if (threadId == 0) {
        threadId = pthread_self();
    }
    struct sched_param params;
    params.sched_priority = Priorities[priority];
    return pthread_setschedparam(threadId, SCHED_OTHER, &params) == 0;
}

static void SplitImageType(const std::vector<ImageDetectStructSptr>& images, std::vector<ImageDetectStructSptr>& images_face, std::vector<ImageDetectStructSptr>& images_human, std::vector<ImageDetectStructSptr>& images_car, std::vector<ImageDetectStructSptr>& images_bicyle)
{
    for(auto it : images){
        if(it->targettype == DstTypeEnum::DST_TYPE_FACE){
            images_face.push_back(it);
            continue;
        }

        if(it->targettype == DstTypeEnum::DST_TYPE_PERSION){
            images_human.push_back(it);
            continue;
        };


        if(it->targettype == DstTypeEnum::DST_TYPE_FOUR_WHEELER){
            images_car.push_back(it);
            continue;
        };

        if(it->targettype == DstTypeEnum::DST_TYPE_THREE_WHEELER || it->targettype == DstTypeEnum::DST_TYPE_TWO_WHEELER){
            images_bicyle.push_back(it);
            continue;
        };
    }
}

static bool CheckDstTypeEnum(int value) {
    switch (value) {
        case DST_TYPE_PERSION:
        case DST_TYPE_FACE:
        case DST_TYPE_TWO_WHEELER:
        case DST_TYPE_THREE_WHEELER:
        case DST_TYPE_FOUR_WHEELER:
            return true;
        default:
            return false;
    }
}

inline float getHumanScore(float image_quality_score, float area_rate, float face_conf, float face_quality_score) 
{
    float a = 0.25;
    float b = 0.1;
    float c = 0.3;
    float d = 0.35;
    float score = a * image_quality_score + b * area_rate + c * face_conf + d * face_quality_score;
    return score;
}

inline float getFaceScore(float image_quality_score, float area_rate, float face_quality_score)
{
    float a = 0.2;
    float b = 0.1;
    float c = 0.35;
    float d = 0.35;
    float face_conf = 0.9;
    float score = a * image_quality_score + b * area_rate + c * face_conf  + d * face_quality_score;
    return score;
}

inline float getCarScore(float image_quality_score, float area_rate, float plate_det_conf, int plate_length)
{
    float a = 0.3;
    float b = 0.1;
    float c = 0.3;
    float d = 0.3;
    float plate_length_score;
    if (plate_length == 7 || plate_length == 8) {
        plate_length_score = 1.0;
    } else {
        plate_length_score = plate_length / 8.0;
    }
    float score = a * image_quality_score + b * area_rate + c * plate_det_conf + d * plate_length_score;
    return score;
}

inline float getCycleScore(float image_quality_score, float area_rate)
{
    float a = 0.9;
    float b = 0.1;
    float score = a * image_quality_score + b * area_rate;
    return score;
}

// 整合函数
static float GetTargetsScore(const std::string& type, float image_quality_score, float area_rate, float arg1 = 0.0, float arg2 = 0.0) {
    if (type == "human") {
        return getHumanScore(image_quality_score, area_rate, arg1, arg2);
    } else if (type == "face") {
        return getFaceScore(image_quality_score, area_rate, arg1);
    } else if (type == "car") {
        return getCarScore(image_quality_score, area_rate, arg1, arg2);
    } else if (type == "bicycle") {
        return getCycleScore(image_quality_score, area_rate);
    } else {
        return 0.0f;
    }
}

cv::Mat getSplitMerge(cv::Mat& img);
#endif

