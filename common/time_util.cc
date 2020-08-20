#include <time.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <sstream>
#include <iostream>
#include <chrono>
#include <sys/time.h>

#include "time_util.h"
#include "string_util.h"
#include "shell_util.h"
#include "file_util.h"
#include "json/CJsonObject.h"
using namespace std;
using  namespace chrono;

E_ERROR SetSysTimeInfo(const S_SysTimeInfo &timeInfo) {
    //设置时钟
    if (timeInfo.cur_time.size() > 0) {
        //设置系统时钟 //将系统时钟同步到硬件时钟，系统重启后能够使用新的时间
#ifdef ARMV5_GLIBC
        writeSystemCmdWithoutResult("date -s \"" + timeInfo.cur_time + "\" && hwclock -uw");
#else
        writeSystemCmdWithoutResult("date -s \"" + timeInfo.cur_time + "\" && hwclock -w");
#endif

    }
    //设置时区
    if (timeInfo.time_zone_file.size() > 0) {
        string content;
        if (!ReadFile(timeInfo.time_zone_file, content)) {
            Errorf("ReadFile fail:%s", timeInfo.time_zone_file.c_str());
            return ERROR_READ_FAIL;
        }
        CJsonObject contentObj(content);
        string timezonePath;
        if (!contentObj["timezone"].Get(timeInfo.time_zone, timezonePath)) {
            Errorf("Get time_zone fail:%s", timeInfo.time_zone.c_str());
            return ERROR_READ_FAIL;
        }
        string currentTimezone;
        if (!contentObj.Get("current_timezone", currentTimezone)) {
            Errorf("Get current_timezone fail");
            return ERROR_READ_FAIL;
        }

        string cmd = "ln -sf " + timezonePath + " " + currentTimezone;
        writeSystemCmdWithoutResult(cmd);
    }

    return ERROR_NONE;
}

//格式："2019-07-18 12:00:00"
string GetSystemTime() {
    time_t now_time = time(NULL);
    tm * t_tm = localtime(&now_time);
    ostringstream ostr;
    auto formatOutput = [&](int n) {
        if (n >= 0 && n <= 9) {
            return "0" + to_string(n);
        } else {
            return to_string(n);
        }
    };
    ostr << t_tm->tm_year + 1900 << "-" << formatOutput(t_tm->tm_mon + 1) << "-" << formatOutput(t_tm->tm_mday)
         << " " << formatOutput(t_tm->tm_hour) << ":" << formatOutput(t_tm->tm_min) << ":" << formatOutput(t_tm->tm_sec);
    return ostr.str();
}

//带有星期的时间格式
string GetSystemTimeWithWeek() {
    vector<string> wday = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    vector<string> wday2 = {"星期天", "星期一", "星期二", "星期三", "星期四", "星期五", "星期六"};
    time_t now_time = time(NULL);
    tm * t_tm = localtime(&now_time);
    auto formatOutput = [&](int n) {
        if (n >= 0 && n <= 9) {
            return "0" + to_string(n);
        } else {
            return to_string(n);
        }
    };
    ostringstream ostr;
    ostr << t_tm->tm_year + 1900 << "-" << formatOutput(t_tm->tm_mon + 1) << "-" << formatOutput(t_tm->tm_mday)
         << " " << formatOutput(t_tm->tm_hour) << ":" <<formatOutput(t_tm->tm_min) << ":" << formatOutput(t_tm->tm_sec) << " " << wday2[t_tm->tm_wday];
    return ostr.str();
}

int GetSystemTimeCount() {
    chrono::time_point<chrono::system_clock, chrono::milliseconds> tp = chrono::time_point_cast<chrono::milliseconds>(chrono::system_clock::now());
    time_t timeCount = tp.time_since_epoch().count();
    return time(&timeCount);
}

int GetMillisecond() {
    struct timeval tv;
    struct timezone tz;
    gettimeofday(&tv, &tz);
    return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}
E_ERROR GetTimeZone(const string &time_zone_file, string &time_zone_number) {
    string result;
    string content;
    if (!ReadFile(time_zone_file, content)) {
        Errorf("ReadFile fail:%s", time_zone_file.c_str());
        return ERROR_READ_FAIL;
    }
    CJsonObject contentObj(content);

    string currentTimezone;
    if (!contentObj.Get("current_timezone", currentTimezone)) {
        Errorf("Get current_timezone fail");
        return ERROR_READ_FAIL;
    }

    if (!CanAccess(currentTimezone)) {
        Errorf("CurrentTimezone %s not exist",currentTimezone.c_str());
        return ERROR_FILE_NOT_EXIST;
    }
    string cmd = "ls -l " + currentTimezone;
    writeSystemCmdWithResultNoEndl(cmd, result);
    std::vector<string> vctResult = splitString(result, " ");
    string cur_time_zone_path = vctResult[vctResult.size() - 1];

    string temp_timezone_path;

    for (int i = 1; i <= 51; i++) {
        string key = to_string(i);
        if (!contentObj["timezone"].Get(key, temp_timezone_path)) {
            Errorf("Get time_zone fail:%s", key.c_str());
            return ERROR_READ_FAIL;
        }
        if (temp_timezone_path == cur_time_zone_path) {
            time_zone_number = key;
            break;
        }
    }

    return ERROR_NONE;
}

//超时等待函数
void WaitTimeout(int timeoutMs) {
    auto start = system_clock::now();
    auto end = system_clock::now();
    auto duration = duration_cast<microseconds>(end - start);
    int ms = duration.count() * microseconds::period::num;
    Errorf("start wait");
    while (ms < timeoutMs * 1000) {
        end = system_clock::now();
        duration = duration_cast<microseconds>(end - start);
        ms = duration.count() * microseconds::period::num;
    }
}