#ifndef XWEB_SERVER_H
#define XWEB_SERVER_H

#include <handy/handy.h>

#include <iostream>

#include "configuration/server_config.h"

using namespace std;
using namespace handy;

class XWebServer {
 public:
  XWebServer(MultiBase *base);
  XWebServer(const XWebServer &) = delete;
  XWebServer &operator=(const XWebServer &) = delete;
  ~XWebServer();
  int ServerBind(int port);

 private:
  void serverFile(const string &prefix, const string &root);
  void redirect(const string &src, const string &dst);
  void streamRedirect(const string &src, const string &dst);
  void streamRedirectToXboard(const string &src, const string &dst);
  void NewstreamRedirectToXboard(const string &src, const string &dst);
  void onDefault();
  int parseNewWeb(const HttpConnPtr &con);

 private:
  HttpServer server;

  int m_nThreadCnt;
  // 文件路由
  map<string, string> m_mapRouter;
  // 重定向
  map<string, string> m_mapRedirect;
  // 流重定向
  map<string, string> m_mapStreamRedirect;
  map<string, string> m_mapStreamRedirectToXboard;
  unordered_map<std::string, void (*)(const HttpConnPtr &)> RedirectChoice;
  unordered_map<std::string, void (*)(const HttpConnPtr &, std::string)>
      RedirectChoiceWithId;
};

#endif
