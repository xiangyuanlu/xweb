#pragma once
#include <functional>
#include <chrono>
#include <thread>
#include <atomic>
#include <memory>
#include <mutex>
#include <condition_variable>
using namespace std;
class Timer {
public:
    Timer(): expired_(true), try_to_expire_(false){
    }

    Timer(const Timer& timer) {
        expired_ = timer.expired_.load();
        try_to_expire_ = timer.try_to_expire_.load();
    }

    ~Timer() {
        Stop();
    }

    //循环
    void Start(std::function<void()> task, int interval);

    //只执行一次
    void StartOnce(std::function<void()> task, int delay);

    //停止
    void Stop();

private:
    std::atomic<bool> expired_; // timer stopped status
    std::atomic<bool> try_to_expire_; // timer is in stop process
    std::mutex mutex_;
    std::condition_variable expired_cond_;
};
