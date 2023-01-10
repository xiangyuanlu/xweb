#include "xudp.h"

XUdpServer::XUdpServer() {
    m_iListenSockId = -1;
    m_iListenPort = -1;
    m_iRecvMaxLen = 1000;
    memset(&m_tInAddr, 0, sizeof(struct sockaddr_in));

    m_iListenSockId = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_iListenSockId < 0) {
        cout<<"socket fail"<<endl;
        return;
    }
}

XUdpServer::~XUdpServer() {
    Close();
}

int XUdpServer::GetPort() {
    return m_iListenPort;
}

int XUdpServer::SetPort(int port) {
    if (m_iListenPort >= 0) {
        cout<<"udp server setport fail: m_iListenPort="<<m_iListenPort<<endl;
        return -1;
    }
    m_iListenPort = port;

    m_tServerAddr.sin_family = AF_INET;
    m_tServerAddr.sin_port = htons(port);
    string ip = "127.0.0.1";
    m_tServerAddr.sin_addr.s_addr = inet_addr(ip.c_str());
    if (bind(m_iListenSockId, (struct sockaddr *)&m_tServerAddr, sizeof(m_tServerAddr)) < 0) {
        cout<<"udp server setport fail: bind fail"<<endl;
        return -1;
    }

    return 0;
}

int XUdpServer::SendTo(const char *data, int size) {
    if (m_iListenPort < 0) {
        return -1;
    }
    return sendto(m_iListenSockId, (char *)&data, size, 0, (struct sockaddr *)&m_tInAddr, sizeof(struct sockaddr_in));
}

int XUdpServer::RecvFrom(char *data, int &size) {
    if (m_iListenPort < 0) {
        return -1;
    }
    socklen_t addr_len = sizeof(struct sockaddr_in);
    size = recvfrom(m_iListenSockId, data, m_iRecvMaxLen, 0, (struct sockaddr *) &m_tInAddr, &addr_len);
    if (size <= 0) {
        return -1;
    }
    return size;
}

int XUdpServer::Close() {
    close(m_iListenSockId);
    return 0;
}

/*-------------------------------------------------------------*/
XUdpClient::XUdpClient(const string &server_ip, int server_port) {
    m_sServerIp = server_ip;
    m_iServerPort = server_port;
    m_iSockId = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_iSockId < 0) {
        return;
    }
    memset(&m_tServerAddr, 0, sizeof(m_tServerAddr));
    m_tServerAddr.sin_family = AF_INET;
    m_tServerAddr.sin_port = htons(server_port);
    m_tServerAddr.sin_addr.s_addr = inet_addr(server_ip.c_str());
}

XUdpClient::~XUdpClient() {
    Close();
}

int XUdpClient::RecvFrom(char *data, int &size) {
    if (m_iSockId < 0) {
        return -1;
    }
    socklen_t addr_len = sizeof(struct sockaddr_in);
    return recvfrom(m_iSockId, data, size, 0, (struct sockaddr*) &m_tServerAddr, &addr_len);
}

int XUdpClient::SendTo(const char *data, int size) {
    if (m_iSockId < 0) {
        cout<<"udp client send fail, socketid:"<<m_iSockId<<endl;
        return -1;
    }
//    cout<<"client port:"<<m_iServerPort<<" sending"<<endl;
    socklen_t addr_len = sizeof(struct sockaddr_in);
    return sendto(m_iSockId, data, size, 0, (struct sockaddr *)&m_tServerAddr, sizeof(m_tServerAddr));
}

int XUdpClient::Close() {
    close(m_iSockId);
    return 0;
}

int XUdpClient::GetRemotePort() {
    return m_iServerPort;
}