#ifndef __MULITI_SPDLOG__
#define __MULITI_SPDLOG__

#include <iostream>
#include <string>
#include <sstream>
#include <sys/stat.h>
#include <sys/types.h>
//spdlog 
#include "spdlog/spdlog.h"
#include "spdlog/cfg/env.h"   // support for loading levels from the environment variable
#include "spdlog/sinks/stdout_color_sinks.h"
#include "spdlog/sinks/syslog_sink.h"
#include "spdlog/sinks/rotating_file_sink.h"
#include "spdlog/sinks/basic_file_sink.h"


using namespace spdlog;

#define LOG_TRACE(...)       spdlog::trace(__VA_ARGS__)
#define LOG_DEBUG(...)       spdlog::debug(__VA_ARGS__)
#define LOG_INFO(...)        spdlog::info(__VA_ARGS__)
#define LOG_WARN(...)        spdlog::warn(__VA_ARGS__)
#define LOG_ERROR(...)       spdlog::error(__VA_ARGS__)
#define LOG_CRITICAL(...)    spdlog::critical(__VA_ARGS__)

class SPDLOG
{
private:
	SPDLOG() = default;
	std::shared_ptr<spdlog::logger> logger_ptr_;

public:
	static SPDLOG& getInstance()
	{
		static SPDLOG instance;
		return instance;
	}
	void inline init(std::string logger_name = "log", std::size_t max_size = 1024*1024*10, std::size_t max_files = 5);
	//std::shared_ptr<spdlog::logger> systemlogger() { return logger_ptr_; }

    void inline InitLogger()
    {
        spdlog::cfg::load_env_levels();
        // 创建控制台日志器
        auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        auto file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>("./logs/basic-log.txt", 1048576 * 10, 5);


        // 创建多路复用器并添加两个日志器
        std::vector<spdlog::sink_ptr> sinks{console_sink, file_sink};
        auto multi_sink = std::make_shared<spdlog::logger>("multi_sink", sinks.begin(), sinks.end());
 
        spdlog::register_logger(multi_sink);
        spdlog::set_pattern("[%H:%M:%S %z] [%^%L%$] [thread %t] %v");
    }

    std::shared_ptr<spdlog::logger> GetSystemLogger()
    {
        std::string ident = "metax-targets-qulity";
        if(!logger_ptr_.get()){
            logger_ptr_ = spdlog::syslog_logger_mt("syslog", ident, LOG_PID);
        }
        return logger_ptr_;
    }
};


void inline SPDLOG::init(std::string logger_name, std::size_t max_size, std::size_t max_files)
{
	try {

		/* 通过multi-sink的方式创建复合logger，实现方式为：先分别创建文件sink和控制台sink，并将两者放入sink 向量中，组成一个复合logger */

		/* file sink */
        //spdlog::cfg::load_env_levels();
		auto file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(logger_name, max_size, max_files);
		//file_sink->set_level(spdlog::level::trace);
		//file_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [%t] %v");

		/* 控制台sink */
		auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
		//console_sink->set_level(spdlog::level::trace);
		//console_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [%t] %v");

		/* Sink组合 */
		std::vector<spdlog::sink_ptr> sinks;
		sinks.push_back(console_sink);
		sinks.push_back(file_sink);
		logger_ptr_ = std::make_shared<spdlog::logger>("multi-sink", begin(sinks), end(sinks));
        
		std::cout << "SPDLOG: create spdlog success!" << std::endl;
	}
	catch (const spdlog::spdlog_ex& ex) {
		perror("spdlog init error.");
	}
}

#endif


