#pragma once
#include <vector>
#include <string>

using namespace std;
class XTcpClient {
public:
    XTcpClient();
    ~XTcpClient();

    int Connect(const string &remote_ip, int remote_port);
    int SendAndRecv(const string &send_content, string &recv_content);
    int Send(const string &send_content);
    int Recv(string &send_content);
    void Close();

private:
    int m_fd;
};
