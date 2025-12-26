#pragma once
#include <vector>
#include <string>
#include <list>
#include <mutex>
#include <iostream>
#include "common/tcp_server.h"
#include "common/com.h"

using namespace std;
typedef enum Status_SerialToNet{
    Status_Stopped,
    Status_Stopping,
    Status_Started
};
class SerialToNet {
public:
    SerialToNet() {
        m_tcpServer = nullptr;
        m_pCom = nullptr;
        m_statusCom = Status_Stopped;
    }
    ~SerialToNet() {
        if (m_tcpServer != nullptr) {
            delete m_tcpServer; m_tcpServer = nullptr;
        }
        if (m_pCom != nullptr) {
            delete m_pCom; m_pCom = nullptr;
        }
    }

    //设置参数，即设即用
    bool SetTcpServerParam(int server_port, int client_count);

    bool SetComParam(const string &com, int baudrate, int parity, int databit, int stopbit, int flow_control, int timeout = 3000);

    //启动服务
    bool Start(string &err_msg);

    //停止服务
    void Stop();

    bool ChangeStatus(bool status, string &err_msg);

private:
    void comRecvProcess();
    void tcpRecvProcess(int fd, int port, const string &msg);


private:
    mutex m_mtxCom2Net;
    mutex m_mtxNet2Com;
    XTcpServer* m_tcpServer;  //tcp server 句柄
    Com* m_pCom; //com句柄
    list<string> m_msgCom2Net;//com -> net 消息队列
    list<string> m_msgNet2Com;//net -> com 消息队列
    Status_SerialToNet m_statusCom;
    string m_sComName;
};
