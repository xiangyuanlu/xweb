#include "common/tcp_server.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>

#include "common/log.h"
#include "common/shell.h"
#include "common/string.h"
#include "common/time.h"
using namespace std;

/*
 * int epoll_create(int size)
 *    size: 关注的最大socket fd数
 * int epoll_ctl(int fd_epoll, int op, int fd_listen, struct epoll_event *event;
 *    fd_epoll: epoll_create的返回值
 *    op：EPOLL_CTL_ADD / EPOLL_CTL_MOD / EPOLL_CTL_DEL
 *    fd_listen: 关联的文件描述符
 *    event: 指向epoll_event
 *  int epoll_wait(int fd_epoll, struct epoll_event *events, int maxevents, int
 * timeout); 用于轮询I/O事件 events：回传待处理的事件数组
 *     max_events：每次能处理的事件数
 *     timeout: 超时，-1表示阻塞，0表示非阻塞，一般用-1
 * */

XTcpServer::XTcpServer() {
  m_status = ServerStopped;
  m_sResp = "";
  m_portListen = -1;
  m_maxCntEvnt = 10;
  m_pWaitEvts = nullptr;
}

XTcpServer::~XTcpServer() {
  if (m_portListen >= 0) {
    Stop();
  }
  if (m_pWaitEvts != nullptr) {
    delete[] m_pWaitEvts;
    m_pWaitEvts = nullptr;
  }
}

void XTcpServer::SetParam(int port, int client_count, int event_count) {
  m_maxCntListen = (client_count <= 5) ? client_count : 5;
  if (m_portListen >= 0) {
    Stop();
  }
  m_portListen = port;
  m_maxCntEvnt = event_count;
}

void XTcpServer::SetResponse(const string &resp) { m_sResp = resp; }

void XTcpServer::Stop() {
  if (m_status == ServerStarted) {
    m_status = ServerStopping;
    Errorf("server(%d) Stoping", m_portListen);

    Errorf("%s close listen fd:%d %d, epoll fd:%d", __FUNCTION__, m_fdListen,
           m_fds[0], m_fdEpoll);
    for (int i = 1; i <= m_maxCntListen; i++) {
      if (m_fds[i] > 0) {
        epoll_ctl(m_fdEpoll, EPOLL_CTL_DEL, m_fds[i], NULL);
        Infof("close m_fds:%d", m_fds[i]);
        close(m_fds[i]);
        m_fds[i] = -1;
      }
    }
    if (m_fdListen > 0) {
      Errorf("server(%d) shutdown listen:%d", m_portListen, m_fdListen);
      // shutdown：会等输出缓冲区传输完毕再发送FIN，不会清除内存socket。
      // close：无论输出缓冲区是否有数据，直接发送FIN，直接调用close，将丢失输出缓冲区数据。再执行清除内存socket。
      shutdown(m_fdListen, SHUT_RDWR);
      close(m_fdListen);
      m_fdListen = -1;
    }

    if (listen_thread.joinable()) {
      listen_thread.join();
    }
    m_status = ServerStopped;
    close(m_fdEpoll);
    Errorf("server(%d) Stopped", m_portListen);
  }
}

void XTcpServer::SetCallback(TcpRecvProcess recv_process) {
  m_funcRecvProcess = recv_process;
}

