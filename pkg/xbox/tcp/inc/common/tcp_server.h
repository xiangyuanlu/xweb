#pragma once
#include <sys/epoll.h>

#include <functional>
#include <map>
#include <string>
#include <thread>
#include <vector>

using namespace std;
using namespace std::placeholders;

typedef std::function<void(int, int, string)>
    TcpRecvProcess;  // tcp_client_fd, port, msg

/*example:
 *class Test {
public:
    void update(int, const string &ip) {
        cout<<"update "<<ip<<endl;
    }
    void bind() {
        TcpRecvProcess recv_process = std::bind(&Test::update, this, _1);
        TcpServer tcpServer(8001, 10);
        tcpServer.SetResponse("ok ");
        tcpServer.SetCallback(recv_process);
        tcpServer.StartListen();
    }
};
 * */

enum ETcpServerStatus {
  ServerStopped = 0,
  ServerStopping,
  ServerStarted,
};

enum EListenStatus {
  ListenStop = 0,
  Listening,
  ListenTimewait,
};

struct ClientOpt {
  string ip;
  int port;
};

class XTcpServer {
 public:
  XTcpServer();
  ~XTcpServer();

  //支持设置server端口号、最大连接个数，事件处理最大个数
  void SetParam(int port, int client_count = 10, int event_count = 10);

  //设置server默认的回应消息
  void SetResponse(const string &resp);

  //设置消息处理回调函数
  void SetCallback(TcpRecvProcess recvProcess);

  //启动监听、停止监听、判断是否监听
  bool Start();
  void Stop();
  bool IsListen();

  //把消息广播到各个在活连接上
  void BroadcastMsg(const string &msg);

  int Port() { return m_portListen; }

 private:
  bool ListenHandler();

 private:
  ETcpServerStatus m_status;  //状态
  int m_fdListen;             //监听的文件描述符
  std::thread listen_thread;  //监听thread
  int m_fdEpoll;              // epoll文件描述符
  int m_portListen;           //监听端口
  int m_maxCntListen;         //最大连接数
  int m_maxCntEvnt;           // epoll同时能监听的最大事件个数
  epoll_event *m_pWaitEvts;   // epoll等待事件列表
  string m_sResp;             //默认返回消息
  vector<int> m_fds;          // socket占位
  TcpRecvProcess m_funcRecvProcess;  //回调函数
  map<int, ClientOpt> m_idx2opts;    //保存客户端的参数
};