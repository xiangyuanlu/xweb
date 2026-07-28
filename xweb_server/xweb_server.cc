#include "xweb_server.h"

#include <Poco/StreamCopier.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <limits.h>
#include <sstream>
#include <unordered_map>

// #include "Poco/Net/HTTPClientSession.h"
// #include "Poco/Net/HTTPRequest.h"
// #include "Poco/Net/HTTPResponse.h"
#include "auth/auth_manager.h"
#include "cinatra.hpp"
#include "cmdb/cmdb_manager.h"
#include "common/json_config.h"
#include "common/string.h"
#include "nlohmann/json.hpp"
#include "oplog/oplog.h"
using namespace std;
using namespace Poco;
using namespace std::placeholders;
using namespace handy;
// using Poco::Net::HTTPClientSession;
// using Poco::Net::HTTPRequest;
// using Poco::Net::HTTPResponse;

namespace {
bool IsUnsafeUri(const string &uri) {
  string lower_uri = uri;
  std::transform(lower_uri.begin(), lower_uri.end(), lower_uri.begin(),
                 [](unsigned char c) { return std::tolower(c); });

  return uri.find("..") != string::npos || uri.find('\\') != string::npos ||
         lower_uri.find("%2e") != string::npos ||
         lower_uri.find("%2f") != string::npos ||
         lower_uri.find("%5c") != string::npos ||
         lower_uri.find("%00") != string::npos;
}

bool IsRoutePrefixMatch(const string &uri, const string &prefix) {
  if (uri.compare(0, prefix.size(), prefix) != 0) {
    return false;
  }
  if (prefix.empty() || prefix.back() == '/') {
    return true;
  }
  return uri.size() == prefix.size() || uri[prefix.size()] == '/';
}

bool IsSafeStaticFilePath(const string &root, const string &fpath) {
  char real_root[PATH_MAX] = {0};
  char real_path[PATH_MAX] = {0};

  if (realpath(root.c_str(), real_root) == nullptr ||
      realpath(fpath.c_str(), real_path) == nullptr) {
    return false;
  }

  string root_path(real_root);
  string file_path(real_path);
  if (file_path == root_path) {
    return true;
  }

  if (!root_path.empty() && root_path.back() != '/') {
    root_path += "/";
  }
  return file_path.compare(0, root_path.size(), root_path) == 0;
}
}  // namespace

HttpCallBack decorate(const HttpCallBack &cb) {
  return [=](const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    resp.clear();

    auto auth = AuthManager::Instance();
    auto err = auth->CheckAuth(getClientIp(con), req.headers["cookie"]);
    try {
      resp.headers["Content-Type"] = "application/json";
      resp.setStatus(200, "OK");

      cb(con);

      con.sendResponse();
      if (con.getRequest().version == "HTTP/1.0") {
        con->close();
      }
    } catch (const std::exception &e) {
      Errorf("%s", e.what());
      string err(e.what());
      resp.setStatus(500, "Internal server error: " + err);
      con.sendResponse();
      if (con.getRequest().version == "HTTP/1.0") {
        con->close();
      }
    }
  };
}

HttpCallBack authDecorate(const HttpCallBack &cb) {
  return [=](const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    resp.clear();

    auto auth = AuthManager::Instance();
    auto err = auth->CheckAuth(getClientIp(con), req.headers["cookie"]);
    if (!err) {
      resp.setStatus(401, "Unauthorized");
      CJsonObject respObj;
      respObj.SetFail();
      resp.body = Slice(respObj.ToString());
      con.sendResponse();
      if (con.getRequest().version == "HTTP/1.0") {
        con->close();
      }
      return;
    }

    try {
      resp.headers["Content-Type"] = "application/json";
      resp.setStatus(200, "OK");

      cb(con);

      con.sendResponse();
      if (con.getRequest().version == "HTTP/1.0") {
        con->close();
      }
    } catch (const std::exception &e) {
      Errorf("%s", e.what());
      string err(e.what());
      resp.setStatus(500, "Internal server error: " + err);
      con.sendResponse();
      if (con.getRequest().version == "HTTP/1.0") {
        con->close();
      }
    }
  };
}

HttpCallBack authEmptyDecorate(const HttpCallBack &cb) {
  return [=](const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    resp.clear();

    auto auth = AuthManager::Instance();
    bool err = auth->CheckAuth(getClientIp(con), req.headers["cookie"]);
    if (!err) {
      resp.setStatus(401, "Unauthorized");
      CJsonObject respObj;
      respObj.SetFail();
      resp.body = Slice(respObj.ToString());
      con.sendResponse();
      if (con.getRequest().version == "HTTP/1.0") {
        con->close();
      }
      return;
    }

    try {
      cb(con);
    } catch (const std::exception &e) {
      Errorf("%s", e.what());
      resp.setStatus(500, "Internal server error");
      con.sendResponse();
      if (con.getRequest().version == "HTTP/1.0") {
        con->close();
      }
    }
  };
}

