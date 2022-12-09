#include "packet_capture_logger.h"
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include "common/log.h"
#include "lib/types/error_code.h"
#include "lib/util/x_split.h"

namespace xbrother {
    namespace equipment {
        PacketCaptureLogger::PacketCaptureLogger() :
                port_(0),
                duration_(0),
                udp_socket_fd_(-1),
                start_timestamp_(0),
                fileSize_(0),
                file_fd_(-1),
                status_(0),
                send_error_count_(1) {

        }

        void PacketCaptureLogger::log(const shared_ptr<CommandLogInfo> &info) {
            if (fileSize_ == 0) {
                send(info);
            } else {
                writeFile(info);
            }
        }

        void PacketCaptureLogger::log(const shared_ptr<CommandLogInfo> &info, const std::vector<shared_ptr<xbrother::publisher::ISpotInfo>> &spots) {
            if (fileSize_ == 0) {
                send(info);
            } else {
                writeFile(info);
            }
        }

        void PacketCaptureLogger::GetLogInfo(std::vector<shared_ptr<CommandLogInfo>> &logs) {
        }

        int PacketCaptureLogger::SetParams(const string params) {
            std::lock_guard<mutex> lock(lock_);
            //清理
            clear();

            //解析参数
            unordered_map<string, string> kv;
            xbrother::util::SplitStringToMap(params, ';', '=', kv);
            if (kv.find("ip") == kv.end() || kv.find("port") == kv.end() || kv.find("duration") == kv.end()) {
                if (kv.find("file_size") == kv.end() || kv.find("file_path") == kv.end()) {
                    return UNKNOW_ERROR;
                }
                fileSize_ = atoi(kv["file_size"].c_str());
                string path = kv["file_path"];
                //ke write to file
                if (kv.find("status") != kv.end() && kv["status"] == "1") {
                    status_ = 1;
                    //check and open file
                    if (file_fd_ == -1) {
                        if (access(path.c_str(), F_OK) == 0) {
                            remove(path.c_str());
                        }

                        int flags = O_LARGEFILE | O_NOATIME | O_RDWR | O_CREAT | O_APPEND;
                        mode_t modes = S_IRUSR | S_IWUSR;

                        file_fd_ = open(path.c_str(), flags, modes);
                        if (file_fd_ < 0)
                        {
                            clear();
                            Errorf("packet capture open file failed. path:%s", path.c_str());
                            return UNKNOW_ERROR;
                        }
                        std::vector<string> cmd_list;
                        xbrother::util::SplitString(kv["commands"], ',', false, cmd_list);
                        for (auto &item:cmd_list) {
                            command_list_[atoi(item.c_str())] = true;
                        }
                    }
                } else {
                    status_ = status_==1 ? 2 : 0;
                }
                return SUCCESS_X;
            } else {//auc02 send to udp
                status_ = 0;
                address_ = kv["ip"];
                port_ = atoi(kv["port"].c_str());
                duration_ = atoi(kv["duration"].c_str()) * 3600;

                std::vector<string> cmd_list;
                xbrother::util::SplitString(kv["commands"], ',', false, cmd_list);
                for (auto &item:cmd_list) {
                    command_list_[atoi(item.c_str())] = true;
                }

                if (kv.find("status") != kv.end() && kv["status"] == "1") {
                    start_timestamp_ = time(nullptr);
                }

                //创建udp
                udp_socket_fd_ = socket(AF_INET, SOCK_DGRAM, 0);
                if (udp_socket_fd_ == -1) {
                    return UNKNOW_ERROR;
                }

                server_addr_.sin_family = AF_INET;
                server_addr_.sin_addr.s_addr = inet_addr(address_.c_str());
                server_addr_.sin_port = htons(port_);

                return SUCCESS_X;
            }
        }

        void PacketCaptureLogger::GetParams(string &res) {
            if (fileSize_ == 0) {
                res += "ip=";
                res += address_ + ";port=" + to_string(port_) + ";duration=" + to_string(duration_ / 3600) + ";status=";
                res += is_valid() ? "1" : "0";
                res += ";commands=";
            } else {
                res += "file_size=" + to_string(fileSize_) + ";status=" + to_string(status_) + ";commands=";
            }

            bool flag = false;
            for (auto &item : command_list_) {
                if (flag) {
                    res += ',';
                } else {
                    flag = true;
                }
                res += to_string(item.first);
            }
        }

        PacketCaptureLogger::~PacketCaptureLogger() {
            clear();
        }

        void PacketCaptureLogger::clear() {
            if (udp_socket_fd_ != -1) {
                close(udp_socket_fd_);
                udp_socket_fd_ = -1;
            }
            start_timestamp_ = 0;
            duration_ = 0;

            fileSize_ = 0;
            if (file_fd_ >= 0) {
                close(file_fd_);
                file_fd_ = -1;
            }
        }

        void PacketCaptureLogger::send(const shared_ptr<CommandLogInfo> &info) {
            std::lock_guard<mutex> lock(lock_);
            if (udp_socket_fd_ == -1 || (time(nullptr) - start_timestamp_) > duration_) {
                return;
            }
            if (command_list_.find(info->command_id) == command_list_.end()) {
                return;
            }
            if (send_error_count_ % 20 == 0) {
                Errorf("packet capture send failed(ip:%s, port:%d", address_.c_str(), port_);
            }
            socklen_t socklen = sizeof(server_addr_);

            string str = "command id: " + to_string(info->command_id);
            if (sendto(udp_socket_fd_, str.c_str(), str.length(), 0, (struct sockaddr *) &server_addr_, socklen) == -1) {
                ++send_error_count_;
                return;
            }
            for (auto &item : info->content) {
                if (sendto(udp_socket_fd_, item.c_str(), item.length(), 0, (struct sockaddr *) &server_addr_, socklen) == -1) {
                    send_error_count_++;
                    return;
                }
            }

            if (info->error_code != SUCCESS_X) {
                str = "error code: " + to_string(info->error_code);
                sendto(udp_socket_fd_, str.c_str(), str.length(), 0, (struct sockaddr *) &server_addr_, socklen);
            }
            send_error_count_ = 1;
        }

        void PacketCaptureLogger::writeFile(const shared_ptr<CommandLogInfo> &info) {
            std::lock_guard<mutex> lock(lock_);
            if (file_fd_ == -1) {
                return;
            }

            if (command_list_.find(info->command_id) == command_list_.end()) {
                return;
            }
            string str = "command id: " + to_string(info->command_id) + "\n";

            for (auto &item : info->content) {
                str += item + "\n";
            }

            if (info->error_code != SUCCESS_X) {
                str += "error code: " + to_string(info->error_code);
            }
            write(file_fd_, str.c_str(), str.size());

            struct stat statbuf;
            if (fstat(file_fd_, &statbuf) >= 0 && (statbuf.st_size/(1024*1024) >= fileSize_)) {
                close(file_fd_);
                file_fd_ = -1;
                status_ = 2;
            }
        }

        bool PacketCaptureLogger::is_valid() {
            std::lock_guard<mutex> lock(lock_);
            if (fileSize_ == 0) {
                return (udp_socket_fd_ != -1 && (time(nullptr) - start_timestamp_) <= duration_);
            }
            return true;
        }
    } // namespace equipment
} // namespace xbrother