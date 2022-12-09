#include "http_server_handy.h"
#include "common/log.h"

using namespace std;
using  namespace handy;
using namespace xbrother;

namespace  xbrother {
    void httpHandyServer::start() noexcept {
        try{
            if(server_.bind(host_,port_)==0){
                Infof("start http server host:%s port:%d sucess",host_.c_str(),port_);
                while(true){
                    try{
                        event_.loop();
                    }catch (...){
                        Errorf("event_.loop error");
                    }
                }
            }
            Errorf("start http server host:%s port:%d fail",host_.c_str(),port_);
        }catch (...){
            Errorf("start http server host:%s port:%d unkown fail",host_.c_str(),port_);
        }
    }

    void httpHandyServer::stop() noexcept {
        event_.exit();
        Infof("##########stop http###########");
    }

    void httpHandyServer::addRoute(const std::string &url, const std::string &method, const handy::HttpCallBack &cb) {
        Debugf("add route :%s",url.c_str());
        if(method=="GET"){
           server_.onGet(url,cb);
        } else if(method=="POST"){
            server_.onPost(url,cb);
        }else if(method=="DEL"){
            server_.onDelete(url,cb);
        }else if(method=="PUT"){
            server_.onPut(url,cb);
        }
    }
}