HttpCallBack jsonFileHandler(const string &fpath) {
  return [=](const HttpConnPtr &con) {
    HttpResponse &resp = con.getResponse();
    resp.clear();
    resp.headers["Content-Type"] = "application/json";
    resp.setStatus(200, "OK");

    con.sendFile(fpath);

    if (con.getRequest().version == "HTTP/1.0") {
      con->close();
    }
  };
}

HttpCallBack htmlFileHandler(const string &fpath) {
  return [=](const HttpConnPtr &con) {
    HttpResponse &resp = con.getResponse();
    resp.clear();
    resp.headers["Content-Type"] = "text/html";
    resp.setStatus(200, "OK");

    con.sendFile(fpath);

    if (con.getRequest().version == "HTTP/1.0") {
      con->close();
    }
  };
}

XWebServer::XWebServer(MultiBase *base) : server(base) {}

XWebServer::~XWebServer() {}

void XWebServer::serverFile(const string &prefix, const string &root) {
  // 用于代理文件
  if (prefix[0] != '/' || prefix[prefix.length() - 1] != '/') {
    Errorf("error route: '%s', should start with '/' and end with '/'",
           prefix.c_str());
  }
  m_mapRouter[prefix] = root;
}

void XWebServer::redirect(const string &src, const string &dst) {
  // 用于重定向
  m_mapRedirect[src] = dst;
}

void XWebServer::streamRedirect(const string &src, const string &dst) {
  // 用于流重定向
  m_mapStreamRedirect[src] = dst;
}

void XWebServer::streamRedirectToXboard(const string &src, const string &dst) {
  // 用于流重定向
  m_mapStreamRedirectToXboard[src] = dst;
}

