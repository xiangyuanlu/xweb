#include "node_actions.h"

#include <vector>

#include "common/log.h"
#include "lib/types/error_code.h"
#include "lib/util/x_split.h"

#include "check_func.h"

namespace xbrother {
    namespace action {
        SendAction::SendAction() {

        }

        int SendAction::Do(Node &node) {
            int res = 0;
            res = node.Pack();
            if (res != SUCCESS_X)
                return res;
            std::vector<unsigned char> buf;
            node.GetPackValue(buf);
            if (buf.empty())
                return ACTION_PACK_EMPTY;
            if (transfer_ == nullptr) {
                return TRANSFER_CONNECT_ERROR;
            }
            transfer_->Flush();
            res = transfer_->Send((char *) buf.data(), buf.size());
            if (res != buf.size())
                return TRANSFER_SEND_ERROR;
            return SUCCESS_X;
        }

        const shared_ptr<transfer::ITransfer> &SendAction::getTransfer() const {
            return transfer_;
        }

        void SendAction::setTransfer(const shared_ptr<transfer::ITransfer> &transfer) {
            transfer_ = transfer;
        }

        RecvAction::RecvAction() {

        }

        int RecvAction::Do(Node &node) {
            int res = 0;
            int recv_len = 0;
            if (node.getExpLen() == 0) {
                Warnf("RecvAction: except length is zero");
                return ACTION_NODE_EMPTY;
            }
            if (transfer_ == nullptr) {
                return TRANSFER_CONNECT_ERROR;
            }
            std::vector<unsigned char> buf;
            node.ClearPackValue();
            while (true) {
                recv_len = node.getExpLen() - node.getValue()->len();
                if (recv_len <= 0) {
                    Errorf("RecvAction: expect length(%d) unequal recv length(%d)", node.getExpLen(), node.getValue()->len());
                    return ACTION_RECV_LEN_ERROR;
                }
                buf.resize(recv_len);
                res = transfer_->Recv((char *) &buf[0], buf.size());
                if (res <= 0) {
                    if (node.getValue()->empty()) {
                        return TRANSFER_RECV_TIMEOUT;
                    }
                    return TRANSFER_RECV_ERROR;
                }
                buf.resize(res);
                node.AddPackValue(buf);

                res = node.Unpack();
                if (res != ACTION_RECV_LEN_LESS)
                    return res;
            }
        }

        const shared_ptr<transfer::ITransfer> &RecvAction::getTransfer() const {
            return transfer_;
        }

        void RecvAction::setTransfer(const shared_ptr<transfer::ITransfer> &transfer) {
            transfer_ = transfer;
        }

        SendExAction::SendExAction() :
                flush_flag_(true),
                escape_flag_(false),
                escape_start_(0),
                escape_end_(0),
                escape_character_(0x00) {

        }

        bool SendExAction::init(const std::vector<string> &params) {
            unordered_map<string, string> kv;
            for (auto &i : params) {
                unordered_map<string, string> buf;
                xbrother::util::SplitStringToMap(i, ';', '=', buf);
                kv.insert(buf.begin(), buf.end());
            }
            if (kv.find("escape_character") != kv.end() && kv["escape_character"].size() > 1) {
                escape_character_ = static_cast<unsigned char>(TwoHexCharToChar(kv["escape_character"][0], kv["escape_character"][1]));
            }
            if (kv.find("transmitted") != kv.end() && !kv["transmitted"].empty()) {
                unordered_map<string, string> tmp;
                xbrother::util::SplitStringToMap(kv["transmitted"], ',', '>', tmp);
                unsigned char t_k, t_v;
                for (auto &item : tmp) {
                    if (item.first.size() < 2 || item.second.size() < 2) {
                        continue;
                    }
                    if (item.first.find('-') != string::npos && item.second.find('-') != string::npos) {
                        std::vector<unsigned char> f_list, s_list;
                        if (!make_array(item.first, true, f_list) || f_list.empty()) {
                            continue;
                        }
                        if (!make_array(item.second, true, s_list) || s_list.size() != f_list.size()) {
                            continue;
                        }
                        for (int i = 0; i < f_list.size(); i++) {
                            transmitted_byte_[f_list[i]] = s_list[i];
                        }
                    } else {
                        t_k = static_cast<unsigned char>(TwoHexCharToChar(item.first[0], item.first[1]));
                        t_v = static_cast<unsigned char>(TwoHexCharToChar(item.second[0], item.second[1]));
                        transmitted_byte_[t_k] = t_v;
                    }
                }
                escape_flag_ = !transmitted_byte_.empty();
            }
            if (kv.find("flush") != kv.end()) {
                flush_flag_ = kv["flush"] != "false";
            }
            if (kv.find("escape_start") != kv.end()) {
                escape_start_ = atoi(kv["escape_start"].c_str());
                if (escape_start_ < 0) {
                    escape_start_ = 0;
                }
            }
            if (kv.find("escape_end") != kv.end()) {
                escape_end_ = atoi(kv["escape_end"].c_str());
            }

            return true;
        }

