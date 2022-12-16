#include "debug_board_logger.h"

namespace xbrother {
    namespace equipment {
        DebugBoardLogger::DebugBoardLogger() {
        }

        DebugBoardLogger::~DebugBoardLogger() {
        }

        void DebugBoardLogger::log(const shared_ptr<CommandLogInfo> &info) {
            command_logs_.push_back(info);
        }

        void DebugBoardLogger::log(const shared_ptr<CommandLogInfo> &info, const std::vector<shared_ptr<xbrother::publisher::ISpotInfo>> &spots) {
            for (auto &spot : spots) {
                auto new_info = make_shared<SpotLogInfo>();
                new_info->spot = spot;
                new_info->value = spot->GetValue();
                info->spots.push_back(new_info);
            }
            command_logs_.push_back(info);
        }

        void DebugBoardLogger::GetLogInfo(std::vector<shared_ptr<CommandLogInfo>> &logs) {
            logs.swap(command_logs_);
        }
    } // namespace equipment
} // namespace xbrother