int XWebServer::ServerBind(const std::string &ip, int port) {
  // if (m_pServer != nullptr || m_nThreadCnt <= 0) {
  //    return -1;
  //}
  // MultiBase base(m_nThreadCnt);
  // HttpServer server(&base);
  int ret = server.bind(ip, port);

  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);

  if (ret) {
    Errorf("bind failed %d %s", errno, strerror(errno));
  }

  serverFile("/", globalCfg.at("dir_web_root"));
  serverFile("/device_template/", globalCfg.at("dir_xtemplate"));
  serverFile("/api/v2/system/", globalCfg.at("dir_sys"));
  serverFile("/api/v2/auth/menu/", globalCfg.at("dir_menu"));

  // 代理驱动文件
  serverFile("/device_template/drivers/", globalCfg.at("dir_drivers"));

  // 代理抓包数据
  serverFile("/PacketCapture/", "/PacketCapture/");
  serverFile("/xboardError", "/xboardError");

  // index
  // server.onGet("/", htmlFileHandler("web_frontend/page/login/login.html"));
  redirect("/", "/page/login/login.html");

  redirect("/tools", "/page/tools/tools.html");

  // 转发北向接口
  streamRedirect("/api/v2/configs/xbroker/", globalCfg.at("addr_xnorth"));
  //////////////////////////////
  // 直接使用json文件模拟接口
  server.onPost("/api/v2/cmdb/resources/items", authDecorate(itemsHandler));

  server.onGet("/api/v2/system/info/version", decorate(versionHandler));

  server.onGet(
      "/api/v2/system/page_info",
      jsonFileHandler(globalCfg["dir_config_root"] + "/sys/page_info"));
  server.onGet(
      "/api/v2/auth/employee",
      jsonFileHandler(globalCfg["dir_config_root"] + "/auth/employee.json"));
  server.onGet(
      "/api/v3/system/version/process",
      jsonFileHandler(globalCfg["dir_config_root"] + "/sys/process.json"));
  server.onGet(
      "/api/v2/system/check_module",
      jsonFileHandler(globalCfg["dir_config_root"] + "/sys/check_module.json"));
  server.onGet(
      "/api/v2/project/setting",
      jsonFileHandler(globalCfg["dir_config_root"] +
                      "/project/setting/enable_device_authentication.json"));
  // server.onGet("/api/v2/system/system_information",
  // jsonFileHandler(globalCfg["dir_config_root"]+"/sys/system_information.json"));
  server.onGet("/api/v2/system/system_information",
               decorate(systemInformationHandler));

  server.onGet("/device_template/config_ui.json",
               jsonFileHandler(globalCfg["file_config_ui"]));

  /////////////////////////////
  server.onGet("/api/v2/system/authorization", decorate(snHandler));
  server.onPost("/api/v2/system/authorization", decorate(licenseUploadHandler));

  server.onPost("/api/v2/auth/sso/login", decorate(loginHandler));
  server.onPost("/api/v2/auth/sso/logout", authDecorate(logoutHandler));
  server.onPost("/api/v2/auth/employee/change_password",
                authDecorate(changePasswordHandler));

  server.onPost("/api/v2/sys/whitelist", authDecorate(whiteListHandler));
  server.onGet("/api/v2/sys/version/info", authDecorate(sysVersionInfoHandler));
  server.onPost("/api/v3/system/sysfile_upload",
                authDecorate(recvUpgradeFileHandler));
  server.onGet("/api/v3/system/upgrade", authDecorate(upgradeHandler));

  server.onGet("/api/v3/system/backup/export",
               authEmptyDecorate(backupExportHandler));
  server.onPost("/api/v3/system/backup/import",
                authDecorate(backupImportHandler));
  server.onGet("/api/v3/system/backup/list", authDecorate(backupListHandler));
  server.onDelete("/api/v3/system/backup/delete",
                  authDecorate(backupDeleteHandler));
  server.onPost("/api/v3/system/backup/restore",
                authDecorate(backupRestoreHandler));
  server.onPost("/api/v3/system/backup/backup",
                authDecorate(backupBackupHandler));
  server.onPost("/api/v3/communication/show",
                authDecorate(communicationShowHandler));
  server.onGet("/api/v3/system/backup/status",
               authDecorate(backupStatusHandler));
  server.onPost("/api/v3/communication/reset",
                authDecorate(communicationResetHandler));
  server.onGet("/api/v3/communication/status",
               authDecorate(communicationStatusHandler));
  server.onGet("/api/v3/system/limitinterval/info",
               authDecorate(GetLimitIntervalHandler));
  server.onPost("/api/v3/system/limitinterval/reset",
                authDecorate(ResetLimitIntervalHandler));

  server.onPost("/api/v2/system/reboot_system", authDecorate(sysRebootHandler));

  server.onGet("/api/v2/system/time_info", authDecorate(getSysTimeHandler));
  server.onPost("/api/v2/system/time_info", authDecorate(setSysTimeHandler));

  server.onPost("/api/v2/system/time_sync",
                authDecorate(systemTimeSyncHandler));

  server.onGet("/api/v2/system/network_addr",
               authDecorate(getNetworkInfoHandler));
  server.onPost("/api/v2/system/network_addr",
                authDecorate(setNetworkInfoHandler));

  server.onPost("/api/v2/system/network_route",
                authDecorate(setNetworkRouteHandler));
  server.onGet("/api/v2/system/network_route",
               authDecorate(getNetworkRouteHandler));
  server.onGet("/api/v2/system/mode", authDecorate(getHardwareConfigHandler));
  server.onPut("/api/v2/system/mode", authDecorate(setHardwareConfigHandler));

  server.onGet("/api/v2/system/comlist", authDecorate(getComlistHandler));
  // server.onGet("/api/v2/system/comlist",
  // jsonFileHandler(globalCfg["dir_xtemplate"] + "/" + "config_sys_com.json"));
  server.onPost("/api/v2/tools/com/msg", authDecorate(comMsgHandler));

  server.onGet("/api/v2/system/penetrate/serial",
               authDecorate(passThroughGetHandler));
  server.onPost("/api/v2/system/penetrate/serial",
                authDecorate(passThroughPostHandler));
  server.onGet("/api/v2/system/penetrate/io",
               authDecorate(ioPassthroughGetHandler));
  server.onPost("/api/v2/system/penetrate/io",
                authDecorate(ioPassthroughPostHandler));

  server.onPost("/api/v2/system/op_record", authDecorate(getOperateRecord));

  /////////////////////////////////////////////////////////////////////////
  // 设备操作
  server.onPost("/api/v3/project/device/apply",
                authDecorate(applyDeviceHandler));  //新增设备列表
  server.onGet("/api/v3/project/device/device_id",
               authDecorate(defaultDeviceIDHandler));  //默认设备编码列表
  server.onPost("/api/v3/project/device/new",
                authDecorate(newDeviceHandler));  //新增设备列表
  server.onDelete("/api/v3/project/device/delete",
                  authDecorate(deleteDeviceHandler));  //删除设备列表
  server.onPost("/api/v3/project/device/update",
                authDecorate(updateDeviceHandler));  //修改设备列表
  server.onGet("/api/v3/project/device/list",
               authDecorate(getDeviceListHandler));  //查看设备列表

  server.onGet("/api/v3/project/device/info",
               authDecorate(getDeviceInfoHandler));  //获取设备信息

  server.onPut("/api/v3/project/device/status/control",
               authDecorate(updateDevicesStatusHandler));  //获取设备信息

  server.onGet("/api/v3/project/device/children",
               authDecorate(getDeviceSpotListInfoHandler));  //获取设备测点信息
  server.onGet(
      "/api/v3/project/device/children/status",
      authDecorate(getDeviceSpotListStatusHandler));  //获取设备测点状态

  server.onPost(
      "/api/v3/project/device/spots/value",
      authDecorate(getSpotStatusValuesHandler));  //获取指定测点状态 guanty
  // server.onPost("/api/v3/project/device/spots/status",
  // authDecorate(getDeviceSpotStatusHandler));//获取设备测点状态
  server.onPost("/api/v3/project/device/spot/control",
                authDecorate(spotCtrlHandler));  //控制设备测点状态
  server.onGet("/api/v3/project/device/count",
               authDecorate(deviceCountHandler));  //获取设备数量
  server.onGet("/api/v3/project/spots/count",
               authDecorate(spotCountHandler));  //获取设备数量

  server.onGet("/api/v3/xboard/device/list",
               decorate(getDeviceListFromXboardHandler));  //查看设备列表
  server.onGet("/api/v3/xboard/device/info",
               decorate(getDeviceInfoFromXboardHandler));  //获取设备信息

  streamRedirectToXboard("/api/v3/project/device/debug",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/project/device/status",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/project/device/communication",
                         globalCfg.at("addr_xboard"));

  streamRedirectToXboard("/api/v3/project/device/task",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/project/device/task/command",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/project/device/local_storage",
                         globalCfg.at("addr_xboard"));

  server.onGet("/api/v3/project/device/test",
               authDecorate(deviceConnectionTestHandler));  //获取设备信息

  // cmdb
  server.onPost("/xcmdb.Cmdb/ListGetLocalResources",
                decorate(getLocalResourcesHandler));
  server.onGet("/xcmdb.Cmdb/resources/all", decorate(getCMDBResourcesHandler));
  server.onPost("/xagent.XAgent/Control",
                decorate(spotCtrlHandler));  //控制设备测点状态，北向特别定制
  server.onPost("/api/v3/project/xnorth/refresh",
                decorate(xnorthRefreshHandler));  //刷新北向

  // 驱动操作
  server.onPost("/api/v2/driver/query", authDecorate(driverQueryHandler));
  server.onPost("/api/v2/driver/import", authDecorate(driverImportHandler));
  server.onGet("/api/v3/driver/info", authDecorate(driverInfoHandler));
  server.onGet("/api/v3/driver/groups", authDecorate(groupHandler));
  server.onDelete("/api/v2/driver/del", authDecorate(driverDeleteHandler));

  streamRedirectToXboard("/api/v2/driver/setting", globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v2/driver/debug", globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v2/driver/task/export",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/project/device/communication/export",
                         globalCfg.at("addr_xboard"));

  //协议描述文件管理 add by guanty
  server.onGet("/api/v3/protocol/list", authDecorate(protocolListHandler));
  server.onPost("/api/v3/protocol/import", authDecorate(protocolImportHandler));
  server.onDelete("/api/v3/protocol/delete",
                  authDecorate(protocolDeleteHandler));
  //北向配置和插件管理
  server.onGet("/api/v2/plugin/north/config", decorate(northConfigHandler));
  server.onPost("/api/v2/plugin/north/import",
                decorate(northConfigImportHandler));
  server.onDelete("/api/v2/plugin/north/delete",
                  decorate(northConfigDeleteHandler));
  //采集组件管理
  server.onGet("/api/v3/plugin/list", authDecorate(pluginListHandler));
  server.onPost("/api/v3/plugin/import", authDecorate(pluginImportHandler));
  server.onDelete("/api/v3/plugin/delete", authDecorate(pluginDeleteHandler));

  // 增加探活接口
  server.onGet("/keep_alive", decorate(keepaliveHandler));

  //联动策略
  streamRedirectToXboard("/api/v2/strategy/list", globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v2/strategy/info", globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v2/strategy/add", globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v2/strategy/update",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v2/strategy/delete",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v2/strategy/enable",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v2/strategy/run", globalCfg.at("addr_xboard"));

  //存储配置
  streamRedirectToXboard("/api/v2/storage/xtsdb/get",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v2/storage/xtsdb/set",
                         globalCfg.at("addr_xboard"));

  streamRedirectToXboard("/api/v3/device/private", globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/event/eventInfo",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/event/UpdateRuleFile",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/event/GetRuleFile",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/event/alarmType",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/event/alarmLevel",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/event/eventExport",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/event/alarmRule",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/event/ruleSchema",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/event/setSchema",
                         globalCfg.at("addr_xboard"));

  //检活
  streamRedirectToXboard("/api/v3/xboard/keep_alive",
                         globalCfg.at("addr_xboard"));

  //*******xboard文件服务
  streamRedirectToXboard("/api/v3/xboard/export", globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/xboard/export:progress",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/xboard/import", globalCfg.at("addr_xboard"));

  //取代服务
  streamRedirectToXboard("/api/v3/xboard/substitute/update",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/xboard/substitute/enable",
                         globalCfg.at("addr_xboard"));
  streamRedirectToXboard("/api/v3/xboard/substitute/disable",
                         globalCfg.at("addr_xboard"));

  streamRedirectToXboard("/metrics",
                         globalCfg.at("addr_xboard"));

  onDefault();
  return ret;
}
static std::unordered_map<std::string, cinatra::http_method> method_map = {
    {"GET", cinatra::http_method::GET},
    {"POST", cinatra::http_method::POST},
    {"PUT", cinatra::http_method::PUT},
    {"DELETE", cinatra::http_method::DEL},
    {"TRACE", cinatra::http_method::TRACE}};
