#ifndef XBOARD_HTTP_SERVER_HANDY_H
#define XBOARD_HTTP_SERVER_HANDY_H

#include <string>
#include "handy/http.h"
#include "handy/event_base.h"
namespace  xbrother {
    class httpHandyServer {
    public:
        ~httpHandyServer() {
            if(!event_.exited()){
                event_.exit();
            }
        }
        httpHandyServer(const std::string &host, short port):
        host_(host),
        port_(port),
        server_(&event_){
        }
        void start() noexcept ;
        void stop() noexcept ;
        void addRoute(const std::string &url, const std::string &method, const handy::HttpCallBack &cb);
    private:
        std::string host_;
        short port_;
        handy::EventBase event_;
        handy::HttpServer server_;
    };
}
#endif //XBOARD_HTTP_SERVER_HANDY_H