        int SendExAction::Do(Node &node) {
            int res = 0;
            res = node.Pack();
            if (res != SUCCESS_X)
                return res;
            std::vector<unsigned char> buf;
            node.GetPackValue(buf);
            if (buf.empty())
                return ACTION_PACK_EMPTY;
            if (transfer_ == nullptr) {
                return TRANSFER_CONNECT_ERROR;
            }
            if (flush_flag_) {
                transfer_->Flush();
            }
            if (escape_flag_) {
                process_escape(buf);
            }
            res = transfer_->Send((char *) buf.data(), buf.size());
            if (res != buf.size())
                return TRANSFER_SEND_ERROR;
            return SUCCESS_X;
        }

        void SendExAction::process_escape(std::vector<unsigned char> &buf) {
            int end_pos = escape_end_;
            if (escape_start_ >= buf.size() || escape_start_ < 0) {
                return;
            }
            if (end_pos <= 0) {
                end_pos += buf.size() - 1;
            }
            if (end_pos >= buf.size() || end_pos < escape_start_) {
                return;
            }
            //TODO 需优化
            std::vector<int> escape_index;
            for (int i = escape_start_; i <= end_pos; i++) {
                if (transmitted_byte_.find(buf[i]) != transmitted_byte_.end()) {
                    escape_index.push_back(i);
                }
            }
            if (escape_index.empty()) {
                return;
            }
            int last_index = 0;
            std::vector<unsigned char> tmp;
            tmp.reserve(buf.size() + escape_index.size());
            for (auto index : escape_index) {
                if (last_index != index) {
                    tmp.insert(tmp.end(), buf.begin() + last_index, buf.begin() + index);
                }
                tmp.push_back(escape_character_);
                tmp.push_back(transmitted_byte_[buf[index]]);
                last_index = index + 1;
            }
            if (last_index < buf.size()) {
                tmp.insert(tmp.end(), buf.begin() + last_index, buf.end());
            }
            buf.swap(tmp);
        }

        const shared_ptr<transfer::ITransfer> &SendExAction::getTransfer() const {
            return transfer_;
        }

        void SendExAction::setTransfer(const shared_ptr<transfer::ITransfer> &transfer) {
            transfer_ = transfer;
        }

        RecvExAction::RecvExAction() :
                escape_flag_(false),
                escape_start_(0),
                escape_end_(0),
                escape_character_(0x00) {
        }