void redirectRequest(string &host, unsigned int port, HttpRequest &req,
                     HttpResponse &resp) {
  auto cli_north = cinatra::client_factory::instance().new_client();
  //构建请求
  std::shared_ptr<void> _{nullptr, [&](auto &&) { cli_north->close(); }};
  string uri = req.uri;
  auto res = String::Strip(uri, "/api/v2/configs/xbroker/xnorth/");

  cinatra::response_data res_data;
  if (String::Contain(uri, "check")) {
    //查询北向状态
    auto id = String::Strip(res, ":check");
    uri = "http://" + host + ":" + std::to_string(port) +
          "/api/v2/configs/xbroker/xnorth/check?id=" + id;

    res_data = cli_north->get(uri);

  } else if (String::Contain(uri, "refresh")) {
    //重新连接北向
    auto id = String::Strip(res, ":refresh");
    uri = "http://" + host + ":" + std::to_string(port) +
          "/api/v2/configs/xbroker/xnorth/refresh";
    string body = req.getBody().toString();
    nlohmann::json jsonPost = nlohmann::json::parse(body);
    jsonPost["id"] = id;

    res_data = cli_north->post(uri, jsonPost.dump());

  } else if (req.method == "DELETE") {
    //删除北向
    uri = "http://" + host + ":" + std::to_string(port) +
          "/api/v2/configs/xbroker/xnorth/delete?id=" + res;

    res_data = cli_north->request(cinatra::http_method::DEL, uri,
                                  cinatra::req_content_type::json, 15,
                                  req.getBody().toString());

    nlohmann::json jsonResp = nlohmann::json::parse(res_data.resp_body);

    if (jsonResp.contains("payload")) {
      string temp = jsonResp["payload"].dump();
      jsonResp["payload"] = temp;
    }

    resp.body = jsonResp.dump();

    return;
  } else if (req.method == "PATCH") {
    //更新北向信息

    string body = req.getBody().toString();
    nlohmann::json jsonPost = nlohmann::json::parse(body);

    if (body.size() > 0) {
      if (jsonPost.contains("payload")) {
        string srcPayload = jsonPost["payload"];
        nlohmann::json jsonPayload = nlohmann::json::parse(srcPayload);
        //标准北向默认mqtt，其他协议显示指定
        if (!jsonPayload.contains("protocol")) {
          jsonPayload["protocol"] = "mqtt";
        }
        jsonPost["payload"] = jsonPayload;

      } else {
        Errorf("string:%s", body.c_str());
      }
      // jsonPost.erase("error_code");
      // jsonPost.erase("error_msg");
    }
    uri = "http://" + host + ":" + std::to_string(port) +
          "/api/v2/configs/xbroker/xnorth/update";

    res_data = cli_north->post(uri, jsonPost.dump());

    nlohmann::json jsonResp = nlohmann::json::parse(res_data.resp_body);

    if (jsonResp.contains("payload")) {
      string temp = jsonResp["payload"].dump();
      jsonResp["payload"] = temp;
    }
    resp.body = jsonResp.dump();

    return;
  } else if (String::Contain(uri, "list")) {
    //获取北向列表，使用协议名作为参数查询，默认mqtt
    uri = "http://" + host + ":" + std::to_string(port) + req.query_uri;

    res_data = cli_north->get(uri);

    nlohmann::json jsonResp = nlohmann::json::parse(res_data.resp_body);
    if (jsonResp.contains("configs") && jsonResp["configs"].is_array()) {
      for (auto &c : jsonResp["configs"]) {
        if (c.contains("payload")) {
          string payloadStr = c["payload"].dump();
          c["payload"] = payloadStr;
        }
      }
    }
    resp.body = jsonResp.dump();

    return;

  } else if (String::Contain(uri, "progress")) {
    uri = "http://" + host + ":" + std::to_string(port) + req.query_uri;

    res_data = cli_north->get(uri);

  } else if (String::Contain(uri, "advanced")) {
    //只使用post方法，保留所有查询参数
    uri = "http://" + host + ":" + std::to_string(port) + req.query_uri;
    res_data = cli_north->post(uri, req.getBody().toString());
  } else {
    //添加北向，修改北向状态
    if (req.method == "POST") {
      /* code */

      string body = req.getBody().toString();
      nlohmann::json jsonPost = nlohmann::json::parse(body);

      if (body.size() > 0) {
        if (jsonPost.contains("payload")) {
          string srcPayload = jsonPost["payload"];
          nlohmann::json jsonPayload = nlohmann::json::parse(srcPayload);
          //标准北向默认mqtt，其他协议显示指定
          if (!jsonPayload.contains("protocol")) {
            jsonPayload["protocol"] = "mqtt";
          }
          jsonPost["payload"] = jsonPayload;
        } else {
          Errorf("string:%s", body.c_str());
        }
      }
      uri = "http://" + host + ":" + std::to_string(port) + req.query_uri;

      res_data = cli_north->post(uri, jsonPost.dump());

    } else if (req.method == "GET") {
      uri = "http://" + host + ":" + std::to_string(port) +
            "/api/v2/configs/xbroker/xnorth/info?id=" + res;

      res_data = cli_north->get(uri);
    }

    if (res_data.status != 200)
      resp.setStatus(res_data.status, (std::string)res_data.resp_body);
    else {
      nlohmann::json jsonResp = nlohmann::json::parse(res_data.resp_body);
      if (jsonResp.contains("payload")) {
        string temp = jsonResp["payload"].dump();
        jsonResp["payload"] = temp;
      }
      resp.body = jsonResp.dump();
    }

    return;
  }

  if (res_data.status != 200)
    resp.setStatus(res_data.status, (std::string)res_data.resp_body);
  else
    resp.body = (std::string)res_data.resp_body;
}

