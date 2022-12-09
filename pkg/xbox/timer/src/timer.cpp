#include "common/timer.h"

void Timer::Start(std::function<void()> task, int interval) {
    // is started, do not start again
    if (expired_ == false)
        return;

    // start async timer, launch thread and wait in that thread
    expired_ = false;
    std::thread([this, interval, task]() {
        while (!try_to_expire_) {
            // sleep every interval and do the task again and again until times up
            std::this_thread::sleep_for(std::chrono::milliseconds(interval));
            task();
        }

        {
            // timer be stopped, update the condition variable expired and wake main thread
            std::lock_guard<std::mutex> locker(mutex_);
            expired_ = true;
            expired_cond_.notify_one();
        }
    }).detach();
}

void Timer::StartOnce(std::function<void()> task, int delay) {
    std::thread([delay, task]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
        task();
    }).detach();
}

void Timer::Stop() {
    // do not stop again
    if (expired_)
        return;

    if (try_to_expire_)
        return;

    // wait until timer
    try_to_expire_ = true; // change this bool value to make timer while loop stop
    {
        std::unique_lock<std::mutex> locker(mutex_);
        expired_cond_.wait(locker, [this] {return expired_ == true; });

        // reset the timer
        if (expired_ == true)
            try_to_expire_ = false;
    }
}