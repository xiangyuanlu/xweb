#include <iostream>
#include <chrono>
#include <thread>
#include "common/log.h"
#include "common/string.h"
#include "common/timer.h"
using namespace std;
/*
bool initLog(const unordered_map<string, string> &params) {
    string log_path("/tmp");
    //DEBUG=0,INFO=1,WARNING=2,ERROR=3,FATAL=4, 默认开启所有级别LOG，运行中由配置文件设置级别
    log::logLevel level = log::logLevel::DEBUG;
    bool b_console = false;
    int log_size = 1; //2MB
    int file_count = 2;//2个LOG
    int flush_ttl = 10;//10s刷一次
    if (params.find("dir") != params.end()) {
        log_path = params.at("dir");
    }
    if (params.find("level") != params.end()) {
        int i = atoi(params.at("level").c_str());
        if (i >= 0 && i <= 4)
            level = (log::logLevel) i;
    }
    if (params.find("stderr") != params.end()) {
        if (params.at("stderr") == "true")
            b_console = true;
    }
    if (params.find("size") != params.end()) {
        log_size = atoi(params.at("size").c_str());
        if (log_size <= 0)
            log_size = 1;
    }
    if (params.find("count") != params.end()) {
        file_count = atoi(params.at("count").c_str());
        if (file_count < 1)
            file_count = 2;
    }
    if (params.find("ttl") != params.end()) {
        flush_ttl = atoi(params.at("ttl").c_str());
        if (flush_ttl < 1)
            flush_ttl = 5;
    }

    log::getLog().installLog(log_path, level, b_console, log_size, file_count, flush_ttl, "xweb");
    Infof("log init");
    Errorf("log init");
    return true;
}
*/
void TimerHandler() {
    std::cout << "TimerHandler" << std::endl;
}

int main(int argc, char **argv) {
    Timer timer;
    timer.Start(&TimerHandler, 1000);
    std::this_thread::sleep_for(std::chrono::milliseconds(10000));
    return 0;
}