void redirectRequestToXboard(string &host, unsigned int port, HttpRequest &req,
                             HttpResponse &resp) {
  auto cli_xboard = cinatra::client_factory::instance().new_client();
  std::shared_ptr<void> _{nullptr, [&](auto &&) { cli_xboard->close(); }};
  std::vector<string> vctUri = String::Split(req.uri, "/");
  string uri = "/" + vctUri[vctUri.size() - 1];
  int vSize = vctUri.size();
  if (req.uri.find("/task/command") != string::npos ||
      req.uri.find("driver") != string::npos ||
      req.uri.find("/device/private") != string::npos ||
      req.uri.find("strategy") != string::npos ||
      req.uri.find("xtsdb") != string::npos ||
      req.uri.find("event") != string::npos ||
      req.uri.find("substitute") != string::npos ||
      req.uri.find("/communication/export") != string::npos) {
    if (vSize >= 2) {
      uri = "/" + vctUri[vctUri.size() - 2] + "/" + vctUri[vctUri.size() - 1];
    }
  }

  if (req.args.size() > 0) {
    uri += "?";
    auto iter = req.args.begin();
    for (; iter != req.args.end(); iter++) {
      uri += iter->first + "=" + iter->second;
      if (++iter != req.args.end()) {
        uri += "&";
      }
      iter--;
    }
  }
  uri = "http://" + host + ":" + std::to_string(port) + uri;

  int timeout = 15;
  if (uri.find("/task/export") != std::string::npos) {
    // au02 设备导出抓包数据文件时，打包很慢，需要较大的超时时间
    timeout = 2 * 3600;
  }
  if (uri.find("/communication/export") != std::string::npos) {
    // au02 设备导出抓包数据文件时，打包很慢，需要较大的超时时间
    timeout = 60;
  }
  Infof("xweb to xboard uri {}", uri);
  auto res_data = cli_xboard->request(method_map[req.method], uri,
                                      cinatra::req_content_type::json, timeout,
                                      req.getBody().toString());
  Infof("xweb to xboard response status {}", res_data.status);

  if (res_data.status != 200)
    resp.setStatus(res_data.status, (std::string)res_data.resp_body);
  else
    resp.body = (std::string)res_data.resp_body;
}

