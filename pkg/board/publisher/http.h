#ifndef XBOARD_HTTP_H
#define XBOARD_HTTP_H
#ifdef HTTP
#include <vector>
#include <string>
#include "lib/http_client/http_poco_client.h"
#include "handy/threads.h"
#include "option.h"
#include <unordered_map>
#include "ipush.h"
using namespace std;
namespace xbrother{
    namespace pub{
        class httpPush : public ipush{
        public:
            bool push(const boradInfo &info,const spotInfo &spots);
            void init(const baseOption *op);
            ~httpPush(){
                pool_->exit();
                pool_->join();
                delete pool_;
            }
        private:
            //TODO生产配一个线程，不会有http_client不同布的问题
            class client{
            public:
                client(string host, unsigned short port,string route):route_(route) {
                    httpClient_ = shared_ptr<xbrother::http_poco_client>(new xbrother::http_poco_client(host,port,10));
                }
                void push(const string &body);
            private:
                shared_ptr<xbrother::http_poco_client> httpClient_;
                string route_;
            };
            shared_ptr<client> getClient();
            std::vector<shared_ptr<client>> clients_;
            handy::ThreadPool *pool_;
            baseOption option_;
        };
    }
}
#endif //XBOARD_HTTP_H
#endif //XBOARD_HTTP_H
