#include <time.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sstream>
#include <iostream>
#include <chrono>
#include <sys/time.h>
#include <thread>

#include "common/file.h"
#include "common/shell.h"
#include "common/string.h"
#include "common/CJsonObject.h"
#include "common/time.h"
#include "common/log.h"

using namespace std;
using namespace chrono;

string Time::TimestampToString(time_t t, int nType) {
    t = t + 28800; //偏移八个时区
    struct tm *p;
    char s[32];
    string strTime = "";
    p = gmtime(&t);
    switch (nType) {
        case 0: {
            strftime(s, 32, "%Y-%m-%d %H:%M:%S", p);
            strTime = s;
            break;
        }
        case 1: {
            strftime(s, 32, "%Y-%m-%d", p);
            strTime = s;
            break;
        }
        case 2: {
            strftime(s, 32, "%H:%M:%S", p);
            strTime = s;
            break;
        }
    }
    return strTime;
}

unsigned int Time::GetTodayMorningCount() {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    tm->tm_hour = 0;
    tm->tm_min = 0;
    tm->tm_sec = 0;
    return mktime(tm);
}

bool Time::SetSysTimeInfo(const S_SysTimeInfo &timeInfo) {
    //设置时区
    if (timeInfo.time_zone_file.size() > 0) {
        CJsonObject obj;
        if (!obj.ParseFile(timeInfo.time_zone_file)) {
            Errorf("SetSysTimeInfo parse %s fail", timeInfo.time_zone_file.c_str());
            return false;
        }
        string timezonePath;
        if (!obj["timezone"].Get(timeInfo.time_zone, timezonePath)) {
            return false;
        }

        string cmd = "ln -sf " + timezonePath + " /etc/localtime";
        Shell::ExecCmdWithoutResult(cmd);
        Shell::ExecCmdWithoutResult("hwclock -uw");
    }

    //设置时钟
    if (timeInfo.cur_time.size() > 0) {
        //设置系统时钟 //将系统时钟同步到硬件时钟，系统重启后能够使用新的时间
        Shell::ExecCmdWithoutResult("date -s \"" + timeInfo.cur_time + "\" && hwclock -uw");
    }

    return true;
}

//格式："2019-07-18 12:00:00"
string Time::GetSystemTime() {
    time_t now_time = time(NULL);
    tm *t_tm = localtime(&now_time);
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
string Time::GetSystemTimeWithWeek() {
    vector <string> wday = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    vector <string> wday2 = {"星期天", "星期一", "星期二", "星期三", "星期四", "星期五", "星期六"};
    time_t now_time = time(NULL);
    tm *t_tm = localtime(&now_time);
    auto formatOutput = [&](int n) {
        if (n >= 0 && n <= 9) {
            return "0" + to_string(n);
        } else {
            return to_string(n);
        }
    };
    ostringstream ostr;
    ostr << t_tm->tm_year + 1900 << "-" << formatOutput(t_tm->tm_mon + 1) << "-" << formatOutput(t_tm->tm_mday)
         << " " << formatOutput(t_tm->tm_hour) << ":" << formatOutput(t_tm->tm_min) << ":" << formatOutput(t_tm->tm_sec) << " " << wday2[t_tm->tm_wday];
    return ostr.str();
}

int Time::GetTimeCount(int h, int m, int s) {
    return (h * 60 * 60 + m * 60 + s);
}

int Time::GetSystemTimeCount() {
    string result;
    Shell::ExecCmdWithResultNoEndl("date +%s", result);
    return String::DecStringToInt(result);
}

int Time::GetMillisecond() {
    struct timeval tv;
    struct timezone tz;
    gettimeofday(&tv, &tz);
    return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

bool Time::GetTimeZone(const string &time_zone_file, string &time_zone_number) {
    string result;
    if (!File::Exist("/etc/localtime")) {
        Errorf("GetTimeZone /etc/localtime not exist");
        return false;
    }
    Shell::ExecCmdWithResultNoEndl("ls -l /etc/localtime", result);
    std::vector <string> results = String::Split(result, " ");
    if (results.size() == 0) {
        Errorf("GetTimeZone results is null");
        return false;
    }
    string cur_time_zone_path = results[results.size() - 1];
    std::vector<string> timezone_keys = String::Split(result, "/");
    if (timezone_keys.size() == 0) {
        Errorf("timezone keys is null");
        return false;
    }
    string timezone_key = timezone_keys[timezone_keys.size() - 1];

    CJsonObject contentObj;
    if (!contentObj.ParseFile(time_zone_file)) {
        Errorf("GetTimeZone parse fail: %s", time_zone_file.c_str());
        return false;
    }
    string temp_timezone_path;
    for (int i = 1; i <= contentObj["timezone"].GetKeyList().size(); i++) {
        string tmp = to_string(i);
        if (!contentObj["timezone"].GetKey(tmp)) {
            continue;
        }
        if (String::Contain(contentObj["timezone"](tmp), timezone_key)) {
            time_zone_number = tmp;
            return true;
        }
    }
    return false;
}

//超时等待
void Time::msleep(int timeoutMs) {
    std::this_thread::sleep_for(std::chrono::milliseconds(timeoutMs));
}
