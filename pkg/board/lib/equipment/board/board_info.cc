#include "board_info.h"

#include <thread>
#include <list>
#include <time.h>
#include <unordered_map>
#include <iostream>

#include "common/log.h"
#include "lib/types/error_code.h"
#include "publisher/push_helper.h"
#include "lib/util/x_split.h"

#include "debug_board_logger.h"
using namespace std;
namespace xbrother {
    namespace equipment {
        Board::Board(mutex *lock) :
                info_(make_shared<BoardInfo>()),
                collect_count_(0),
                push_stop_collect_(true),
                debug_timestamp_(0),
                start_collect_timestamp_(0),
                stop_collect_push_count_(5),
                packet_capture_(nullptr),
                debug_count_(0),
                lock_(lock),
                protocol_(nullptr),
                temp_collect_limit(-1),
                can_publish_(true){
        }

        Board::~Board() {
            if (packet_capture_ != nullptr) {
                delete packet_capture_;
                packet_capture_ = nullptr;
            }
        }

        const shared_ptr<BoardInfo> &Board::getInfo() const {
            return info_;
        }

        shared_ptr<xbrother::binary_driver::Protocol> Board::getProtocol() const {
            return protocol_;
        }

        const list<shared_ptr<CommandInfo>> &Board::getReadCommands() const {
            return read_commands_;
        }

        void Board::AddReadSpot(const shared_ptr<Spot> &spot) {
            read_spots_.push_back(spot);
        }

        void Board::AddWriteSpot(const shared_ptr<Spot> &spot) {
            write_spots_.push_back(spot);
        }

        int Board::GetReadCommandSize() {
            return read_commands_.size();
        }

        void Board::SetReadCommand(const vector<shared_ptr<CommandInfo>> &commands) {
            read_commands_.clear();
            for (auto cmd : commands) {
                read_commands_.push_back(cmd);
            }
        }

        void Board::AddReadCommand(const shared_ptr<CommandInfo> &command) {
            read_commands_.push_back(command);
        }

        void Board::AddWriteCommand(const shared_ptr<CommandInfo> &command) {
            write_commands_.push_back(command);
        }

        shared_ptr<CommandInfo> Board::GetWriteCommand(const string &spot_id) {
            int command_id = -1;
            for (auto &spot:write_spots_) {
                if (spot->GetResource() == spot_id) {
                    command_id = spot->getInfo()->command_id;
                    break;
                }
            }
            if (command_id < 1) {
                return nullptr;
            }
            for (auto &cmd : write_commands_) {
                if (cmd->id == command_id) {
                    lock_guard<mutex> lock(*lock_);
                    return cmd;
                }
            }

            return nullptr;
        }

        void Board::setProtocol(const std::shared_ptr<xbrother::binary_driver::Protocol> &protocol) {
            protocol_ = protocol;
        }

        string Board::GetResource() const {
            return info_->resource_id;
        }

        uint8_t Board::GetStatus() const {
            return info_->status;
        }

        int64_t Board::GetTimestamp() const {
            return info_->timestamp;
        }

