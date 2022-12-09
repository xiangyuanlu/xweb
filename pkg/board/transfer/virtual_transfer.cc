#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include "transfer/macro.h"
#include "transfer/virtual_transfer.h"
#include <iostream>

#include <random>
#include <vector>

#include "common/log.h"
#include "actions/check_func.h"

#include "utils.h"

using std::default_random_engine;
using namespace xbrother;
using namespace xbrother::action;

BEGIN_TRANSFER_NAMESPACE
VirtualTransfer::VirtualTransfer() {
}

VirtualTransfer::~VirtualTransfer() {
}

int VirtualTransfer::Connect() {
    return 0;
}

bool VirtualTransfer::IsConnected() {
    return true;
}

int VirtualTransfer::ConnectNonb() {
    return 0;
}

int VirtualTransfer::SetSockOptions() {
    return 0;
}

int VirtualTransfer::Close() {
    return 0;
}


bool VirtualTransfer::isConnectd() {
    return true;
}


int VirtualTransfer::Send(const char *buf, size_t len) {
    // transferred 已发送的数据
    last_addr_ = buf[0];
    last_cmd_ = buf[1];
    base_addr_ = (uint16_t(buf[2]) << 8) | uint16_t(buf[3]);
    count = (uint16_t(buf[4]) << 8) | uint16_t(buf[5]);
    return len;
}

int VirtualTransfer::Flush() {
    return 0;
}

int VirtualTransfer::Recv(char *buf, size_t len) {
    buf[0] = last_addr_;
    buf[1] = last_cmd_;
    switch (last_cmd_) {
        case 0x01:
            break;
        case 0x02:
            break;
        case 0x03:
            buf[2] = char(2 * count);
            for (int i = 0; i < count; i++) {
                uint16_t x = uint16_t(rand());
                buf[2 * i + 3] = char((x >> 8) & 0xff);
                buf[2 * i + 4] = char(x & 0xff);
            }
            break;
        case 0x04:
            buf[2] = char(2 * count);
            for (int i = 0; i < count; i++) {
                uint16_t x = uint16_t(rand());
                buf[2 * i + 3] = char((x >> 8) & 0xff);
                buf[2 * i + 4] = char(x & 0xff);
            }
            break;
        default:
            break;
    }
    // 生成校验
    std::vector<unsigned char> ck;
    ck.push_back('\0');
    ck.push_back('\0');
    int dLen = int(3 + 2 * count);
    //GetCRC((unsigned char*)(buf), dLen, "B", ck);
    GetCRC((unsigned char *) (buf), dLen, "L", ck);
    for (auto b: ck) {
        buf[dLen] = char(b);
        dLen++;
    }
    return dLen;
}

int VirtualTransfer::HandleReady(int fd, int timeout, int read_ready, int write_ready, int exception_ready) {
    return 0;
}

int VirtualTransfer::HandleReadReady(int fd, int timeout) {
    return HandleReady(fd, timeout, 1, 0, 0);
}

int VirtualTransfer::HandleWriteReady(int fd, int timeout) {
    return HandleReady(fd, timeout, 0, 1, 0);
}

void VirtualTransfer::Destroy() {
}

void VirtualTransfer::Reset(const string &param) {
}

END_TRANSFER_NAMESPACE
