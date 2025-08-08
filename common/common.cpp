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
#include "common.hpp"
#include <sys/prctl.h>


long long GetTimeStamp()
{
	std::chrono::time_point<std::chrono::system_clock, std::chrono::seconds> tp = std::chrono::time_point_cast<std::chrono::seconds>(std::chrono::system_clock::now());
	auto tmp = std::chrono::duration_cast<std::chrono::seconds>(tp.time_since_epoch());
	std::time_t timestamp = tmp.count();
	return (long long)timestamp;
}

bool SetThreadName(const std::string& name)
{
    std::thread::id tid = std::this_thread::get_id();
    std::string newname = name.substr(0, 15);
    char buf[16] = {'\0'};
    memcpy(buf, newname.c_str(), newname.length());
    return 0 == prctl(PR_SET_NAME, buf);
}


void WritePics(const std::string &filename, void* data, size_t data_len)
{
    auto mfstream = fopen(filename.c_str(), "ab+");
    fwrite(data, 1, data_len, mfstream);
    fclose(mfstream);
}

metax_err_e GetFilesInDir(std::string& path, std::vector<std::string> &files)
{
	DIR *dir = NULL;
    struct dirent *dir_path = NULL;

    dir = opendir(path.c_str());
    if(!dir){
        LOG_INFO("Can't open file {}", path.c_str());
    }

    do {
        dir_path = readdir(dir);
        if (NULL != dir_path) {
            std::string file_name(dir_path->d_name);
            if (("." != file_name) && (".." != file_name)) {
				char file_path[64] = {0};
				snprintf(file_path, 64, "%s/%s", path.c_str(), dir_path->d_name);
				//std::cout<<"image path :"<<file_path<<std::endl;
                files.push_back(file_path);
            }
        } else {
            break;
        }
    } while (1);

    closedir(dir);

    return MX_ERROR_OK;
}

bool ReadBinary(const std::string &path, std::vector<char> &content) {
    std::ifstream fin(path.c_str(), std::ios::binary);
    if (!fin.is_open()) {
        std::cout << "Open file faild! filename: " << path;
        return false;
    }
    fin.seekg(0, std::ios::end);
    size_t size = fin.tellg();
    content.resize(size);
    fin.seekg(0, std::ios::beg);
    fin.read(content.data(), size);
    fin.close();
    return true;
}


void handle_directory(const std::experimental::filesystem::path& path)
{
    if (std::experimental::filesystem::exists(path)) {
        // 如果目录存在，删除目录下所有文件
        for (const auto& entry : std::experimental::filesystem::directory_iterator(path)) {
            std::experimental::filesystem::remove_all(entry);
        }
    } else {
        // 如果目录不存在，创建该目录
        std::experimental::filesystem::create_directories(path);
    }
}

void delete_directory_files(const std::experimental::filesystem::path& path)
{
    if (std::experimental::filesystem::exists(path)) {
        // 如果目录存在，删除目录下所有文件
        for (const auto& entry : std::experimental::filesystem::directory_iterator(path)) {
            std::experimental::filesystem::remove_all(entry);
        }
    }
}


int  CalculateMillsToTimePoint(const std::string& time_point)//02:00
{
	int second_wait = 0;
    time_t now = time(NULL);
	struct tm *p_now;
	p_now = localtime(&now);
	size_t pos1 = time_point.find(':');
	int hour = atoi(time_point.substr(0, pos1).c_str());
	int min = atoi(time_point.substr(pos1+1).c_str());
	cout<<"hour "<<hour<<" min "<<min<<endl;
	if(p_now->tm_hour > hour || (p_now->tm_hour == hour && p_now->tm_min > min)) {
		struct tm p_furture;
		p_furture.tm_isdst = p_now->tm_isdst;
		p_furture.tm_yday = p_now->tm_yday;
		p_furture.tm_wday = p_now->tm_wday;
		p_furture.tm_year = p_now->tm_year;
		p_furture.tm_mon = p_now->tm_mon;
		p_furture.tm_mday = p_now->tm_mday;
		p_furture.tm_hour = 23;
		p_furture.tm_min = 59;
		p_furture.tm_sec = 59;
		time_t today_last_sec  = mktime(&p_furture);
		second_wait = (int)(today_last_sec - now) + hour * 60 * 60 + min * 60;
	}else{
		struct tm p_furture;
		p_furture.tm_isdst = p_now->tm_isdst;
		p_furture.tm_yday = p_now->tm_yday;
		p_furture.tm_wday = p_now->tm_wday;
		p_furture.tm_year = p_now->tm_year;
		p_furture.tm_mon = p_now->tm_mon;
		p_furture.tm_mday = p_now->tm_mday;
		p_furture.tm_hour = hour;
		p_furture.tm_min = min;
		p_furture.tm_sec = 0;
		time_t today_last_sec  = mktime(&p_furture);
		second_wait = (int)(today_last_sec - now);
	}
	return second_wait;
}

std::string GetUTCTime()
{
    time_t now = time(NULL);
	struct tm info;
	char buf[sizeof("2011-10-08T07:07:09.000Z")];
	strftime(buf, sizeof(buf), "%FT%T.000Z", gmtime_r(&now, &info));
	return std::string(buf);

}

std::string GetLocalTime()
{
    time_t now = time(NULL);
	struct tm info;
	char buf[sizeof("2011-10-08T07:07:09.000Z")];
	strftime(buf, sizeof(buf), "%FT%T.000Z", localtime_r(&now, &info));
	return std::string(buf);
}

// std::vector<cv::Point2f> order_points(std::vector<Pp_MXPoint<float>>& pts) {

// }


cv::Mat getSplitMerge(cv::Mat& img)
{
    // 获取图像尺寸
    int h = img.rows;
    int w = img.cols;
    int c = img.channels();

    // 计算上半部分和下半部分的高度
    int upperHeight = int(5.0 / 12 * h);
    int lowerHeight = h - int(1.0 / 3 * h);

    // 分割图像
    cv::Mat img_upper = img(cv::Range(0, upperHeight), cv::Range(0, w));
    cv::Mat img_lower = img(cv::Range(lowerHeight, h), cv::Range(0, w));

    // 调整上半部分图像尺寸
    cv::resize(img_upper, img_upper, cv::Size(img_lower.cols, img_lower.rows));

    // 合并图像
    cv::Mat new_img;
    cv::hconcat(img_upper, img_lower, new_img);

    return new_img;
}