#ifndef XBOARD_PACKET_CAPTURE_LOGGER_H
#define XBOARD_PACKET_CAPTURE_LOGGER_H

#include <unordered_map>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include<arpa/inet.h>
#include <time.h>
#include <mutex>

#include "lib/types/command_logger.h"

using namespace std;

namespace xbrother {
    namespace equipment {
        class PacketCaptureLogger : public ICommandLogger {
        public:
            PacketCaptureLogger();

            ~PacketCaptureLogger();

            int SetParams(const string params);

            void GetParams(string &res);

            bool is_valid();

            void log(const shared_ptr<CommandLogInfo> &info) override;

            void log(const shared_ptr<CommandLogInfo> &info, const std::vector<shared_ptr<xbrother::publisher::ISpotInfo>> &spots) override;

            void GetLogInfo(std::vector<shared_ptr<CommandLogInfo>> &logs) override;

        protected:
            void clear();

            void send(const shared_ptr<CommandLogInfo> &info);

            void writeFile(const shared_ptr<CommandLogInfo> &info);
        private:
            std::mutex lock_;

            unsigned int port_;
            unsigned int duration_;

            unsigned int fileSize_;//ke PacketCapture write to file
            int file_fd_;
            // socket文件句柄
            int udp_socket_fd_;//auc02 PacketCapture send to udp
            int send_error_count_;
            int64_t start_timestamp_;
            string address_;
            unordered_map<int, bool> command_list_;
            struct sockaddr_in server_addr_;
            int status_;

        };
    } // namespace equipment
} // namespace xbrother

#endif //XBOARD_PACKET_CAPTURE_LOGGER_H
