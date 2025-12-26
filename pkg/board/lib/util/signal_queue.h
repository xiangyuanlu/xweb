//对于同一个信号有多个处理方法
#ifndef XBOARD2_SIGNAL_QUEUE_H
#define XBOARD2_SIGNAL_QUEUE_H

#include <vector>
#include <functional>
#include "handy/util.h"
#include "handy/daemon.h"
#include <signal.h>
#include <iostream>

namespace xbrother{
    namespace util{
        typedef std::function<void(int signal)> signalNotify;
        template<int sig=SIGUSR1>
        class signalQueue:private handy::noncopyable {
        public:
            signalQueue():signal_(sig){
                //启动信号注册
                ::signal(signal_,[](int signum){

                });
                /*
            handy::Signal::signal(signal_,[]{
                std::cout<<"signal_:"<<signal_<<std::endl;
                for(auto &f : notifys_){
                    f(signal_);
                }
                });
                 */
            }
            void regSignal(signalNotify &&notify){
                notifys_.push_back(notify);
            }
        private:
            int signal_;
            std::vector<signalNotify> notifys_;
        };
        //全局的usr1信号
        extern signalQueue<> usr1Signals;
        //全局的usr2信号
        extern signalQueue<SIGUSR2> usr2Signals;
    }
}

#endif //XBOARD2_SIGNAL_QUEUE_H