bool XTcpServer::ListenHandler() {
  //申请监听的socket
  m_fdListen = socket(AF_INET, SOCK_STREAM, 0);
  //启动tcp监听
  struct sockaddr_in my_addr;
  bzero(&my_addr, sizeof(my_addr));
  my_addr.sin_family = AF_INET;
  my_addr.sin_port = htons(m_portListen);
  my_addr.sin_addr.s_addr = htonl(INADDR_ANY);
  Errorf("my_addr:%s", inet_ntoa(my_addr.sin_addr));

  int bReuseaddr = 1;
  setsockopt(m_fdListen, SOL_SOCKET, SO_REUSEADDR, &bReuseaddr,
             sizeof(bReuseaddr));
  int bindNum = 0;

  for (;;) {
    if ((bindNum % 100) == 0) {
      int rc = bind(m_fdListen, (struct sockaddr *)&my_addr, sizeof(my_addr));
      if (rc >= 0) break;
    }
    bindNum++;

    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    if (m_status != ServerStarted) {
      Errorf("server(%d) fail: bind stop", m_portListen);
      return false;
    }
  }
  if (listen(m_fdListen, m_maxCntListen) < 0) {
    Errorf("server(%d) fail: listen fail", m_portListen);
    m_status = ServerStopped;
    return false;
  }
  Infof("server(%d) start listen, Max Listen Cnt:%d", m_portListen,
        m_maxCntListen);
  m_fds.reserve(m_maxCntListen + 1);
  for (int i = 0; i < m_maxCntListen + 1; i++) {
    m_fds.push_back(-1);
  }
  m_fds[0] = m_fdListen;  //第0个用来保存监听的socket fd，剩下保存连接的fd

  //创建epoll树，返回树根句柄
  m_fdEpoll = epoll_create(m_maxCntListen + 1);
  if (m_fdEpoll < 0) {
    Errorf("server(%d) fail: epoll_create fail", m_portListen);
    m_status = ServerStopped;
    return false;
  }
  //初始化event结构体，向epoll树添加监听的fd
  struct epoll_event evt;
  evt.data.fd = m_fdListen;
  evt.events = EPOLLIN;
  //注册epoll事件
  if (epoll_ctl(m_fdEpoll, EPOLL_CTL_ADD, m_fdListen, &evt) < 0) {
    Errorf("server(%d) fail: epoll_ctl ADD fail", m_portListen);
    m_status = ServerStopped;
    return false;
  }
  if (m_pWaitEvts == nullptr) {
    m_pWaitEvts = new epoll_event[m_maxCntEvnt];
  }
  Errorf("server %d: start wait event", m_portListen);
  //进入事件处理循环
  while (m_status == ServerStarted) {
    //等待新的事件，返回事件数量
    int fds_ready = epoll_wait(m_fdEpoll, m_pWaitEvts, m_maxCntListen + 1, 30);
    if (fds_ready < 0) {
      if (fds_ready == -1) {
        Infof("server(%d) epoll_wait == -1", m_portListen);
        continue;
      } else {
        Errorf(
            "server(%d) fail: epoll wait fault, ret:%d, m_maxCntListen:%d, "
            "fd_epoll:%d",
            m_portListen, fds_ready, m_maxCntListen, m_fdEpoll);
        break;
      }
    }
    //逐一处理事件数组
    for (int evt_idx = 0; evt_idx < fds_ready; evt_idx++) {
      //只处理可读事件
      if (!(m_pWaitEvts[evt_idx].events & EPOLLIN)) continue;
      //若输出元素为监听fd，说明有新的连接请求
      if (m_fdListen == m_pWaitEvts[evt_idx].data.fd) {
        struct sockaddr_in cli_addr;
        int cli_len = sizeof(cli_addr);
        //接入新的连接
        int fd_new = accept(m_fdListen, (struct sockaddr *)&cli_addr,
                            (socklen_t *)&cli_len);
        if (fd_new < 0) {
          Errorf("server(%d) error: accept new tcp connection fail",
                 m_portListen);
          continue;
        }
        //寻找fd空位
        int index = -1;
        for (int i = 1; i <= m_maxCntListen; i++) {
          if (m_fds[i] < 0) {
            index = i;
            break;
          }
        }
        Errorf("server %d accpet m_maxCntListen:%d index:%d", m_portListen,
               m_maxCntListen, index);
        if (index < 0) {
          Errorf(
              "server(%d) error: no usable fd left for new tcp connection, "
              "port:%d",
              m_portListen, fd_new);
          close(fd_new);
          continue;
        }
        m_fds[index] = fd_new;
        //保存客户端参数
        ClientOpt opt;
        opt.ip = inet_ntoa(cli_addr.sin_addr);
        opt.port = cli_addr.sin_port;
        m_idx2opts[index] = opt;
        Errorf("server(%d): accept new connection(%s:%d) fd:%d", m_portListen,
               opt.ip.c_str(), opt.port, m_fds[index]);
        //定义新连接的参数，并加入到epoll树中
        evt.data.fd = fd_new;
        evt.events = EPOLLIN;
        if (epoll_ctl(m_fdEpoll, EPOLL_CTL_ADD, fd_new, &evt) < 0) {
          Errorf("server(%d) fail: epoll_ctl fail", m_portListen);
          break;
        }
      } else {  //非监听fd的其他连接事件
        int index = -1;
        for (int i = 1; i <= m_maxCntListen; i++) {
          if (m_fds[i] >= 0 && m_fds[i] == m_pWaitEvts[evt_idx].data.fd) {
            index = i;
            break;
          }
        }
        if (index < 0) {
          Errorf("server(%d) error: error connection %d", m_portListen,
                 m_pWaitEvts[evt_idx].data.fd);
          continue;
        }
        char buf[1024] = "";
        int len = read(m_pWaitEvts[evt_idx].data.fd, buf, sizeof(buf));
        if (len < 0) {
          Infof("server(%d) index:%d read error,ret:%d", m_portListen, index,
                len);
        } else if (len == 0) {
          //删除epoll树中的节点
          if (epoll_ctl(m_fdEpoll, EPOLL_CTL_DEL, m_pWaitEvts[evt_idx].data.fd,
                        NULL) < 0) {
            Errorf("server(%d) fail: epoll del fault", m_portListen);
            break;
          }
          Errorf("server(%d): client(%s:%d) closed", m_portListen,
                 m_idx2opts[index].ip.c_str(), m_idx2opts[index].port);
          close(m_pWaitEvts[evt_idx].data.fd);  //关闭相应文件描述符
          m_fds[index] = -1;                    // fd占位置空
          m_idx2opts.erase(index);
        } else {
          string s_recv = String::FromCharArray((unsigned char *)buf, len);
          string o = String::ToHexString((unsigned char *)buf, len, true);
          Infof("server(%d) recv data(size:%d):%s", m_portListen, o.size(),
                o.c_str());
          m_funcRecvProcess(m_fds[index], m_portListen, s_recv);  //消息处理
        }
      }
    }
  }
  if (m_pWaitEvts != nullptr) {
    delete[] m_pWaitEvts;
    m_pWaitEvts = nullptr;
  }
  m_status = ServerStopped;
}
bool XTcpServer::Start() {
  if (m_status == ServerStarted) {
    Infof("server(%d) has been started", m_portListen);
    return true;
  }
  m_status = ServerStarted;

  listen_thread = std::thread(&XTcpServer::ListenHandler, this);
  return true;
}

bool XTcpServer::IsListen() { return (m_status == ServerStarted); }

void XTcpServer::BroadcastMsg(const string &msg) {
  if (msg.size() > 0) {
    for (int i = 1; i <= m_maxCntListen; i++) {
      if (m_fds.size() > 0 && m_fds[i] > 0) {
        write(m_fds[i], msg.c_str(), msg.size());
        Infof("server(%d) broadcast to fd:%d", m_portListen, i);
      }
    }
  }
}
/*
EListenStatus XTcpServer::listenStatus(int port) {
    //不能使用netstat
-lt，只检查21003的监听状态，当在关闭监听时，还会存在连接出于time_wait的情况
    //因此需要使用netstat -an检查全部
    string res = Shell::ExecCmdWithResultOriginal("netstat -an | grep " +
to_string(port)); vector<string> lines = String::Split(res, "\n"); for (auto &l
: lines) { if (String::Contain(l, "No such file")) { continue;
        }
        vector<string> ls = String::Split(l, " ")
    }
}*/
