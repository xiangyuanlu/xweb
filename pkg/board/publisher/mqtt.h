#pragma once
#ifdef MQTT
#include <vector>
#include <thread>
#include <atomic>
#include "handy/threads.h"
#include <mutex>
#include "handy/net.h"
#include "paho.mqtt/src/MQTTClient.h"
#include <functional>
#include <memory>
#include "ipush.h"

using namespace std;
namespace xbrother {
    namespace pub {
        class mqtt : public ipush {
        public:
            bool push(const boradInfo &info, const spotInfo &sport);

            void init(const baseOption *op);

            ~mqtt();

        private:
            class client {
            public:
                client(mqttOption *option);

                ~client();

                bool push(const string &data);

                bool connection();

                void setOk() { sucess_ = true; }

                bool isOk() { return sucess_; }

                static string getClientID();

            private:
                mqttOption *option_;
                MQTTClient client_;
                string clientid_;
                bool sucess_;
            };

            shared_ptr<client> getClient();

            void clearClient(shared_ptr<client> cli);

            handy::ThreadPool *pool_;
            std::vector<shared_ptr<client>> clients_;
            std::mutex lock_;
            mqttOption *option_;

            friend class client;
        };
    } // namespace pub
} // namespace xboard
#endif
