#pragma once

#include <string>
#include "Poco/Timestamp.h"

#define Debugf(...)                            \
    do                                         \
    {                                          \
       Log::getLog().logv(Log::DEBUG,__FILE__, __LINE__, __VA_ARGS__); \
    } while (0)

#define Infof(...)                             \
    do                                         \
    {                                          \
        Log::getLog().logv(Log::INFO,__FILE__, __LINE__, __VA_ARGS__); \
    } while (0)

#define Warnf(...)                             \
    do                                         \
    {                                          \
        Log::getLog().logv(Log::WARNING,__FILE__, __LINE__, __VA_ARGS__); \
    } while (0)

#define Errorf(...)                            \
    do                                         \
    {                                          \
        Log::getLog().logv(Log::ERROR,__FILE__, __LINE__, __VA_ARGS__); \
    } while (0)

#define Fatalf(...)                            \
    do                                         \
    {                                          \
        Log::getLog().logv(Log::FATAL,__FILE__, __LINE__, __VA_ARGS__); \
    } while (0)

 class Log //: private xbrother::util::noncopyable
 {
 public:
     enum logLevel{DEBUG=0,INFO=1,WARNING=2,ERROR=3,FATAL=4};
     //设置日志info级别
     void setLogLevel(logLevel level){ m_level = level;}
     void logv(logLevel level, const char *file,int line,const char *fmt ...);
     //取消日志info级别，输出info以后的级别
     //dir 为日志生成目录
     //level为日志级别
     //stderr日志输出到终端
     //size为单个日志文件的大小
     //num为最大的日志文件个数
     void installLog(const std::string &dir = "/tmp", logLevel level = DEBUG, bool stderr = true,
                     int size = 2, int num = 5,int bufsecs=1,std::string modelName="xboard");
     static Log& getLog();
     //清理log
     void clearLog();

     //
     bool IsDebugEnabled() {return DEBUG == m_level;};

     //日志的信息处理用于设置信号方法
     void proSignal(int sig);
 private:
     struct fileItem{
         std::string fileName_;
         Poco::Timestamp createTime_;
     };
     int m_num;    //日志的个数
     logLevel m_level;
     std::string m_dir;
     //服务名
     std::string m_modelName;
 };
