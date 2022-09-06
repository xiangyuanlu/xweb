#include "passthrough/serial_to_net.h"

#include <iostream>
#include <thread>

#include "common/file.h"
#include "common/shell.h"
#include "common/string.h"
#include "common/time.h"

bool SerialToNet::SetTcpServerParam(int server_port, int client_count) {
  if (m_tcpServer != nullptr) {
    m_tcpServer->Stop();
  }
  if (m_tcpServer == nullptr) {
    m_tcpServer = new XTcpServer();
  }
  m_tcpServer->SetParam(server_port, client_count);
  TcpRecvProcess recv_process =
      std::bind(&SerialToNet::tcpRecvProcess, this, _1, _2, _3);
  m_tcpServer->SetCallback(recv_process);
  return true;
}

bool SerialToNet::SetComParam(const string &com, int baudrate, int parity,
                              int databit, int stopbit, int flow_control,
                              int timeout) {
  m_sComName = com;
  string addr = "01";
  if (m_pCom != nullptr) {
    Errorf("%s flush", __FUNCTION__);
    m_pCom->Flush();
    m_pCom->Close();
    m_pCom->Reset(com, baudrate, parity, addr, databit, stopbit, flow_control,
                  timeout);
  }
  if (m_pCom == nullptr) {
    Errorf("%s new com", __FUNCTION__);
    m_pCom = new Com(com, baudrate, parity, addr, databit, stopbit,
                     flow_control, timeout);
  }
  return true;
}

bool SerialToNet::Start(string &err_msg) {
  if (m_statusCom == Status_Started) {
    Errorf("%s port:%d, has been running, not start again", __FUNCTION__,
           m_tcpServer->Port());
    return true;
  }
  if (File::IsUsed(m_sComName)) {
    string res;
    Shell::ExecCmdWithResultOriginal("fuser " + m_sComName, res);
    err_msg = "启动失败：串口被占用";
    Errorf("%s port:%d, com %s Start fail", __FUNCTION__, m_tcpServer->Port(),
           m_sComName.c_str());
    return false;
  }
  Infof("%s port:%d, com:%s", __FUNCTION__, m_tcpServer->Port(),
        m_sComName.c_str());
  //启动之前先停止
  // Stop();
  if (m_pCom->OpenOnly() < 0) {
    err_msg = "启动失败：串口打开失败";
    Errorf("%s com %s connect fail", __FUNCTION__, m_sComName.c_str());
    return false;
  }
  bool ret = m_tcpServer->Start();
  if (ret) {
    comRecvProcess();
    m_statusCom = Status_Started;
  } else {
    err_msg =
        "启动失败：监听端口" + to_string(m_tcpServer->Port()) + "建立失败";
    m_pCom->Close();
  }
  return ret;
}

void SerialToNet::Stop() {
  if (m_statusCom == Status_Started) {
    m_statusCom = Status_Stopping;
  }
  int ts = Time::GetSystemTimeCount();
  while (true) {
    if (m_statusCom == Status_Stopped) {
      Errorf("%s stopped server(%d), com(%s)", __FUNCTION__,
             m_tcpServer->Port(), m_sComName.c_str());
      break;
    }
    Time::msleep(1000);
    if (Time::GetSystemTimeCount() - ts > 60) {
      Errorf("%s stop timeout: server(%d), com(%s)", __FUNCTION__,
             m_tcpServer->Port(), m_sComName.c_str());
      break;
    }
  }
  m_tcpServer->Stop();
  m_pCom->Flush();
  m_pCom->Close();
}

bool SerialToNet::ChangeStatus(bool status, string &err_msg) {
  if (status == false) {
    Stop();
  } else {
    return Start(err_msg);
  }
  return true;
}

void SerialToNet::comRecvProcess() {
  if (m_pCom == nullptr) {
    Errorf("%s fail com is nullptr", __FUNCTION__);
    return;
  }
  if (!m_pCom->IsConnected()) {
    if (m_pCom->OpenOnly() < 0) {
      m_pCom->Close();
      Errorf("%s com %s connect fail", __FUNCTION__, m_sComName.c_str());
      return;
    } else {
      Infof("%s com %s connect success", __FUNCTION__, m_sComName.c_str());
    }
    m_pCom->Flush();
  } else {
    Infof("%s com %s has connected", __FUNCTION__, m_sComName.c_str());
  }
  auto recv_handler = [&]() {
    Infof("comRecvProcess %s recv_handler start %d", m_sComName.c_str(),
          m_statusCom);
    char readBuffer[512];
    int readOffset = 0;
    vector<unsigned char> recv_buf;
    recv_buf.reserve(200);
    while (m_statusCom == Status_Started) {
      if (!m_pCom->IsConnected()) {
        Time::msleep(1000);
        continue;
      }

      int readSize =
          m_pCom->RawRecv((char *)readBuffer + readOffset, 512 - readOffset);

      for (int i = 0; i < readSize; i++) {
        recv_buf.push_back(readBuffer[i + readOffset]);
      }

      if (readSize > 0) {
        readOffset += readSize;
      }

      if ((readSize <= 0 && readOffset > 0) || readOffset >= 512) {
        string s;
        s.insert(s.begin(), recv_buf.begin(), recv_buf.end());
        string t =
            String::ToHexString((unsigned char *)s.c_str(), s.size(), true);

        Infof("%s recv(len:%d):%s", m_sComName.c_str(), recv_buf.size(),
              t.c_str());
        if (m_tcpServer) {
          m_tcpServer->BroadcastMsg(s);
        }
        readOffset = 0;
        recv_buf.clear();
        m_pCom->Flush();
      }
    }
    m_statusCom = Status_Stopped;
  };
  thread com_recv(recv_handler);
  com_recv.detach();
}

void SerialToNet::tcpRecvProcess(int tcp_client_fd, int port,
                                 const string &msg) {
  if (m_pCom != nullptr && m_statusCom == Status_Started) {
    string s =
        String::ToHexString((unsigned char *)msg.c_str(), msg.size(), true);
    int ret = m_pCom->Send(msg.c_str(), msg.size());
    Infof("fd:%d   port:%d  data:%s", tcp_client_fd, port, s.c_str());
    if (ret < 0) {
      Errorf("%s server(%d) -> %s fail, msg(size:%d): %s", __FUNCTION__,
             m_tcpServer->Port(), m_sComName.c_str(), msg.size(), s.c_str());
      return;
    }
    Infof("%s server(%d) -> %s, msg(size:%d): %s", __FUNCTION__,
          m_tcpServer->Port(), m_sComName.c_str(), msg.size(), s.c_str());
  }
}
