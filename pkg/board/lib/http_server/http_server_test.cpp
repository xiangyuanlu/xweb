#include "gtest/gtest.h"
#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <chrono>
#include <sstream>
#include <glog/logging.h>
#include <chrono>
#include <thread>
#include "common/log.h"
#include "publisher/valuePublisher.pb.h"
#include "http_server_handy.h"
using namespace xbrother;
using namespace std;
using namespace std::placeholders;
using namespace handy;

class testClass{
public:
    void Say(const HttpConnPtr &conn){
        auto req = conn.getRequest();
        std::cout<<req.body<<std::endl;
        /*
        conn.getResponse().body=Slice("hello worldsssss");
        conn.sendResponse();
         */
    }
};

TEST(httpServer,httpHandyServerStartTest){

     httpHandyServer ser("0.0.0.0",8000);
     ser.addRoute("/bizmod.UpSide/PushValue","GET",[](const HttpConnPtr& conn ){
         std::cout<<conn.getRequest().body<<std::endl;
         conn.getResponse().body=Slice("hello world1111111111111111");
         //this_thread::sleep_for(chrono::seconds(10));
         conn.sendResponse();
     });
     /*
     testClass te;
     ser.addRoute("/bizmod.UpSide/PushValue","POST",std::bind(&testClass::Say,&te,_1));
      */
     ser.start();
}

/*
TEST(httpServer,httpServerStartTest){
    route::regHttpHandler("/hello",std::move(std::bind(&funcHandler,_1,_2)));
    httpServer server("0.0.0.0",8000);
    server.start();
    while(true){
       this_thread::sleep_for(chrono::seconds(10));
    }
}
 */

int main(int argc, char **argv){
    google::InitGoogleLogging(argv[0]);
    ::testing::InitGoogleTest(&argc,argv);
    xbrother::log::getLog().installLog();
    return  RUN_ALL_TESTS();
}
