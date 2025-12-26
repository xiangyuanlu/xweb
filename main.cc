#include <cmdline/cmdline.h>
#include <glog/logging.h>
#include <handy/handy.h>
// #include <handy/logging.h>

#include <fstream>
#include <iostream>
#include <thread>
#include <unordered_map>

#include "auth/auth_manager.h"
#include "cmdb/cmdb_manager.h"
#include "com_io/com_io_manage.h"
#include "common/file.h"
#include "common/json_config.h"
#include "common/log.h"
#include "common/system.h"
#include "configuration/default_config.h"
#include "passthrough/passthrough.h"
#include "pkg/xbox/io_passthrough/inc/common/io_passthrough.h"
#include "template/loadManage.h"
#include "upgrade/config_upgrade.h"
#include "version.h"
#include "xweb_server.h"
using namespace std;
using namespace xbrother;

int g_argc = 0;
char **g_argv;
bool initLog(const unordered_map<string, string> &params) {
  string log_path("/tmp");
  // DEBUG=0,INFO=1,WARNING=2,ERROR=3,FATAL=4,
  // 默认开启所有级别LOG，运行中由配置文件设置级别
  Log::logLevel level = Log::logLevel::DEBUG;
  bool b_console = false;
  int log_size = 1;    // 2MB
  int file_count = 2;  // 2个LOG
  int flush_ttl = 10;  // 10s刷一次
  if (params.find("dir") != params.end()) {
    log_path = params.at("dir");
  }
  if (params.find("level") != params.end()) {
    int i = atoi(params.at("level").c_str());
    if (i >= 0 && i <= 4) level = (Log::logLevel)i;
  }
  if (params.find("stderr") != params.end()) {
    if (params.at("stderr") == "true") b_console = true;
  }
  if (params.find("size") != params.end()) {
    log_size = atoi(params.at("size").c_str());
    if (log_size <= 0) log_size = 1;
  }
  if (params.find("count") != params.end()) {
    file_count = atoi(params.at("count").c_str());
    if (file_count < 1) file_count = 2;
  }
  if (params.find("ttl") != params.end()) {
    flush_ttl = atoi(params.at("ttl").c_str());
    if (flush_ttl < 1) flush_ttl = 5;
  }

  Log::getLog().installLog(log_path, level, b_console, log_size, file_count,
                           flush_ttl, "xweb");
  Infof("log init");
  return true;
}

void initConfigDir(const unordered_map<string, string> &umapGlobalCfg) {
  auto iter = umapGlobalCfg.begin();
  for (; iter != umapGlobalCfg.end(); iter++) {
    string key = iter->first;
    if (String::StartWith(key, "dir")) {
      Dir::Create(iter->second);
    }
  }
}
void signalHandler(int signo) {
  if (signo == SIGUSR1) {
    google::ShutdownGoogleLogging();

    cmdline::parser p;
    p.add<string>("cfg", 'f', "config file path", false,
                  "config/global/config.json");
    p.add("version", 'v', "show version");
    p.parse_check(g_argc, g_argv);

    unordered_map<string, string> params;
    JsonConfig *cfg = JsonConfig::Inst();
    cfg->SetPath(p.get<string>("cfg"));
    //初始化日志
    cfg->GetModule("logger", params);

    auto vs = String::Split(g_argv[0], "/");
    params["module"] = vs[vs.size() - 1];
    initLog(params);
    google::InitGoogleLogging(g_argv[0]);
  }
}

