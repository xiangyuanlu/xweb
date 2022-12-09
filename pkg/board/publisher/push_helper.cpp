#include "push_helper.h"
#include "common/log.h"
#include <exception>
#include <typeinfo>

#include "callback_push.h"

#ifdef MQTT
#include "mqtt.h"
#endif
#ifdef GRPC
#include "grpc.h"
#endif
#ifdef AMQPS
#include "amqp.h"
#endif
#ifdef HTTP
#include "http.h"
#endif
#ifdef SHM
#include "shm.h"
#endif
#ifdef NATS
#include "nats.h"
#endif

using namespace std;
using namespace xbrother;
namespace xbrother {
    namespace pub {

        bool pushHelper::publish(const xbrother::pub::boradInfo &info, const xbrother::pub::spotInfo &spots) {
            if (cb_ != nullptr) {
                cb_->PublishData(info, spots);
            }
            if (instance_ == nullptr) {
                return false;
            }
#ifdef SHM
            shared_ptr<pub::boardMsg> bMsg = make_shared<pub::boardMsg>();
            if(bMsg){
                bMsg->timestamp     = info->GetTimestamp();
                bMsg->resource_id   = info->GetResource();
                bMsg->status        = info->GetStatus();

                for (const auto &s :spots) {
                    shared_ptr<pub::spotMsg> sMsg = make_shared<pub::spotMsg>();
                    if(sMsg){
                        sMsg->timestamp		= s->GetTimestamp();
                        sMsg->resource_id	= s->GetResource();
                        sMsg->status        = s->GetStatus();
                        sMsg->value    		= s->GetValue();
                        bMsg->spot_msg.push_back(sMsg);
                    }
                }
                unique_lock<mutex> lock(push_lock_);
                msgPublish.push_back(bMsg);
            }
            return true;
#else
            return instance_->push(info, spots);
#endif
        }

        bool pushHelper::startPush() {
            std::thread tm(&pushHelper::pushMsg, this);
            push_thread_.swap(tm);
            return true;
        }

        void pushHelper::pushMsg() {
            while(true){
            {
                vector<shared_ptr<pub::boardMsg>> vec;
                {
                    unique_lock<mutex> lock(push_lock_);
                    msgPublish.swap(vec);
                }
                if(vec.size()==0){
                        std::this_thread::sleep_for(std::chrono::milliseconds(100));
                        continue;
                }
                for(auto && a:vec){
                    if(a){
                     instance_->pushMsg(a);
                    }
                }
            }
            }
        }

        bool pushHelper::publisher(const xbrother::pub::boradInfo &info, const xbrother::pub::spotInfo &spots) {
            if (cb_ != nullptr) {
                cb_->PublishData(info, spots);
            }
            if (instance_ == nullptr) {
                return false;
            }
            return instance_->push(info, spots);
        }

        void pushHelper::initInstance(const pubConfig &conf) {
            baseOption *option = parseConfig(conf);
            if (option != nullptr) {
                printConfig();
                if (type_ == "mqtt") {
#ifdef MQTT
                    instance_ = new mqtt();
                    instance_->init(option);
                    Debugf("push helper create mqtt instance");
#endif
                } else if (type_ == "amqp") {
#ifdef AMQPS
                    cout<<"type_:"<<type_<<endl;
                    instance_ = new amqp();
                    instance_->init(option);
                    Debugf("push helper create amqp instance");
#endif
                } else if (type_ == "grpc") {
#ifdef GRPC
                    instance_ = new grpcPush();
                    instance_->init(option);
                    Debugf("push helper create grpc push instance");
#endif
                } else if (type_ == "http") {
#ifdef HTTP
                    instance_ = new httpPush();
                    instance_->init(option);
                    Debugf("push helper create http push instance");
#endif
                }
#ifdef SHM
                else if(type_=="shm"){
                    instance_ = new shm();
                    instance_->init(option);
                    Debugf("push helper create shm push instance");
                    startPush();
                }
#endif
                else if (type_ == "nats") {
#ifdef NATS
                    instance_ = new nats();
                    instance_->init(option);
                    Errorf("%s push helper creat nats push instance", __FUNCTION__);
#endif
                }
            }
        }

