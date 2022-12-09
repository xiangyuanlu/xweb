#include <iostream>
#include <fstream>
#include <thread>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>

#include "common/tcp_client.h"
#include "common/shell.h"
#include "common/time.h"
#include "common/log.h"
using namespace std;

XTcpClient::XTcpClient() {
    m_fd = -1;
}

XTcpClient::~XTcpClient() {
}

int XTcpClient::Connect(const string &remote_ip, int remote_port) {
    struct sockaddr_in remote_addr;
    char buf[100];
    memset(&remote_addr, 0, sizeof(remote_addr));
    remote_addr.sin_family = AF_INET;
    remote_addr.sin_addr.s_addr = inet_addr(remote_ip.c_str());
    remote_addr.sin_port = htons(remote_port);
    if ((m_fd = socket(PF_INET, SOCK_STREAM, 0)) < 0) {
        return -1;
    }
    if (connect(m_fd, (struct sockaddr *)&remote_addr, sizeof(struct sockaddr)) < 0) {
        Errorf("connect fail m_fd=%d", m_fd);
        return -1;
    }
    return 0;
}

int XTcpClient::SendAndRecv(const string &send_content, string &recv_content) {
    if (m_fd < 0) {
        Errorf("send fail m_fd=%d", m_fd);
        return -1;
    }
    if (send(m_fd, send_content.c_str(), send_content.size(), 0) < 0) {
        Errorf("send fail m_fd=%d", m_fd);
        return false;
    }

    char buf[1000];
    int ret = recv(m_fd, buf, sizeof(buf), 0);
    if (ret > 0) {
        recv_content = buf;
    }
    return ret;
}

int XTcpClient::Send(const string &send_content) {
    if (m_fd < 0) {
        Errorf("Send fail m_fd=%d", m_fd);
        return -1;
    }
    if (send(m_fd, send_content.c_str(), send_content.size(), 0) < 0) {
        Errorf("Send fail m_fd=%d", m_fd);
        return false;
    }

    return true;
}

int XTcpClient::Recv(string &content) {
    if (m_fd > 0) {
        char buf[1000];
        int ret = recv(m_fd, buf, sizeof(buf), 0);
        if (ret > 0) {
            Errorf("recv len:%d", ret);
            content = buf;
        }
        return ret;
    }
    return -1;
}

void XTcpClient::Close() {
    if (m_fd < 0) {
        Errorf("Close fail m_fd=%d", m_fd);
        return;
    }
    close(m_fd);
}