int main(int argc, char **argv) {
  g_argc = argc;
  g_argv = new char *[argc];
  for (int i = 0; i < argc; i++) {
    g_argv[i] = new char[strlen(argv[i]) + 1];
    memset(g_argv[i], 0, strlen(argv[i]) + 1);
    memcpy(g_argv[i], argv[i], strlen(argv[i]));
  }

  cmdline::parser p;
  p.add<string>("cfg", 'f', "config file path", false,
                "config/global/config.json");
  p.add("version", 'v', "show version");

  p.parse_check(argc, argv);
  if (p.exist("version")) {
    cout << xweb::version << endl;
    return 0;
  }

  unordered_map<string, string> params;
  JsonConfig *cfg = JsonConfig::Inst();

  cfg->SetPath(p.get<string>("cfg"));
  //初始化日志
  cfg->GetModule("logger", params);

  auto vs = String::Split(argv[0], "/");
  params["module"] = vs[vs.size() - 1];
  initLog(params);
  google::InitGoogleLogging(argv[0]);

  unordered_map<string, string> globalCfg;
  cfg->GetModule("global", globalCfg);
  initConfigDir(globalCfg);

  unordered_map<string, string> svrCfg;
  cfg->GetModule("server", svrCfg);

  unordered_map<string, string> cmdbCfg;
  cfg->GetModule("xcmdb", cmdbCfg);

  // 初始化操作日志
  OpLog::Instance()->Init(globalCfg.at("file_oplog"));
  OpLog::Instance()->WriteOpLog("root", "system", "启动", "127.0.0.1",
                                "系统启动", "成功", "xweb");

  // 初始化驱动模板路径
  loadManage::setTemplateDir(globalCfg["dir_drivers"], 5);

  // 初始化CMDB
  CmdbManager::Instance()->InitDb(globalCfg["dir_cmdb"]);
  CmdbManager::Instance()->SetXboardAddr(globalCfg["addr_xboard"]);
  CmdbManager::Instance()->SetXnorthAddr(globalCfg["addr_xnorth"]);

  //检查配置文件
  if (File::CheckNullOrEmpty(globalCfg["file_com_io"])) {
    File::Write(globalCfg["file_com_io"], ComIoSelect);
  }
  if (File::CheckNullOrEmpty(globalCfg["file_passthrough"])) {
    File::Write(globalCfg["file_passthrough"], ConfigPassthrough);
  }
  if (File::CheckNullOrEmpty(globalCfg["file_io_passthrough"])) {
    File::Write(globalCfg["file_io_passthrough"], ConfigIOPassthrough);
  }

  if (File::CheckNullOrEmpty("/xbrother/app/xtemplate/sync_time.sh")) {
    File::Write("/xbrother/app/xtemplate/sync_time.sh", SyncTime);
  }

  //初始化端口透传
  string path;
  if (JsonConfig::Inst()->GetValue("global", "file_passthrough", path)) {
    PassThrough::Inst()->SetConfigPath(path);
    PassThrough::Inst()->Init();
  }

  //初始化IO透传
  {
    using namespace xbrother::xboard;
    if (JsonConfig::Inst()->GetValue("global", "file_io_passthrough", path)) {
      IOPassthrough::Inst()->SetConfigPath(path);
      IOPassthrough::Inst()->Init();
    }
  }

  //尝试升级旧版协议文件
  upgrade::configUi2AlpUpgrade(globalCfg["dir_xtemplate"]);
  CmdbManager::Instance()->UpgradeProtocolFiles(globalCfg["dir_protocol"],
                                                globalCfg["file_config_ui"]);
  //初始化protocols.json 索引文件
  CmdbManager::Instance()->InitProtocolsJsonFile(globalCfg["dir_protocol"],
                                                 globalCfg["file_protocols"]);

  upgrade::SchemaUpgrade(globalCfg["dir_xtemplate"] + "/schema.json");

  // Com AI 初始化
  ComIoManager::GetInstance()->Bind(globalCfg["file_com_io"]);

  AuthManager::Instance()->Init(globalCfg["file_auth"]);

  // 静态路由开机初始化
  // only for RBC02 and RBC02-PRO , other in system startup
  setRouteOnStartUp();

  MultiBase base(15);

  int xwebPort = 80;
  int xcmdbPort = 6500;
  if (svrCfg.find("port") != svrCfg.end()) {
    xwebPort = atoi(svrCfg["port"].c_str());
  }
  if (cmdbCfg.find("port") != cmdbCfg.end()) {
    xcmdbPort = atoi(cmdbCfg["port"].c_str());
  }

  XWebServer xwebServer(&base);
  xwebServer.ServerBind("", xwebPort);

  XWebServer xcmdbServer(&base);
  xcmdbServer.ServerBind("127.0.0.1", xcmdbPort);

  std::string strCmd = "ps -ef | grep crond | awk '{print $2}' | xargs kill -9";
  Shell::ExecCmdWithoutResult(strCmd);
  strCmd = "systemctl restart crond";
  Shell::ExecCmdWithoutResult(strCmd);

  System::SetSystemFile();

  Signal::signal(SIGTERM, [&] {
    Infof("recved signal exit");
    OpLog::Instance()->WriteOpLog("root", "system", "停止", "127.0.0.1",
                                  "系统停止", "成功", "xweb");
    base.exit();
  });
  signal(SIGUSR1, signalHandler);

  base.loop();

  return 0;
}
