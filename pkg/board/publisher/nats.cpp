#ifdef NATS

#include "nats.h"
#include "common/log.h"
#include <exception>
#include <algorithm>
#include <exception>
#include <chrono>
#include <thread>
#include "encode_board_info.h"

//using namespace NATS;
using namespace std;

namespace xbrother {
    namespace pub {
        void msleep(int ms) {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }
        //push data from xboard to datalist
        bool nats::push(const boradInfo &info, const spotInfo &spots) {
            if ((natsConnection_Status(conn_) == NATS_CONN_STATUS_CONNECTED) || natsConnection_IsDraining(conn_)) {
                Infof("%s data(%s) arrive.", __FUNCTION__, info->GetResource().c_str());
                string data;
                bool res = encodeBoradInfo::encodeAMQP(info, spots, 1, data); //数据推送格式未变更，继续采用amqp推送时的方法进行编码
                if (!res) {
                    Errorf("data encode error, abort");
                    return false;
                }

                lock_guard <recursive_mutex> lock(lock_);
                m_dataList.push_back(data);
                return true;
            } else {
                Errorf("nats push fail: not connect %s", option_->url.c_str());
            }
            return false;
        }

        void nats::init(const baseOption *op) {
            try {
                option_ = (natsOption *) op;
                Infof("%s init nats(%s)", __FUNCTION__, option_->url.c_str());
                initNats();
            } catch (std::exception &e) {
                Errorf("init nats fail message:%s", e.what());
            }
        }

        bool nats::conn() {
            Infof("nats conn start %s", option_->url.c_str());

            natsOptions    *opts = nullptr;
            natsStatus     s     = NATS_OK;

            s = natsOptions_Create(&opts);
            if (s == NATS_OK) {
                Infof("%s nats create options OK", __FUNCTION__);
                s == natsOptions_SetPingInterval(opts, 20000);                              //设置心跳间隔为2s
            } else {
                Errorf("%s nats create options FAIL",__FUNCTION__);
                return false;
            }
            if (s == NATS_OK) {
                Infof("%s nats set ping interval OK", __FUNCTION__);
                s == natsOptions_SetMaxPingsOut(opts, 5);                                   //设置心跳失败重试次数为5次
            } else {
                Errorf("%s nats set ping interval FAIL",__FUNCTION__);
                return false;
            }
            if (s == NATS_OK) {
                Infof("%s nats set max ping out OK", __FUNCTION__);
                s == natsOptions_SetMaxReconnect(opts, -1);                                 //设置重连次数为无限次
            } else {
                Errorf("%s nats set max ping out FAIL",__FUNCTION__);
                return false;
            }
            if (s == NATS_OK) {
                Infof("%s nats set max reconnect OK", __FUNCTION__);
                s == natsOptions_SetRetryOnFailedConnect(opts, true, nullptr, nullptr);     //设置初始连接失败后依旧继续尝试连接
            } else {
                Errorf("%s nats set max reconnect FAIL",__FUNCTION__);
                return false;
            }
            if (s == NATS_OK) {
                Infof("%s nats SetRetryOnFailedConnect OK", __FUNCTION__);
                s == natsOptions_SetURL(opts, option_->url.c_str());                        //设置server URL
            } else {
                Errorf("%s nats SetRetryOnFailedConnect FAIL",__FUNCTION__);
                return false;
            }
            if (s == NATS_OK) {
                Infof("%s nats SetURL OK", __FUNCTION__);
                s == natsConnection_Connect(&conn_, opts);                                  //建立连接
            } else {
                Errorf("%s nats SetURL FAIL",__FUNCTION__);
                return false;
            }
            if (s == NATS_OK) {
                Infof("%s nats Connect OK", __FUNCTION__);
                return true;
            } else {
                Errorf("%s nats Connect FAIL",__FUNCTION__);
                return false;
            }
        }

        void nats::disconnect() {
            Errorf("disconnect start");
            lock_guard<mutex> lock(mutex_);
            natsConnection_Destroy(conn_);

            nats_Close();
            Errorf("disconnect end");
        }

        void nats::initNats() {
            Infof("initNats begin");
            m_Run = true;

            if (!conn()) {
                Errorf("%s nats connect FAIL!", __FUNCTION__);
                return;
            }
            //数据推送线程
            auto process = [&] () {
                while (m_Run) {
                    while (m_dataList.size() > 0) {
                        processData();
                    }
                    msleep(100);
                }
            };
            std::thread thp(process);
            thp.detach();
        }

        void nats::processData() {
            if (!((natsConnection_Status(conn_) == NATS_CONN_STATUS_CONNECTED) || natsConnection_IsDraining(conn_))) {
                if (m_dataList.size() > 100) {
                    Errorf("nats not connect, data list > 100, clear it");
                    m_dataList.clear();
                }
                return;
            }
            string data = "";
            {
                lock_guard<recursive_mutex> lock(lock_);
                data = m_dataList.front();
                m_dataList.pop_front();
            }
            try {
                lock_guard<mutex> lock(mutex_);
		        int dataLen = data.size();
                natsConnection_Publish(conn_, option_->subject.c_str(), data.c_str(), dataLen);
                Infof("address: %s", option_->url.c_str());
            } catch (exception &e) {
                m_dataList.clear();
            }
        }
        nats::~nats() {
            m_Run = false;
            disconnect();
        }
    } // namespace pub
} // namespace xboard
#endif
