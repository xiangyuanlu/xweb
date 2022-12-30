/*Module: udp
 * Author: chenjunjie
 * CreateTime: 2020/03/27
 * Description: UDP模块旨在屏蔽socket\bind\以及其中的各个陌生结构体的细节，提供给调用者简单的接口即可完成数据收发
 * */
#ifndef XUDP_H
#define XUDP_H
#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <iostream>

using namespace std;
/*server流程：先接收再发送*/
class XUdpServer {
public:
    XUdpServer();
    ~XUdpServer();

    int SetPort(int port);
    int GetPort();
    int RecvFrom(char *data, int &size);
    int SendTo(const char *data, int size);
    int Close();

private:
    int m_iListenSockId;
    struct sockaddr_in m_tInAddr;
    struct sockaddr_in m_tServerAddr;
    int m_iRecvMaxLen;
    int m_iListenPort;
};

/*Client: 先发送再接收*/
class XUdpClient {
public:
    XUdpClient() = delete;
    XUdpClient(const string &server_ip, int server_port);  //对于client来说，需要对端的地址/port就可以
    ~XUdpClient();

    int SendTo(const char *data, int size);
    int RecvFrom(char *data, int &size);
    int Close();
    int GetRemotePort();

private:
    int m_iSockId;
    struct sockaddr_in m_tServerAddr;
    int m_iServerPort;
    string m_sServerIp;

};

#endif