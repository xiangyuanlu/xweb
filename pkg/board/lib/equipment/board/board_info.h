#ifndef XBROTHER_BOARD_INFO_H
#define XBROTHER_BOARD_INFO_H

#include <string>
#include <vector>
#include <list>
#include <memory>
#include <mutex>
#include <time.h>

#include "lib/types/spot.h"
#include "lib/types/publisher.h"
#include "lib/drivers/binary/protocol.h"

#include "spot_info.h"
#include "command_info.h"
#include "debug_board_logger.h"
#include "packet_capture_logger.h"

using namespace std;
namespace xbrother {
    namespace equipment {
//设备中断策略类型
//IRTCommandError: 连续通信异常次数
//IRTCommandFailed: 连续不回包次数
//IRTSpotError: 连续通信异常测点占比,
        enum InterruptRule : unsigned char {
            IRTCommandError = 1, IRTCommandFailed, IRTSpotError
        };

        struct BoardInfo {
            bool is_collect;
            XbrotherStatus status;
            InterruptRule rule;
            unsigned char rule_param;
            int current_failed_count;
            int collect_limit;
            int retry_times;//从点表获取，目前暂时没有该字段
            int64_t timestamp;
            string resource_id;
            string name;
            string private_info;

            BoardInfo() :
                    status(XbrotherStatus::StopCollect),
                    rule(IRTCommandError),
                    rule_param(5),
                    current_failed_count(0),
                    timestamp(std::time(nullptr)),
                    is_collect(false),
                    collect_limit(1000),
                    retry_times(1) {

            }
        };

        class Board : public xbrother::publisher::IBoardInfo {
        public:
            Board() = delete;

            Board(mutex *lock);

            ~Board();

            const shared_ptr<BoardInfo> &getInfo() const;

            shared_ptr<xbrother::binary_driver::Protocol> getProtocol() const;

            const list<shared_ptr<CommandInfo>> &getReadCommands() const;

            void setProtocol(const std::shared_ptr<xbrother::binary_driver::Protocol> &protocol);

            void SetInterruptRule(const string &param);

            void AddReadSpot(const shared_ptr<Spot> &spot);

            void AddWriteSpot(const shared_ptr<Spot> &spot);

            int GetReadCommandSize();

            void SetReadCommand(const vector<shared_ptr<CommandInfo>> &commands);

            void AddReadCommand(const shared_ptr<CommandInfo> &command);

            void AddWriteCommand(const shared_ptr<CommandInfo> &command);

            shared_ptr<CommandInfo> GetWriteCommand(const string &spot_id);

            void ResetSpotSize(int read_count, int write_count);

            void BindConverter();

            bool IsCollect();

            void Collect();

            void DebugCollect();

            bool IsDebug();

            void ChangeCollectStatus(bool is_collect);

            void SetCollectLimit(int limit);

            bool NeedLog();

            void LogCommand(const shared_ptr<CommandLogInfo> &info);

            void LogCommand(const shared_ptr<CommandLogInfo> &info, const std::vector<shared_ptr<xbrother::publisher::ISpotInfo>> &spots);

            int Control(const string &resourceID, const string &value);

            int Debug(const string &debug_id, std::vector<shared_ptr<CommandLogInfo>> &logs);

            int Test(list<shared_ptr<BoardTestResult>> &res);

            void GetReadSpots(list<shared_ptr<xbrother::publisher::ISpotInfo>> &spots);

            void GetWriteSpots(list<shared_ptr<xbrother::publisher::ISpotInfo>> &spots);

            int PacketCapture(const string &params, string &res);

            int SetDebug(const string &params);

            string GetResource() const override;

            uint8_t GetStatus() const override;

            int64_t GetTimestamp() const override;

            shared_ptr<Spot> GetReadSpot(const string &resource_id);

            void SetAutoPublish(bool status) {//true: publish, false: not publish
                can_publish_ = status;
            }

            void PublishAllReadspots();

            void PublishReadspots(list<shared_ptr<xbrother::publisher::ISpotInfo>> &spots);

            int64_t GetCollectStartTime();//提供采集起始时间，供驱动控制采集状态

            bool IsDebugLoggerNull();

        public:
            void destroyLogger();

        private:
            bool push_stop_collect_;
            unsigned char debug_count_;
            int stop_collect_push_count_;
            int64_t collect_count_;
            int64_t debug_timestamp_;
            int64_t start_collect_timestamp_;
            PacketCaptureLogger *packet_capture_;
            mutex *lock_;
            mutex debug_lock_;
            shared_ptr<ICommandLogger> debug_logger_;
            shared_ptr<BoardInfo> info_;
            list<shared_ptr<Spot>> read_spots_;
            list<shared_ptr<Spot>> write_spots_;
            shared_ptr<xbrother::binary_driver::Protocol> protocol_;
            list<shared_ptr<CommandInfo>> read_commands_;
            list<shared_ptr<CommandInfo>> write_commands_;
            unordered_map<int, bool> debug_command_;
            int temp_collect_limit;//资产条特有
            bool can_publish_;
        };
    } //namespace equipment
} // namespace xbrother
#endif //XBROTHER_BOARD_INFO_H
