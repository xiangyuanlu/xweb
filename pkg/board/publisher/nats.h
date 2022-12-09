#pragma once
#ifdef NATS
#include "option.h"
#include <string>
#include "luv/uv.h"
#include "nats/src/nats.h"
#include <list>
#include <thread>
#include <atomic>
#include <mutex>
#include <memory>
#include "ipush.h"

using namespace std;
namespace xbrother {
    namespace pub {

        class nats : public ipush {
        public:
            bool push(const boradInfo &info, const spotInfo &spots);

            void init(const baseOption *op);

            void processData();
            ~nats();

        private:
            void initNats();
            void initEventBase();

            bool conn();
            void disconnect();

            mutex mutex_;
            natsOption *option_;
            std::list<string> m_dataList;
            std::recursive_mutex lock_;
            bool m_Run;
        public:
            natsConnection *conn_;
        };
    } // namespace pub

} // namespace xboard
#endif
