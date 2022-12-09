#ifdef MQTT
#include "mqtt.h"
#include <algorithm>
#include <cstdio>
#include "common/log.h"
#include "encode_board_info.h"

using namespace std;
using namespace handy;

namespace xbrother {
    namespace pub {
        bool mqtt::push(const boradInfo &info, const spotInfo &sport) {
            auto cli = getClient();
            if (cli && cli->isOk()) {
                string data = encodeBoradInfo::encodeJson(info, sport);
                if (data == "")
                    return false;
                pool_->addTask([cli, data, this] {
                    auto isSucess = cli->push(data);
                    if (!isSucess) {
                        clearClient(cli);
                    }
                });
                return true;
            }
            Debugf("######### mqtt client size is 0 ##############");
            return false;
        }

        void mqtt::init(const baseOption *option) {
            option_ = (mqttOption *) option;
            pool_ = new ThreadPool(option->thread_num);
            for (int i = 0; i < option->conn_num; i++) {
                auto cli = shared_ptr<client>(new client(option_));
                if (cli->connection()) {
                    cli->setOk();
                    clients_.push_back(cli);
                }
            }
            Infof("mqtt init connection number:%d", clients_.size());
        }

        void mqtt::clearClient(shared_ptr<client> cli) {
            lock_guard <mutex> l(lock_);
            Debugf("########################## clear client #################");
            clients_.erase(remove_if(clients_.begin(), clients_.end(), [cli](shared_ptr<client> c) {
                if (cli == c) {
                    return true;
                }
                return false;
            }), clients_.end());
        }

        shared_ptr<mqtt::client> mqtt::getClient() {
            static int curIndex = 0;
            lock_guard <mutex> lock(lock_);
            if (clients_.size() == 0) {
                auto cli = shared_ptr<client>(new client(option_));
                if (cli->connection()) {
                    cli->setOk();
                    clients_.push_back(cli);
                    return cli;
                } else {
                    return nullptr;//shared_ptr<mqtt::client>();
                }
            }
            if (clients_.size() < option_->conn_num) {
                auto cli = shared_ptr<client>(new client(option_));
                if (cli->connection()) {
                    cli->setOk();
                    clients_.push_back(cli);
                    return cli;
                }
            }
            Debugf("###########clients_ size:%d curIndex:%d", clients_.size(), curIndex);
            if (curIndex >= clients_.size()) {
                curIndex = 0;
                return clients_[curIndex];
            }
            return clients_[curIndex++];
        }

        mqtt::~mqtt() {
            pool_->exit();
            pool_->join();
            delete pool_;
        }

        mqtt::client::client(mqttOption *option) : sucess_(false), option_(option) {
            clientid_ = client::getClientID();
            MQTTClient_create(&client_, option_->url.c_str(), clientid_.c_str(), MQTTCLIENT_PERSISTENCE_NONE, nullptr);
        }

        bool mqtt::client::connection() {
            MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
            //设置mqtt连接的参数
            conn_opts.keepAliveInterval = 20;
            conn_opts.cleansession = 1;
            auto rc = MQTTClient_connect(client_, &conn_opts);
            if (rc != MQTTCLIENT_SUCCESS) {
                Errorf("create mqtt connection address:%s fail", option_->url.c_str());
                return false;
            }
            Infof("create mqtt connection address:%s", option_->url.c_str());
            return true;
        }

        bool mqtt::client::push(const string &data) {
            MQTTClient_message pubmsg = MQTTClient_message_initializer;
            pubmsg.payload = (void *) data.c_str();
            pubmsg.payloadlen = data.size();
            pubmsg.qos = option_->Qos;
            pubmsg.retained = 0;
            auto a = MQTTClient_publishMessage(client_, option_->topicName.c_str(), &pubmsg, nullptr);
            if (a != MQTTCLIENT_SUCCESS) {
                Warnf("clientid:%s publish topicNmae:%s url:%s faild", clientid_.c_str(), option_->topicName.c_str(), option_->url.c_str());
                return false;
            }
            Debugf("clientid:%s publish toppicNmae:%s datasize:%d message:%s", clientid_.c_str(), option_->topicName.c_str(), data.size(), data.data());
            return true;
        }

        string mqtt::client::getClientID() {
            static int id = 0;
            string prefixName = "xborad-client-%d";
            char name[30] = {};
            ::sprintf(name, prefixName.c_str(), id++);
            Debugf("create mqtt clientid:%s", name);
            return name;
        }

        mqtt::client::~client() {
            if (isOk()) {
                MQTTClient_disconnect(client_, 10000);
            }
            MQTTClient_destroy(&client_);
            Debugf("########### mqtt client id:%s delet #################", clientid_.c_str());
        }
    } // namespace pub
} // namespace xboard
#endif
