#ifndef XBROTHER_DEBUG_BOARD_LOGGER_H
#define XBROTHER_DEBUG_BOARD_LOGGER_H

#include "lib/types/command_logger.h"

using namespace std;

namespace xbrother {
    namespace equipment {
//页面调试日志记录，非线程安全
        class DebugBoardLogger : public ICommandLogger {
        public:
            DebugBoardLogger();

            ~DebugBoardLogger() override;

            void log(const shared_ptr<CommandLogInfo> &info) override;

            void log(const shared_ptr<CommandLogInfo> &info, const std::vector<shared_ptr<xbrother::publisher::ISpotInfo>> &spots) override;

            void GetLogInfo(std::vector<shared_ptr<CommandLogInfo>> &logs) override;

        private:
            std::vector<shared_ptr<CommandLogInfo>> command_logs_;
        };
    } // namespace equipment
} // namespace xbrother

#endif //XBROTHER_DEBUG_BOARD_LOGGER_H