void XWebServer::onDefault() {
  // onDefault 用于处理默认，由于serveFile可以多次调用，以便代理多个目录
  server.onDefault([this](const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    resp.clear();
    auto auth = AuthManager::Instance();
    //该校验没有使用到，谁需要用了再加上22-12-20
    // auto err = auth->CheckAuth(getClientIp(con), req.headers["cookie"]);

    if (IsUnsafeUri(req.uri)) {
      resp.setNotFound();
      con.sendResponse();
      return;
    }

    try {
      //处理重定向，不修改uri
      for (auto r : m_mapStreamRedirect) {
        if (String::StartWith(req.uri, r.first)) {
          string host = "127.0.0.1";
          unsigned int port = 80;
          parseAddr(r.second, host, port);

          resp.headers["Content-Type"] = "application/json";
          resp.setStatus(200, "OK");

          redirectRequest(host, port, req, resp);
          if (String::Contain(req.uri, "/api/v2/configs/xbroker/xnorth")) {
            string descStr = "";
            string typeStr = "";
            string respStr = resp.getBody().toString();
            CJsonObject respObj(respStr);
            string errorCode;
            respObj.Get("error_code", errorCode);
            string resultStr = errorCode.compare("00") == 0 ? "成功" : "失败";
            if (req.method == "POST") {
              if (String::Contain(req.uri, "status")) {
                //修改北向状态
                nlohmann::json jsonPost =
                    nlohmann::json::parse(req.getBody().toString());
                string srcPayload = jsonPost["payload"];
                nlohmann::json jsonPayload = nlohmann::json::parse(srcPayload);
                bool enable = jsonPost["enable"];
                string protocol = jsonPayload["protocol"];
                if (String::Contain(protocol, "snmp")) {
                  protocol = "SNMP";
                }
                if (enable) {
                  descStr = "开启" + protocol + "北向";
                  typeStr = "开启";
                } else {
                  descStr = "关闭" + protocol + "北向";
                  typeStr = "关闭";
                }
              } else if (String::Contain(req.uri, "refresh")) {
                //原来没有这个日志，标准北向的刷新会显示新增北向日志22-12-20
                nlohmann::json reqBody =
                    nlohmann::json::parse(req.getBody().toString());
                //标准北向才会使用guid
                string northGuid = reqBody["id"];
                descStr = "刷新北向" + northGuid;
                typeStr = "刷新";
              } else if (String::Contain(req.uri, "advanced")) {
                // TODO：添加拓展接口日志
              } else {
                //创建北向
                nlohmann::json jsonPost =
                    nlohmann::json::parse(req.getBody().toString());
                string srcPayload = jsonPost["payload"];
                nlohmann::json jsonPayload = nlohmann::json::parse(srcPayload);
                string protocol;
                if (jsonPayload.contains("protocol")) {
                  protocol = jsonPayload["protocol"];
                  if (String::Contain(protocol, "snmp")) {
                    protocol = "SNMP";
                  }
                } else {
                  protocol = "标准";
                }
                descStr = "创建" + protocol + "北向";
                typeStr = "新增";
              }

            } else if (req.method == "PATCH") {
              nlohmann::json jsonPost =
                  nlohmann::json::parse(req.getBody().toString());
              string srcPayload = jsonPost["payload"];
              nlohmann::json jsonPayload = nlohmann::json::parse(srcPayload);
              string protocol;
              if (jsonPayload.contains("protocol")) {
                protocol = jsonPayload["protocol"];
                if (String::Contain(protocol, "snmp")) {
                  protocol = "SNMP";
                }
              } else {
                protocol = "标准";
              }
              descStr = "修改" + protocol + "北向";
              typeStr = "修改";
            } else if (req.method == "DELETE") {
              descStr = "删除北向";
              typeStr = "删除";
            }
            if (descStr.length() > 0) {
              OpLog::Instance()->WriteOpLog("admin", "工程配置->北向连接",
                                            typeStr, getClientIp(con), descStr,
                                            resultStr, "");
            }
          }
          con.sendResponse();
          return;
        }
      }

      //处理提交给Xboard的请求，修改uri，只取最后一个/后面的信息
      for (auto r : m_mapStreamRedirectToXboard) {
        if (String::StartWith(req.uri, r.first)) {
          string host = "127.0.0.1";
          unsigned int port = 80;
          parseAddr(r.second, host, port);
          //其他类型的请求，xboard自行更改header
          resp.headers["Content-Type"] = "application/json";
          resp.setStatus(200, "OK");
          Infof("xweb to xboard uri {} map uri {}", req.uri, r.first);
          redirectRequestToXboard(host, port, req, resp);
          if (req.method == "POST" && String::Contain(req.uri, "/task")) {
            string paramStr = req.getBody().toString();
            CJsonObject paramObj(paramStr);
            int iStatus = 0;
            if (paramObj.Get(XwebLabel::STATUS, iStatus)) {
              string res_Id = "";
              paramObj.Get(XwebLabel::RESOURCE_ID, res_Id);
              string descStr = iStatus ? "启动数据抓包 " : "关闭数据抓包 ";
              string respStr = resp.getBody().toString();
              CJsonObject respObj(respStr);
              string errorCode;
              respObj.Get("error_code", errorCode);
              string resultStr = errorCode.compare("00") == 0 ? "成功" : "失败";
              OpLog::Instance()->WriteOpLog("admin", "设备管理->设备",
                                            "更改设备参数", getClientIp(con),
                                            descStr + res_Id, resultStr, "");
            }
          }

          if (req.method == "POST" && String::Contain(req.uri, "/strategy")) {
            string paramStr = req.getBody().toString();
            CJsonObject paramObj(paramStr);
            string descStr = "";
            string typeStr = "";
            string nameStr = "";
            paramObj.Get(XwebLabel::NAME, nameStr);
            if (nameStr.length() == 0) {
              CJsonObject obj, names_array;
              obj.Parse(req.getBody().toString());
              names_array = obj["names"];
              int array_size = names_array.GetArraySize();
              for (int i = 0; i < array_size; i++) {
                nameStr += names_array(i);
                if (i < array_size - 1) {
                  nameStr += ";";
                }
              }
            }
            string respStr = resp.getBody().toString();
            CJsonObject respObj(respStr);
            string errorCode;
            respObj.Get("error_code", errorCode);
            string resultStr = errorCode.compare("00") == 0 ? "成功" : "失败";
            if (String::Contain(req.uri, "/add")) {
              descStr = "新增策略 ";
              typeStr = "新增";
            } else if (String::Contain(req.uri, "/update")) {
              descStr = "修改策略 ";
              typeStr = "修改";
            } else if (String::Contain(req.uri, "/delete")) {
              descStr = "删除策略 ";
              typeStr = "删除";
            } else if (String::Contain(req.uri, "/enable")) {
              bool enable;
              paramObj.Get("enable", enable);
              if (enable) {
                descStr = "启用策略 ";
                typeStr = "启用";
              } else {
                descStr = "停用策略 ";
                typeStr = "停用";
              }
            } else if (String::Contain(req.uri, "/run")) {
              descStr = "执行策略 ";
              typeStr = "执行";
            }
            if (descStr.length() > 0) {
              OpLog::Instance()->WriteOpLog("admin", "工程配置->联动策略",
                                            typeStr, getClientIp(con),
                                            descStr + nameStr, resultStr, "");
            }
          }

          if (req.method == "POST" && String::Contain(req.uri, "/driver")) {
            string paramStr = req.getBody().toString();
            CJsonObject paramObj(paramStr);
            string typeStr = "";
            string contentStr = "";

            string respStr = resp.getBody().toString();
            CJsonObject respObj(respStr);
            string errorCode;
            respObj.Get("error_code", errorCode);
            string resultStr = errorCode.compare("00") == 0 ? "成功" : "失败";
            if (String::Contain(req.uri, "/setting")) {
              typeStr = "设置参数";
              paramObj.Get(XwebLabel::BOARD_TYPE, contentStr);
              if (typeStr.length() > 0) {
                OpLog::Instance()->WriteOpLog(
                    "admin", "工程配置->驱动管理->驱动调试", typeStr,
                    getClientIp(con), contentStr, resultStr, "");
              }
            }
          }

          if (req.method == "POST" && String::Contain(req.uri, "/xtsdb")) {
            string respStr = resp.getBody().toString();
            CJsonObject respObj(respStr);
            string errorCode;
            respObj.Get("error_code", errorCode);
            string resultStr = errorCode.compare("00") == 0 ? "成功" : "失败";
            string typeStr = "存储配置";
            OpLog::Instance()->WriteOpLog("admin", "工程配置->存储配置",
                                          typeStr, getClientIp(con), "设置",
                                          resultStr, "");
          }
          con.sendResponse();
          return;
        }
      }

      if (m_mapRedirect.find(req.uri) != m_mapRedirect.end()) {
        resp.setStatus(302);
        resp.headers["Location"] = m_mapRedirect[req.uri];
        con.sendResponse();
        return;
      }
      // 此处根据 req.uri 进行路由
      if (req.method != "GET") {
        resp.setNotFound();
        con.sendResponse();
        return;
      }

      auto it = m_mapRouter.begin();
      for (; it != m_mapRouter.end(); it++) {
        if (!IsRoutePrefixMatch(req.uri, it->first)) {
          continue;
        }

        //查询是否是文件请求
        string filename;
        string fpath;
        filename = req.uri.substr(it->first.length());
        fpath = it->second + "/" + filename;
        if (filename == "") {
          fpath = it->second;
        }
        if (!File::Exist(fpath)) {
          continue;
        }
        if (!IsSafeStaticFilePath(it->second, fpath)) {
          resp.setNotFound();
          con.sendResponse();
          return;
        }
        // todo在此校验黑名单
        auto vec = String::Split(fpath, ".");
        if (!vec.empty() && vec.back() == "js") {
          resp.headers["Content-Type"] = "application/javascript";
        }
        if (it->first == "/PacketCapture/" || it->first == "/xboardError") {
          resp.headers["Cache-Control"] = "no-store";
        } else {
          resp.headers["Cache-Control"] = "max-age=604800";
        }
        // 在执行resp.clear()之后，此处可直接使用con.sendFile
        con.sendFile(fpath);
        if (req.version == "HTTP/1.0") {
          con->close();
        }
        return;
      }

      // 没找到匹配项的情况下返回404
      resp.setNotFound();
      con.sendResponse();
    } catch (const std::exception &e) {
      Errorf("OnDefault:url=%s ,ErrorMsg:%s", req.uri.c_str(), e.what());
      resp.setStatus(500, "Internal server error");
      con.sendResponse();
      if (con.getRequest().version == "HTTP/1.0") {
        con->close();
      }
    }
  });
}
