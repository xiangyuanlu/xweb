#pragma once

#ifdef GRPC
#include <vector>
#include <string>
#include "handy/net.h"
#include "handy/threads.h"
#include <thread>
#include <mutex>
#include <grpcpp/grpcpp.h>
#include "valuePublisher.grpc.pb.h"
#include "valuePublisher.pb.h"
#include <memory>
#include "option.h"
#include <unordered_map>
#include "ipush.h"
using namespace std;
namespace xbrother{
    namespace pub{
        class grpcPush : public ipush{
        public:
            bool push(const boradInfo &info,const spotInfo &spots);
            void init(const baseOption *op);
            ~grpcPush(){
                pool_->exit();
                pool_->join();
                delete pool_;
            }
        private:
            class client{
            public:
                client(shared_ptr<grpc::Channel> channel) : stub_(valuePublisher::PublishData::NewStub(channel)) {}
                void push(const valuePublisher::DeviceData &data);
            private:
                std::unique_ptr<valuePublisher::PublishData::Stub> stub_;
            };
            shared_ptr<client> getClient();
            std::vector<shared_ptr<client>> clients_;
            handy::ThreadPool *pool_;
            baseOption option_;
        };
    }
}
#endif
