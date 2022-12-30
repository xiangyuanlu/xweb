#ifdef AMQPS

#include "amqp.h"
#include "common/log.h"
#include <exception>
#include <algorithm>
#include <exception>
#include <chrono>
#include <thread>
#include "encode_board_info.h"

using namespace AMQP;
using namespace std;

namespace xbrother {
    namespace pub {
        void msleep(int ms) {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }
        void XLibUvHandler::onError(AMQP::TcpConnection *connection, const char *message) {
            Infof("onError");
             if (m_context == NULL) {
                return;
            }
            amqp* context = (amqp*)m_context;
            if (context->conn_ == connection) {
                 context->connOk_ = false;
                 context->m_iHeartBeatFailCount = 0;
                 Errorf("amqp client onError");
            } else {
                Errorf("amqp onError exception context->conn_ != connection");
            }
        }

        void XLibUvHandler::onConnected(AMQP::TcpConnection *connection) {
            Infof("onConnected");
            if (m_context == NULL) {
                Errorf("amqp onConnected fail context null");
                return;
            }
            amqp* context = (amqp*)m_context;
            if (context->conn_ == connection) {
                 context->connOk_ = true;
                 context->m_iHeartBeatFailCount = 0;
                 Infof("amqp client onReadyClient true");
            }
        }

        void XLibUvHandler::onClosed(AMQP::TcpConnection *connection) {
            amqp* context = (amqp*)m_context;
            if (context->conn_ == connection) {
                Errorf("amqp onClosed");
                context->m_iHeartBeatFailCount = 0;
            }
        }

        void XLibUvHandler::onLost(AMQP::TcpConnection *connection) {
            amqp* context = (amqp*)m_context;
            if (context->conn_ == connection) {
                Errorf("amqp onLost");
                context->m_iHeartBeatFailCount = 0;
                context->connOk_ = false;
            }
        }

        void XLibUvHandler::onDetached(AMQP::TcpConnection *connection) {
            amqp* context = (amqp*)m_context;
            if (context->conn_ == connection) {
                Errorf("amqp onDetached");
                context->m_iHeartBeatFailCount = 0;
                context->connOk_ = false;
            }
        }

        void XLibUvHandler::onHeartbeat(AMQP::TcpConnection *connection) {
            amqp* context = (amqp*)m_context;
            if (context->conn_ == connection) {
                context->m_iHeartBeatFailCount = 0;
            }
        }

        short unsigned int XLibUvHandler::onNegotiate(AMQP::TcpConnection *connection, short unsigned int interval) {
            Errorf("amqp onNegotiate %d", interval);
            amqp* context = (amqp*)m_context;
            if (context->conn_ == connection) {
                context->m_iHeartBeatInterval = interval;
            }
            return 30;
        }
        //-------------------------------------------------------------

        //TODO并发写
        //TODO业务数据监控
        bool amqp::push(const boradInfo &info, const spotInfo &spots) {
            if (connOk_) {
                string data;
                bool res = encodeBoradInfo::encodeAMQP(info, spots, option_->v3, data);
                if (!res) {
                    Errorf("amqp encode error, not push");
                    return false;
                }

                lock_guard <recursive_mutex> lock(lock_);
                m_dataList.push_back(data);
                return true;
            } else {
                //Errorf("amqp push fail: not connect %s", option_->url.c_str());
            }
            return false;
        }

        void amqp::init(const baseOption *op) {
            try {
                option_ = (amqpOption *) op;
                auto num = option_->thread_num;
                option_->thread_num = num <= 0 ? 1 : num;
                initAmqp();
            } catch (std::exception &e) {
                Errorf("init amqp fail message:%s", e.what());
            }
        }

        bool amqp::conn() {
            Infof("amqp conn start %s", option_->url.c_str());
            m_iHeartBeatFailCount = 0;
            m_iHeartBeatInterval = 30;//30s
            loop_ = uv_default_loop();// access to the event loop
            tcpHander_ = new XLibUvHandler(this, loop_);// handler for libev
            auto url = option_->url;
            conn_ = new TcpConnection(tcpHander_, AMQP::Address(url.c_str()));
            channel_ = new TcpChannel(conn_);
            // run the loop
            Infof("amqp conn end");
            uv_run(loop_, UV_RUN_DEFAULT);
            return true;
        }

        void amqp::disconnect() {
            Errorf("disconnect start");
            lock_guard<mutex> lock(mutex_);
            if (channel_) {
                delete channel_; channel_ = nullptr;
            }
            if (conn_) {
                delete conn_; conn_ = nullptr;
            }
            if (loop_) {
                uv_stop(loop_);
                uv_loop_close(loop_);
            }
            if (tcpHander_) {
                delete tcpHander_; tcpHander_ = NULL;
            }
            Errorf("disconnect end");
        }

        void amqp::initAmqp() {
            Infof("initAmqp begin");
            m_Run = true;
            auto reConnect = [&] () {
                bool isOnce = true;
                while (m_Run) {
                    if (isOnce) {
                        isOnce = false;
                    } else {
                        msleep(20000);
                    }

                    //先删后重加
                    if (!connOk_) {
                        disconnect();
                        msleep(5000);
                        auto connTh = [&] () {
                            if (m_Run) {
                                conn();
                            }
                        };
                        std::thread connThread(connTh);
                        connThread.detach();
                    }
                }
            };
            std::thread th(reConnect);
            th.detach();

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

            auto heartBeatProcess = [&] () {
                while (1) {
                    if (!connOk_) {
                        Errorf("ampq not connect, not heart beat");
                        msleep(5000);
                        continue;
                    }
                    if (++m_iHeartBeatFailCount >= 3) {
                        Errorf("heart beat expire 3, exit");
                        msleep(2000);
                        exit(0);
                    }
                    {
                        lock_guard<mutex> lock(mutex_);
                        if (conn_ != nullptr && !conn_->heartbeat()) {
                            Errorf("amqp heart beat fail");
                        } else {
                            Infof("amqp heart beat ok");
                        }
                    }
                    msleep(m_iHeartBeatInterval * 1000);
                }
            };
            std::thread heartBeatThread(heartBeatProcess);
            heartBeatThread.detach();
        }

        void amqp::processData() {
            if (!connOk_) {
                if (m_dataList.size() > 100) {
                    Errorf("amqp not connect, data list > 100, clear it");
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
                if (channel_ != nullptr) {
                    channel_->publish(option_->exchangeName, option_->routeKey, data.c_str(), data.size());
                }
                Infof("address: %s", option_->url.c_str());
            } catch (exception &e) {
                m_dataList.clear();
                connOk_ = false; //set to reconnect
            }
        }
        amqp::~amqp() {
            m_Run = false;
            disconnect();
        }
    } // namespace pub
} // namespace xboard
#endif
