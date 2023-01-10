#pragma once
#include <string>
#include <vector>
#include <chrono>

#ifdef AMQPS
#include "AMQP-CPP/amqpcpp.h"
#endif
using namespace std;
namespace xbrother {
    namespace pub {

//文件存储的配置
        struct store {
            //启动存储
            bool enableStore;
            string dirPath;
            //刷新到磁盘的记录条数
            int syncSize;
            //刷新到磁盘的间隔时间单位为秒
            std::chrono::seconds syncSec;
        };

        struct baseOption {
            int thread_num = 1; //线程数
            //rabbmit = amqp://localhost:99/
            //grpc = grpc://localhost:900
            //mqtt = mqtt://localhost:9000
            //http= http://localhost:9000
            string url; //连接地址
            int task_mum = 0;//任务个数据默认值为0表示不设限制
            int conn_num = 1; //连接个数
        };

//bitmqq 的配置
#ifdef AMQPS
        struct amqpOption : public baseOption,public store
        {
            //交换机名
            string exchangeName = "xborad_push";
            //交换机类别
           // fanout,
            //direct,
            //topic,
            //headers,
            //consistent_hash
            AMQP::ExchangeType exchType = AMQP::fanout;
            //是不是开启传送ack
            bool enablePubAck = false;
            //mq和mqtt中具体的联接就会同时生成多个channel
            int connTimeout = 20;
            //路由key
            string routeKey = "xborad_push_key";
            bool v3;
        };
#endif

#ifdef MQTT
        struct mqttOption : public baseOption,public store
        {
            int keepAliveInterval =20;
            string username = "";
            string password = "";
            int connectTimeout =30;
            string topicName = "xborad_push_mqtt";
            //消息级别,默认值为0
            int Qos =0;
        };
#endif

#ifdef NATS
        struct natsOption : public baseOption, public store
        {
            string subject = "";
        };
#endif
    } // namespace pub
} // namespace xboard
