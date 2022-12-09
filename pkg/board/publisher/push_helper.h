#pragma once

#include <string>
#include "option.h"
#include "handy/net.h"
#include <unordered_map>
#include "ipush.h"
#include <mutex>
#include <thread>

using namespace std;
namespace xbrother {
    namespace pub {
        typedef std::unordered_map<string, string> pubConfig;
        class pushHelper {
        public:
            static pushHelper &getPushlish() {
                static pushHelper pub;
                return pub;
            }

            //在main方法中初使化全局的推送实例
            void initInstance(const pubConfig &conf);

            void initCallbackIns(const pubConfig &conf, void *handler);

            void setCallBack(const shared_ptr<xbrother::publisher::IPublisher> &cb) { cb_ = cb; };

            bool publisher(const boradInfo &info, const spotInfo &spots);

            bool publish(const boradInfo &info, const spotInfo &spots);
            bool startPush();
            void pushMsg();

            ~pushHelper() {
                if (instance_) {
                    delete instance_;
                    instance_ = nullptr;
                }
                if (option_) {
                    delete option_;
                    option_ = nullptr;
                }
            }

        private:
            baseOption *parseConfig(const pubConfig &conf);

            void printConfig();

#ifdef AMQPS
            void parseAmqp(const pubConfig &conf,amqpOption *option);
#endif
#ifdef MQTT
            void parseMqtt(const pubConfig &conf,mqttOption *option);
#endif
#ifdef NATS
	    void parseNats(const pubConfig &conf, natsOption *option);
#endif

            void parseBase(const pubConfig &conf, baseOption *option);

            ipush *instance_;
            shared_ptr<xbrother::publisher::IPublisher> cb_;
            string type_;
            baseOption *option_;

            vector<shared_ptr<boardMsg>> msgPublish;
            mutex push_lock_;
            std::thread push_thread_;
        };

    } // namespace pub
} // namespace xboar