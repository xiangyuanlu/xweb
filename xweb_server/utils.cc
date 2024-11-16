#include "utils.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <time.h>
#include <uuid/uuid.h>
using namespace handy;
std::string getXwebVersion() { return "1.0.0"; }

std::string getXconfigVersion() { return "1.0.0"; }

std::string getXboardVersion() { return "1.0.0"; }

std::string getXnorthVersion() { return "1.0.0"; }

bool RestartXboard() {
  putenv("LD_LIBRARY_PATH=/lib");
  if (0 != system("killall -9 xboard.v2") &&
      0 != system("kill -9 $(ps -ef |grep xboard.v2 |grep -v \"grep\"|head "
                  "-1|awk '{print $2}')")) {
    putenv("LD_LIBRARY_PATH=/xbrother/app/lib:/xbrother/app/usr/lib");
    return false;
  }
  putenv("LD_LIBRARY_PATH=/xbrother/app/lib:/xbrother/app/usr/lib");
  return true;
}

bool SupportVersion(const std::string &targetVersion) {
#if defined(__x86_64)
  return true;
#else
  // TODO 错误和异常应该支持还是不支持？
  try {
    std::string currVersion = getenv("AU_VERSION");
    if (currVersion.empty()) {
      Errorf("can not found AU_VERSION in env variable");
      return false;
    }
    return currVersion.compare(targetVersion) >= 0;
  } catch (const std::exception &e) {
    Errorf("get AU_VERSION in env variable error: %s", e.what());
    return false;
  }
#endif
}

void getUpgradeLogInfo(S_UpgradeLog &upgradeLog) {
  upgradeLog.time = Time::GetSystemTime();
  upgradeLog.from_version = "1.0.0";
  upgradeLog.to_version = "1.0.1";

  return;
}

std::string getClientIp(const HttpConnPtr &con) {
  return String::Split(con->str(), ":")[0];
}

bool savePostFile(const HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();
  resp.clear();
  if (req.method == "POST") {  // 处理文件上传
    auto contentType = req.getHeader("content-type");
    std::string::size_type idx = contentType.find("boundary=");
    std::string boundary = contentType.substr((int)idx + strlen("boundary="));

    MultiPartParser multiPartParser(boundary);
    multiPartParser.Bind(req.getBody().toString());
    for (int i = 0; i < multiPartParser.PartCount(); i++) {
      PartParser *parser = multiPartParser.GetPartParser(i);
      File::Write(parser->FileName(), parser->Content());
    }
    return true;
  }
  Errorf("savePostFile fail");
  return false;
}

void setResponse(const HttpConnPtr &con, HTTPStatus status,
                 const std::string &errString) {
  switch (status) {
    case HTTP_OK:  // 200
      con.getResponse().setStatus(status, "ok");
      break;
    case HTTP_ACCEPTED:
      con.getResponse().setStatus(status, "accepted");
      break;
    case HTTP_BAD_REQUEST:  // 400
      con.getResponse().setStatus(
          status, (errString.size() == 0) ? "bad request" : errString);
      break;
    case HTTP_UNAUTHORIZED:  // 401
      con.getResponse().setStatus(
          status, (errString.size() == 0) ? "unauthorized" : errString);
      break;
    case HTTP_FORBIDDEN:  // 403
      con.getResponse().setStatus(
          status, (errString.size() == 0) ? "forbidden" : errString);
      break;
    case HTTP_NOT_FOUND:  // 404
      con.getResponse().setStatus(
          status, (errString.size() == 0) ? "not found" : errString);
      break;
    case HTTP_INTERNAL_SERVER_ERROR:  // 500
      con.getResponse().setStatus(status, (errString.size() == 0)
                                              ? "internal server error"
                                              : errString);
      break;
    case HTTP_NOT_IMPLEMENTED:  // 501
      con.getResponse().setStatus(
          status, (errString.size() == 0) ? "not implemented" : errString);
      break;
    case HTTP_SERVICE_UNAVAILABLE:  // 503
      con.getResponse().setStatus(
          status, (errString.size() == 0) ? "service unavailable" : errString);
      break;
    case HTTP_INSUFFICIENT_STORAGE:  // 507
      con.getResponse().setStatus(
          status, (errString.size() == 0) ? "insufficient storage" : errString);
      break;
    default:
      con.getResponse().setStatus(
          HTTP_INTERNAL_SERVER_ERROR,
          (errString.size() == 0) ? "server error" : errString);
      break;
  }
  return;
}

void parseAddr(const std::string &addr, std::string &host, unsigned int &port) {
  auto vs = String::Split(addr, ":");
  if (vs.size() == 1) {
    host = "127.0.0.1";
    port = 80;
    return;
  }
  if (vs.size() == 2) {
    host = vs.at(0);
    port = String::DecStringToInt(vs.at(1));
  }
}

void genUUID(std::string &guid) {
  guid.clear();
  uuid_t uu;
  int i;
  uuid_generate(uu);

  char buf[3] = {0};
  for (i = 0; i < 16; i++) {
    sprintf(buf, "%02x", uu[i]);
    guid.append(buf, 2);
  }
}
