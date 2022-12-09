#pragma once
#ifdef AMQPS
#include "option.h"
#include <string>
#include "luv/uv.h"
#include "AMQP-CPP/amqpcpp.h"
#include "AMQP-CPP/amqpcpp/libuv.h"
#include <list>
#include <thread>
#include <atomic>
#include <mutex>
#include <memory>
#include "ipush.h"

using namespace std;
namespace xbrother {
    namespace pub {
        /**
         *  Custom handler
         */
        class XLibUvHandler : public AMQP::LibUvHandler
        {
            private:
            /**
             *  Method that is called when a connection error occurs
             *  @param  connection
             *  @param  message
             */
            virtual void onError(AMQP::TcpConnection *connection, const char *message) override;

            /**
             *  Method that is called when the TCP connection ends up in a connected state
             *  @param  connection  The TCP connection
             */
            virtual void onConnected(AMQP::TcpConnection *connection) override;

            virtual void onClosed(AMQP::TcpConnection *connection)   override;

            virtual void onLost(AMQP::TcpConnection *connection)  override;

            virtual void onDetached(AMQP::TcpConnection *connection)  override;

            virtual void onHeartbeat(AMQP::TcpConnection *connection)  override;

            virtual short unsigned int onNegotiate(AMQP::TcpConnection *connection, short unsigned int interval);

            public:
            /**
             *  Constructor
             *  @param  uv_loop
             */
            XLibUvHandler(void *context, uv_loop_t *loop) : m_context(context),AMQP::LibUvHandler(loop) {}

            /**
             *  Destructor
             */
            virtual ~XLibUvHandler() = default;

            void *m_context;
        };

        class amqp : public ipush {
        public:
            bool push(const boradInfo &info, const spotInfo &spots);

            void init(const baseOption *op);

            void processData();
            ~amqp();

        private:
            void initAmqp();
            void initEventBase();

            bool conn();
            void disconnect();

            mutex mutex_;
            amqpOption *option_;
            XLibUvHandler *tcpHander_;
            uv_loop_t* loop_;
            AMQP::TcpChannel *channel_;
            std::list<string> m_dataList;
            std::recursive_mutex lock_;
            bool m_Run;
        public:
            AMQP::TcpConnection *conn_;
            bool connOk_ = false;
            int m_iHeartBeatFailCount;
            int m_iHeartBeatInterval;
        };
    } // namespace pub

} // namespace xboard
#endif