        bool Board::IsCollect() {
            return info_->is_collect;
        }

//TODO 需要优化:通信质量未实现
        void Board::Collect() {
            int64_t current_time = std::time(nullptr);
            if (debug_logger_ != nullptr) {
                destroyLogger();
            }
            if (!info_->is_collect) {
                if (push_stop_collect_) {
                    for (auto &spot : read_spots_) {
                        if (spot->getInfo() != nullptr) {
                            spot->getInfo()->status = XbrotherStatus::StopCollect;
                            spot->getInfo()->timestamp = current_time;
                        }
                    }
                    info_->status = XbrotherStatus::StopCollect;
                    info_->timestamp = current_time;
                    list<shared_ptr<xbrother::publisher::ISpotInfo>> spots(read_spots_.begin(), read_spots_.end());
                    int count = 10;
                    while (count-- > 0) {
                        if (xbrother::pub::pushHelper::getPushlish().publisher(this, spots)) {
                            Errorf("%s stop collect push done", __FUNCTION__);
                            break;
                        }
                        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                    }
                    push_stop_collect_ = false;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                start_collect_timestamp_ = 0;
                return;
            } else {
                if (start_collect_timestamp_ == 0) {
                    start_collect_timestamp_ = std::time(nullptr);
                    Errorf("%s set start_collect_timestamp %lld", info_->resource_id.c_str(), start_collect_timestamp_);
                }
            }
            collect_count_++;
            int ret = SUCCESS_X;
            //int error_cmd_count = 0;
            //int cmd_count = read_commands_.size();
            int error_max_count = info_->rule_param;
            if (info_->rule == IRTSpotError) {
                //测点数策略，将百分比转换为数量
                error_max_count = (read_spots_.size() * info_->rule_param) / 100;
                //如果不足1，设置为1
                if (error_max_count < 1) {
                    error_max_count = 1;
                }
                //测点数策略时，每轮采集重新计算
                info_->current_failed_count = 0;
            }
            Infof("%s collect start", info_->resource_id.c_str());
            if (debug_logger_ != nullptr) {
                destroyLogger();
            }
            for (auto &cmd : read_commands_) {
                //cmd_count--;
                if (!info_->is_collect) {
                    break;
                }
                if (temp_collect_limit >= 0) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(temp_collect_limit));
                } else {
                    if (info_->collect_limit > 0) {
                        std::this_thread::sleep_for(std::chrono::milliseconds(info_->collect_limit));
                    }
                }
                if (cmd->executer != nullptr) {
                    //cmd->collect_total++;
                    int limit_retry_times = info_->retry_times;
                    do {
                        limit_retry_times--;
                        {
                            lock_guard<mutex> lock(*lock_);
                            if (info_->is_collect) {
                                ret = cmd->executer->Collect(*this);
                            }
                        }
                        if (ret == SUCCESS_X) {
                            break;
                        }
                        if (limit_retry_times > 0) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(10));//sleep 10ms before next cmd exec
                        }
                    } while (limit_retry_times > 0);
                    if (ret != SUCCESS_X) {
                        //TODO 增加中断处理逻辑
                        Errorf("%s command(%d) collect failed(%d) retry times(%d) error_max_count(%d)",
                                info_->resource_id.c_str(), cmd->id, ret, info_->retry_times, error_max_count);
                        //error_cmd_count++;
                        //中断计算
                        if (info_->rule == IRTSpotError) {
                            //测点数策略时，每轮采集重新计算
                            info_->current_failed_count += cmd->spots.size();
                        } else if (info_->rule == IRTCommandFailed) {
                            if (ret == TRANSFER_RECV_TIMEOUT || ret == TRANSFER_SEND_ERROR || ret == TRANSFER_CONNECT_ERROR || TRANSFER_RECV_ERROR) {
                                //不回包
                                if (info_->status != XbrotherStatus::CommunicationError) {
                                    info_->current_failed_count++;
                                }
                            } else {
                                //有回包，但解析不正确
                                info_->current_failed_count = 0;
                                info_->status = XbrotherStatus::Normal;
                            }
                        } else if (info_->status != XbrotherStatus::CommunicationError) {
                            info_->current_failed_count++;
                        }
                        //更新状态
                        if (info_->current_failed_count >= error_max_count) {
                            //设备状态从正常变化到通信错误时，更新所有测点的状态为通信错误，并更新为最新的时间戳，并将最新的内容发布一次
                            if (info_->status == XbrotherStatus::Normal) {
                                Errorf("retry expire %d ", info_->current_failed_count);
                                info_->timestamp = std::time(nullptr);
                                info_->status = XbrotherStatus::CommunicationError;
                                for (auto &c : read_commands_) {
                                    for (auto &spot : c->spots) {
                                        spot->getInfo()->timestamp = info_->timestamp;
                                        spot->getInfo()->status = XbrotherStatus::CommunicationError;
                                    }
                                    list<shared_ptr<xbrother::publisher::ISpotInfo>> spots(c->spots.begin(), c->spots.end());
                                    xbrother::pub::pushHelper::getPushlish().publisher(this, spots);
                                }
                                return;
                            }
                            info_->status = XbrotherStatus::CommunicationError;
                            info_->current_failed_count = 0;
                        }

                        for (auto &spot : cmd->spots) {
                            if (spot->getInfo() == nullptr) {
                                continue;
                            }
                            spot->getInfo()->status = XbrotherStatus::CommunicationError;
                            //异常状态，不更新时间。
                        }
                    } else {
                        //cmd->collect_success++;
                        if (info_->rule == IRTSpotError) {
                            //测点数策略，可能存在测点处理失败情况
                            for (auto &spot:cmd->spots) {
                                if (spot->getInfo()->status == XbrotherStatus::CommunicationError) {
                                    info_->current_failed_count++;
                                } else {
                                    //遇到命令解析正确并测点正常，计数清零并恢复正常
                                    if (info_->status == XbrotherStatus::CommunicationError) {
                                        //命令成功解析即设备状态正常
                                        info_->status = XbrotherStatus::Normal;
                                        info_->current_failed_count = 0;
                                    }
                                }
                            }
                            if (info_->current_failed_count >= error_max_count) {
                                info_->status = XbrotherStatus::CommunicationError;
                                //设备中断，将该命令下的测点设置为中断
                                for (auto &spot:cmd->spots) {
                                    spot->getInfo()->status = XbrotherStatus::CommunicationError;
                                    //异常状态不更新时间
                                }
                            }
                        } else {
                            //其它策略一但命令正常，则设备状态恢复正常
                            info_->current_failed_count = 0;
                            //设备状态变更为正常
                            info_->status = XbrotherStatus::Normal;
                        }
                    }
                }
                //更新设备状态时间
                info_->timestamp = std::time(nullptr);
                if (can_publish_) {
                    list <shared_ptr<xbrother::publisher::ISpotInfo>> spots;
                    for (auto spot : cmd->spots) {
                        //开启采集后的5分钟内一定要推送，确保xdevice确定好绑定关系
                        if (spot->getInfo()->can_publish || (std::time(nullptr) - start_collect_timestamp_ <= 300)) {
                            spots.push_back(spot);
                        }
                    }
                    if (spots.size() > 0) {
                        xbrother::pub::pushHelper::getPushlish().publish(this, spots);
                    }
                }
                if (info_->status == XbrotherStatus::CommunicationError) {
                    //一但中断，结束本轮采集
                    Warnf("board %s status is 0", info_->resource_id.c_str());
                    break;
                }
            }
            Infof("%s: collect end", info_->resource_id.c_str());
        }

        void Board::PublishAllReadspots() {
            list<shared_ptr<xbrother::publisher::ISpotInfo>> spots(read_spots_.begin(), read_spots_.end());
            xbrother::pub::pushHelper::getPushlish().publisher(this, spots);
        }

        void Board::PublishReadspots(list<shared_ptr<xbrother::publisher::ISpotInfo>> &spots) {
            xbrother::pub::pushHelper::getPushlish().publisher(this, spots);
        }

        void Board::ChangeCollectStatus(bool is_collect) {
            if (info_ != nullptr) {
                lock_guard<mutex> lock(*lock_);
                info_->is_collect = is_collect;
            }
            push_stop_collect_ = !is_collect;
        }

        void Board::SetCollectLimit(int limit) {
            temp_collect_limit = limit;
        }

        void Board::BindConverter() {
            list<shared_ptr<xbrother::publisher::ISpotInfo>> read_spots(read_spots_.begin(), read_spots_.end());
            for (auto &item : read_spots_) {
                if (item->getInfo() != nullptr && item->getInfo()->converter_ != nullptr) {
                    item->getInfo()->converter_->bindParamValue(read_spots);
                }
            }

            std::vector<shared_ptr<xbrother::publisher::ISpotInfo>> write_spots(write_spots_.begin(), write_spots_.end());
            for (auto &item : write_spots_) {
                if (item->getInfo() != nullptr && item->getInfo()->converter_ != nullptr) {
                    item->getInfo()->converter_->bindParamValue(read_spots);
                }
            }
        }

        int Board::Control(const string &resourceID, const string &value) {
            int command_id = -1;
            for (auto &spot : write_spots_) {
                if (spot->GetResource() == resourceID) {
                    command_id = spot->getInfo()->command_id;
                    break;
                }
            }
            if (command_id < 1) {
                return AGENT_CONTROL_ERROR;
            }
            if (info_->status == XbrotherStatus::CommunicationError || info_->status == XbrotherStatus::StopCollect) {
                return AGENT_CONTROL_ERROR;
            }
            for (auto &cmd : write_commands_) {
                if (cmd->id == command_id) {
                    lock_guard<mutex> lock(*lock_);
                    if (cmd->executer == nullptr)
                        return AGENT_CONTROL_ERROR ;
                    auto rc= cmd->executer->Control(*this, value);
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
                    return rc;
                }
            }
            return AGENT_CONTROL_ERROR;
        }

        shared_ptr<Spot> Board::GetReadSpot(const string &resource_id) {
            for (auto spot : read_spots_) {
                if (spot->getInfo()->resource_id == resource_id) {
                    return spot;
                }
            }
            Errorf("%s cannot find spot:%s", info_->resource_id.c_str(), resource_id.c_str());
            return nullptr;
        }

        void Board::GetReadSpots(list<shared_ptr<xbrother::publisher::ISpotInfo>> &spots) {
            spots.insert(spots.end(), read_spots_.begin(), read_spots_.end());
        }

        void Board::GetWriteSpots(list<shared_ptr<xbrother::publisher::ISpotInfo>> &spots) {
            if (write_spots_.empty()) {
                return;
            }
            spots.insert(spots.end(), write_spots_.begin(), write_spots_.end());
        }

        bool Board::NeedLog() {
            return (debug_logger_ != nullptr || packet_capture_ != nullptr);
        }

        void Board::LogCommand(const shared_ptr<CommandLogInfo> &info) {
            lock_guard<mutex> lock(debug_lock_);
            if (debug_logger_ != nullptr) {
                debug_logger_->log(info);
            }
            if (packet_capture_ != nullptr) {
                packet_capture_->log(info);
                if (!packet_capture_->is_valid()) {
                    delete packet_capture_;
                    packet_capture_ = nullptr;
                }
            }
        }

        void Board::LogCommand(const shared_ptr<CommandLogInfo> &info, const std::vector<shared_ptr<xbrother::publisher::ISpotInfo>> &spots) {
            lock_guard<mutex> lock(debug_lock_);
            if (debug_logger_ != nullptr) {
                debug_logger_->log(info, spots);
            }
            if (packet_capture_ != nullptr) {
                packet_capture_->log(info, spots);
                if (!packet_capture_->is_valid()) {
                    delete packet_capture_;
                    packet_capture_ = nullptr;
                }
            }
        }

        int Board::Debug(const string &debug_id, std::vector<shared_ptr<CommandLogInfo>> &logs) {
            debug_timestamp_ = std::time(0);
            lock_guard<mutex> lock(debug_lock_);
            if (debug_logger_ == nullptr) {
                debug_logger_ = make_shared<DebugBoardLogger>();
            }
            debug_logger_->GetLogInfo(logs);
            return 0;
        }

        void Board::destroyLogger() {
            if (abs(std::time(nullptr) - debug_timestamp_) <= 15) {
                return;
            }
            lock_guard<mutex> lock(debug_lock_);
            if (debug_logger_ == nullptr) {
                return;
            }
            debug_logger_ = nullptr;
        }

        int Board::Test(list<shared_ptr<BoardTestResult>> &res) {
            int ret = SUCCESS_X;
            for (auto &cmd : read_commands_) {
                if (cmd->executer != nullptr) {
                    {
                        lock_guard<mutex> lock(*lock_);
                        ret = cmd->executer->Collect(*this);
                    }
                    auto new_res = make_shared<BoardTestResult>();
                    new_res->id = cmd->id;
                    new_res->error_code = ret;
                    res.push_back(new_res);
                    return SUCCESS_X;
                }
            }
        }

        void Board::ResetSpotSize(int read_count, int write_count) {
            if (read_count > 0) {
                //read_spots_.reserve(read_count);
            }
            if (write_count > 0) {
                //write_spots_.reserve(write_count);
            }
        }

        void Board::SetInterruptRule(const string &param) {
            unordered_map<string, string> rule_info;
            xbrother::util::SplitStringToMap(param, ';', '=', rule_info);
            int rule_type;
            int count;
            if (rule_info.find("status_rule") == rule_info.end() || rule_info.find("param") == rule_info.end()) {
                Errorf("%s InterruptRule empty", info_->resource_id.c_str());
                return;
            }
            rule_type = atoi(rule_info["status_rule"].c_str());
            count = atoi(rule_info["param"].c_str());
            switch (rule_type) {
                case 1:
                    info_->rule = IRTCommandError;
                    break;
                case 2:
                    info_->rule = IRTCommandFailed;
                    break;
                case 3:
                    info_->rule = IRTSpotError;
                    break;
                default:
                    Errorf("%s InterruptRule rule out of range(1..3)", info_->resource_id.c_str());
                    return;
            }
            info_->rule_param = count;
            Warnf("%s InterruptRule(%d, %d)", info_->resource_id.c_str(), info_->rule, info_->rule_param);
        }

        int Board::PacketCapture(const string &params, string &res) {
            lock_guard<mutex> lock(debug_lock_);
            if (!params.empty()) {
                if (packet_capture_ == nullptr) {
                    packet_capture_ = new PacketCaptureLogger();
                }
                packet_capture_->SetParams(params);
            }
            if (packet_capture_ != nullptr) {
                packet_capture_->GetParams(res);
            }
            return 0;
        }

        void Board::DebugCollect() {
            if (!info_->is_collect) {
                return;
            }
            debug_count_++;
            if (debug_logger_ != nullptr) {
                auto new_info = make_shared<CommandLogInfo>();
                new_info->command_id = -1;
                new_info->content.emplace_back(debug_count_ == 1 ? "第一轮采集" : "第二轮采集");
                debug_logger_->log(new_info);
            }
            for (auto &cmd : read_commands_) {
                if (debug_command_.find(cmd->id) == debug_command_.end()) {
                    continue;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(info_->collect_limit));
                if (cmd->executer != nullptr) {
                    lock_guard<mutex> g_lock(*lock_);
                    cmd->executer->Collect(*this);
                }
            }
            if (debug_count_ > 1) {
                info_->is_collect = false;
            }
        }

        bool Board::IsDebug() {
            if (info_->resource_id.empty()) {
                return false;
            }
            return info_->resource_id[0] == 'd';
        }

        int Board::SetDebug(const string &params) {
            std::vector<string> cmd_list;
            xbrother::util::SplitString(params, ',', false, cmd_list);
            if (cmd_list.empty()) {
                Errorf("%s cmd_list empty", __FUNCTION__);
                return PARAMS_ERROR;
            }
            lock_guard<mutex> lock(debug_lock_);
            debug_command_.clear();
            for (auto &item : cmd_list) {
                debug_command_[atoi(item.c_str())] = true;
            }
            debug_count_ = 0;
            if (debug_logger_ == nullptr) {
                debug_logger_ = make_shared<DebugBoardLogger>();
            }
            return SUCCESS_X;
        }

        int64_t Board::GetCollectStartTime() {
            return start_collect_timestamp_;
        }

        bool Board::IsDebugLoggerNull() {
            return (debug_logger_ == nullptr) ? true : false;
        }
    } //namespace equipment
} // namespace xbrother