        void pushHelper::printConfig() {
            Debugf("###############push config##############");
            Debugf("type:%s", type_.c_str());
            Debugf("baseOption->url:%s", option_->url.c_str());
            Debugf("baseOption->thread_num:%d", option_->thread_num);
            Debugf("baseOption->conn_num:%d", option_->conn_num);
            if (type_ == "mqtt") {
#ifdef MQTT
                Debugf("baseOption->keepalive:%d",((mqttOption*)option_)->keepAliveInterval);
                Debugf("baseOption->usename:%s",((mqttOption*)option_)->username.c_str());
                Debugf("baseOption->password:%s",((mqttOption*)option_)->password.c_str());
                Debugf("baseOption->conntimeout:%d",((mqttOption*)option_)->connectTimeout);
                Debugf("baseOption->topicname:%s",((mqttOption*)option_)->topicName.c_str());
                Debugf("baseOption->Qos:%d",((mqttOption*)option_)->Qos);
#endif
            } else if (type_ == "amqp") {
#ifdef AMQPS
                Debugf("baseOption->exchangename:%s",((amqpOption*)option_)->exchangeName.c_str()) ;
                Debugf("baseOption->exchangetype:%d",((amqpOption*)option_)->exchType) ;
                if(((amqpOption*)option_)->enablePubAck){
                    Debugf("baseOption->ack:true") ;
                }else{
                    Debugf("baseOption->ack:false") ;
                }
                Debugf("baseOption->conntimeout:%d",((amqpOption*)option_)->connTimeout) ;
                Debugf("baseOption->routekey:%s",((amqpOption*)option_)->routeKey.c_str()) ;
#endif
            }
        }

#ifdef AMQPS
        void pushHelper::parseAmqp(const pubConfig &conf,amqpOption *option) {
            if(conf.find("exchangename")!= conf.end()){
                option->exchangeName = conf.at("exchangename");
            }
            //解析exchtype
            if(conf.find("exchtype")!= conf.end()){
                auto type = conf.at("exchtype");
                if(type=="fanout"){
                    option->exchType = AMQP::fanout;
                }else if(type=="direct"){
                    option->exchType = AMQP::direct;
                }else if(type=="topic"){
                    option->exchType= AMQP::topic;
                }else if(type=="headers"){
                    option->exchType = AMQP::headers;
                }else if(type == "consistent_hash"){
                    option->exchType = AMQP::consistent_hash;
                }
            }
            //解析ack
            if(conf.find("ack")!=conf.end()){
                auto ack = conf.at("ack");
                if(ack=="true"){
                    option->enablePubAck = true;
                }else{
                    option->enablePubAck=false;
                }
            }
            if(conf.find("conntimeout")!=conf.end()){
                option->connTimeout = stoi(conf.at("conntimeout"));
            }
            if(conf.find("routekey")!=conf.end()){
                option->routeKey = conf.at("routekey");
            }
            option->v3 = true;
            if(conf.find("v3")!=conf.end()){
                if (stoi(conf.at("v3")) != 1 ) {
                  option->v3 = false;
                }
            }
        }
#endif

#ifdef MQTT
        void pushHelper::parseMqtt(const pubConfig &conf,mqttOption *option) {
            if(conf.find("keepalive") != conf.end()){
                option->keepAliveInterval = stoi(conf.at("keepalive"));
            }
            if(conf.find("username")!=conf.end()){
                option->username = conf.at("username");
            }
            if(conf.find("password")!=conf.end()){
                option->password = conf.at("password");
            }
            if(conf.find("conntimeout")!= conf.end()){
                option->connectTimeout = stoi(conf.at("conntimeout"));
            }
            if(conf.find("topicname")!= conf.end()){
                option->topicName = conf.at("topicname");
            }
            if(conf.find("qos") != conf.end()){
                option->Qos = stoi(conf.at("qos"));
            }
        }

#endif

#ifdef NATS
        void pushHelper::parseNats(const pubConfig &conf, natsOption *option) {
            if(conf.find("subject") != conf.end()) {
                option->subject = conf.at("subject");
            }
        }
#endif

        void pushHelper::parseBase(const pubConfig &conf, baseOption *option) {
            if (conf.find("threadnum") != conf.end()) {
                option->thread_num = stoi(conf.at("threadnum"));
            }
            if (conf.find("connnum") != conf.end()) {
                option->conn_num = stoi(conf.at("connnum"));
            }
            if (conf.find("tasknum") != conf.end()) {
                option->task_mum = stoi(conf.at("tasknum"));
            }
            if (conf.find("url") != conf.end()) {
                option->url = conf.at("url");
            }
        }

        baseOption *pushHelper::parseConfig(const pubConfig &conf) {
            if (conf.find("url") == conf.end()) {
                Errorf("push  helper parse url is not exist");
                return nullptr;
            }
            try {
                string url = conf.at("url");
                static baseOption *base;
                //是amqp推送
                if (url.find("amqp") != string::npos) {
#ifdef AMQPS
                    amqpOption *option = new amqpOption();
                    parseBase(conf,option);
                    if (option->url.size() <= 7) { //  amqp://
                        Errorf("amqp url is error:%s", option->url.c_str());
                        exit(0);
                    }
                    parseAmqp(conf,option);
                    base = option;
                    type_ = "amqp";
#endif
                }
                if (url.find("http") != string::npos) {
#ifdef HTTP
                    base = new baseOption();
                    parseBase(conf,base);
                    type_ = "http";
#endif
                }
                if (url.find("grpc") != string::npos) {
#ifdef GRPC
                    base = new baseOption();
                    parseBase(conf,base);
                    base->url = base->url.substr(base->url.find("/")+2);
                    type_ = "grpc";
#endif
                }
                if (url.find("mqtt") != string::npos) {
#ifdef MQTT
                    mqttOption *option = new mqttOption();
                    parseBase(conf,option);
                    parseMqtt(conf,option);
                    base = option;
                    string URL = base->url.substr(base->url.find("/")+2);
                    base->url="tcp://"+URL;
                    type_ = "mqtt";
#endif
                }
#ifdef SHM
                if(url.find("shm") != string::npos){
                    base = new baseOption();
                    parseBase(conf,base);
                    string URL = base->url.substr(base->url.find("/")+2);
                    base->url="shm://"+URL;
                    type_ = "shm";
                }
#endif

#ifdef NATS
                if(url.find("nats") != string::npos){
                    natsOption *option = new natsOption();
                    parseBase(conf, option);
                    parseNats(conf, option);
                    base = option;
                    type_ = "nats";
                }
#endif
                option_ = base;
                return base;
            } catch (exception &e) {
                Errorf("parse Config fail message:%s", e.what());
                return nullptr;
            }
        }

        void pushHelper::initCallbackIns(const pubConfig &conf, void *handler) {
            option_ = nullptr;
            instance_ = new CallbackPush(handler);
        }
    }
}