        bool RecvExAction::init(const std::vector<string> &params) {
            unordered_map<string, string> kv;
            for (auto &i : params) {
                unordered_map<string, string> buf;
                xbrother::util::SplitStringToMap(i, ';', '=', buf);
                kv.insert(buf.begin(), buf.end());
            }
            if (kv.find("escape_character") != kv.end() && kv["escape_character"].size() > 1) {
                escape_character_ = static_cast<unsigned char>(TwoHexCharToChar(kv["escape_character"][0], kv["escape_character"][1]));
            }
            if (kv.find("transmitted") != kv.end() && !kv["transmitted"].empty()) {
                unordered_map<string, string> tmp;
                xbrother::util::SplitStringToMap(kv["transmitted"], ',', '>', tmp);
                unsigned char t_k, t_v;
                for (auto &item : tmp) {
                    if (item.first.size() < 2 || item.second.size() < 2) {
                        continue;
                    }
                    if (item.first.find('-') != string::npos && item.second.find('-') != string::npos) {
                        std::vector<unsigned char> f_list, s_list;
                        if (!make_array(item.first, true, f_list) || f_list.empty()) {
                            continue;
                        }
                        if (!make_array(item.second, true, s_list) || s_list.size() != f_list.size()) {
                            continue;
                        }
                        for (int i = 0; i < f_list.size(); i++) {
                            transmitted_byte_[f_list[i]] = s_list[i];
                        }
                    } else {
                        t_k = static_cast<unsigned char>(TwoHexCharToChar(item.first[0], item.first[1]));
                        t_v = static_cast<unsigned char>(TwoHexCharToChar(item.second[0], item.second[1]));
                        transmitted_byte_[t_k] = t_v;
                    }
                }
                escape_flag_ = !transmitted_byte_.empty();
            }
            if (kv.find("escape_start") != kv.end()) {
                escape_start_ = atoi(kv["escape_start"].c_str());
            }
            if (kv.find("escape_end") != kv.end()) {
                escape_end_ = atoi(kv["escape_end"].c_str());
            }

            return true;
        }

        int RecvExAction::Do(Node &node) {
            int res = 0;
            int recv_len = 0;
            if (node.getExpLen() == 0) {
                Warnf("RecvAction: except length is zero");
                return ACTION_NODE_EMPTY;
            }
            if (transfer_ == nullptr) {
                return TRANSFER_CONNECT_ERROR;
            }
            std::vector<unsigned char> buf;
            int total_count = 0;
            bool last_is_escape = false;
            node.ClearPackValue();
            while (true) {
                recv_len = node.getExpLen() - node.getValue()->len();
                if (recv_len <= 0) {
                    Errorf("RecvAction: expect length(%d) unequal recv length(%d)", node.getExpLen(), node.getValue()->len());
                    return ACTION_RECV_LEN_ERROR;
                }
                if (escape_flag_) {
                    int rem_count = recv_len;
                    unsigned char s_b = 0x00;
                    buf.clear();
                    buf.reserve(recv_len);
                    while (rem_count > 0) {
                        res = transfer_->Recv((char *) &s_b, 1);
                        if (res <= 0) {
                            if (rem_count == recv_len) {
                                if (node.getValue()->empty()) {
                                    return TRANSFER_RECV_TIMEOUT;
                                }
                                return TRANSFER_RECV_ERROR;
                            }
                            break;
                        }
                        --rem_count;
                        if (total_count++ < escape_start_) {
                            buf.push_back(s_b);
                            continue;
                        }
                        if (s_b == escape_character_) {
                            if (last_is_escape) {
                                buf.push_back(escape_character_);
                            } else {
                                ++rem_count;
                            }
                            last_is_escape = true;
                        } else if (last_is_escape) {
                            if (transmitted_byte_.find(s_b) != transmitted_byte_.end()) {
                                buf.push_back(transmitted_byte_[s_b]);
                            } else {
                                buf.push_back(escape_character_);
                                buf.push_back(s_b);
                                --rem_count;
                            }
                            last_is_escape = false;
                        } else {
                            buf.push_back(s_b);
                        }
                    }
                    res = buf.size();
                } else {
                    buf.resize(recv_len);
                    res = transfer_->Recv((char *) &buf[0], buf.size());
                    if (res <= 0) {
                        if (node.getValue()->empty()) {
                            return TRANSFER_RECV_TIMEOUT;
                        }
                        return TRANSFER_RECV_ERROR;
                    }
                }

                buf.resize(res);
                node.AddPackValue(buf);

                res = node.Unpack();
                if (res != ACTION_RECV_LEN_LESS)
                    return res;
            }
        }

        const shared_ptr<transfer::ITransfer> &RecvExAction::getTransfer() const {
            return transfer_;
        }

        void RecvExAction::setTransfer(const shared_ptr<transfer::ITransfer> &transfer) {
            transfer_ = transfer;
        }
    } // namespace action
} // namespace xbrother