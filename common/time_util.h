#ifndef TIME_UTIL_H
#define TIME_UTIL_H
#include "typedef.h"
#include "shell_util.h"

struct  S_SysTimeInfo {
    string cur_time;
    string sync_method;
    string time_zone;
    string time_zone_file;
};

//获取时区
E_ERROR GetTimeZone(const string &time_zone_file, string &time_zone_number);

//获取系统当前时间, ex: 2019-07-18 12:00:00
string GetSystemTime();
//获取系统当前时间的时间戳, ex: 1567099364
int GetSystemTimeCount();
int GetMillisecond();
string GetSystemTimeWithWeek();
E_ERROR SetSysTimeInfo(const S_SysTimeInfo &info);

//超时等待函数
void WaitTimeout(int timeoutMs);
#endif