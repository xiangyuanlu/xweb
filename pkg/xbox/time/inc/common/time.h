#pragma once
#include <string>
using namespace std;
struct  S_SysTimeInfo {
    string cur_time;
    string sync_method;
    string time_zone;
    string time_zone_file;
};

class Time {
public:
    //获取时区
    static bool GetTimeZone(const string &time_zone_file, string &time_zone_number);
    //获取系统当前时间, ex: 2019-07-18 12:00:00
    static string GetSystemTime();
    //将时间转化为秒数
    static int GetTimeCount(int h, int m, int s);
    //获取系统当前时间的时间戳, ex: 1567099364
    static int GetSystemTimeCount();
    static int GetMillisecond();
    static string GetSystemTimeWithWeek();
    static bool SetSysTimeInfo(const S_SysTimeInfo &info);
    static unsigned int GetTodayMorningCount();
    static string TimestampToString(time_t t,int nType=0);

//睡眠
    static void msleep(int timeoutMs);
};
