#include "common/log.h"
#ifdef MQTT
#include "mqtt.h"
#endif
#ifdef GRPC
#include "grpc.h"
#endif
#include "gtest/gtest.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <string>
#include <glog/logging.h>
#include "push_helper.h"
#ifdef HTTP
#include "http.h"
#endif
#include "valuePublisher.pb.h"
#include <sstream>
using namespace xbrother::pub;
using namespace handy;
using namespace std;
using namespace xbrother::publisher;
class infoContext:public IBoardInfo{
public:
    std::string GetResource() const{
        return "testshegnlans";
    }
    std::uint8_t GetStatus() const{
        return 1;
    }
    std::int64_t GetTimestamp() const{
        return 1;
    }
};

class spotContext:public ISpotInfo{
public:
    std::string GetResource(){
        return "test1111";
    }
    std::string GetValue(){
        return "test" ;
    }
    int GetID(){
        return 0;
    }
    uint8_t GetStatus(){
        return  1;
    }
    float GetQuality(){
        return 1;
    }
    int64_t GetTimestamp(){
        return 1;
    }
    std::string GetName(){
        return "bbb";
    }
};

/*
TEST(pub,httpPushSerTest){
    boradInfo info(new infoContext());
    spotInfo sps;
    sps.push_back(shared_ptr<ISpotInfo>(new spotContext()));
    DeviceData req;
    req.set_resourceid(info->GetResource());
    req.set_timestamp(info->GetTimestamp());
    req.set_status(info->GetStatus());
    req.set_realvalue(std::to_string(info->GetStatus()));
    for(auto &s :sps){
        auto sp = req.add_spots();
        sp->set_resourceid(s->GetResource());
        sp->set_timestamp(s->GetTimestamp());
        sp->set_status(s->GetStatus());
        sp->set_realvalue(s->GetValue());
        sp->set_quality(s->GetQuality());
    }
    stringstream message;
    req.SerializeToOstream(&message);
    DeviceData req1;
    req1.ParseFromIstream(&message);
    std::cout<<"req1:"<<req1.resourceid()<<std::endl;
}
 */

#ifdef HTTP
TEST(pub,httpPushlistTest){
    baseOption option;
    option.url= "http://127.0.0.1:8000/bizmod.UpSide/PushValue";
    option.conn_num =1;
    option.thread_num=1;
    httpPush http;
    http.init(&option);
    boradInfo in(new infoContext());
    spotInfo sps;
    sps.push_back(shared_ptr<ISpotInfo>(new spotContext()));
        http.push(in,sps);
        std::cout<<"#######################"<<std::endl;
        //this_thread::sleep_for(std::chrono::seconds(1));
}
#endif
/*
TEST(pub,grpcPushlistTest){
    baseOption option;
    option.url= "127.0.0.1:50051";
    option.conn_num =3;
    option.thread_num=3;
    grpcPush rpc;
    rpc.init(&option);
    boradInfo in(new infoContext());
    spotInfo sps;
    sps.push_back(shared_ptr<ISpotInfo>(new spotContext()));
    while(true){
        rpc.push(in,sps);
        this_thread::sleep_for(std::chrono::seconds(5));
    }
}

TEST(pub,pushHelperTest){
    pubConfig conf;
    conf["url"] = "mqtt://192.168.4.114:1883";
    conf["topicname"]="test";
    pushHelper::getPushlish().initInstance(conf);
    boradInfo in(new infoContext());
    spotInfo sps;
    sps.push_back(shared_ptr<ISpotInfo>(new spotContext()));
    while(true){
        pushHelper::getPushlish().publisher(in,sps);
        this_thread::sleep_for(std::chrono::seconds(5));
    }
}

TEST(pub,mqttPushlistTest){
    mqttOption option;
    option.url ="tcp://192.168.4.114:1883";
    option.conn_num =2;
    option.topicName = "test";
    mqtt mt;

    boradInfo in(new infoContext());
    spotInfo sps;
    sps.push_back(shared_ptr<ISpotInfo>(new spotContext()));

    mt.init(&option);
    while (true){
        mt.push(in,sps);
        this_thread::sleep_for(std::chrono::seconds(5));
    }
}


TEST(pub,amqpPushlistTest){
    amqpOption option; //={.url="tcp://192.168.4.114:1883"};
    option.url = "amqp://guest:guest@localhost/";
    option.exchangeName="test";
    option.exchType = AMQP::fanout;
    option.routeKey="testkey";
    option.conn_num =2;
    amqp qm;

    boradInfo in(new infoContext());
    spotInfo sps;
    sps.push_back(shared_ptr<ISpotInfo>(new spotContext()));
    qm.init(&option);
    while (true){
        qm.push(in,sps);
        this_thread::sleep_for(std::chrono::seconds(5));
    }
}
 */

int main(int argc, char **argv){
    google::InitGoogleLogging(argv[0]);
    ::testing::InitGoogleTest(&argc,argv);
    xbrother::log::getLog().installLog();
    return RUN_ALL_TESTS();
}
