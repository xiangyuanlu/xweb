#include <handy/handy.h>
#include <stdlib.h>

#include <algorithm>
#include <iostream>
#include <thread>
#include <vector>
#include <string>
#include <dirent.h>
#include <sys/stat.h>
#include <ctime>
#include <mutex>
#include <cstring>
#include <fstream>
#include <iostream>

#include "aes_encrypt_decrypt.h"
#include "auth/auth_manager.h"
#include "cmdb/cmdb_manager.h"
#include "com_io/com_io_manage.h"
#include "default_config.h"
#include "eeprom/eeprom.h"
#include "network/net_manage.h"
#include "oplog/op_log_manage.h"
#include "passthrough/passthrough.h"
#include "pkg/xbox/io_passthrough/inc/common/io_passthrough.h"
#include "nlohmann/json.hpp"

using namespace handy;

static std::mutex g_backupStatusMtx;
static std::string g_backupStatus;

static void installSyswatchCronJob() {
  Shell::ExecCmdWithoutResult("/bin/touch /xbrother/app/xtemplate/crond/root");
  Shell::ExecCmdWithoutResult("sed -i '/check_syswatch.sh/d' /xbrother/app/xtemplate/crond/root");
  Shell::ExecCmdWithoutResult(
      "echo '0,15,30,45 * * * * /bin/sh /xbrother/app/check_syswatch.sh' >> "
      "/xbrother/app/xtemplate/crond/root");
}

static void reloadRootCrontabForPro() {
  if (System::GetMachineType() == "RBC02-PRO") {
    Shell::ExecCmdWithoutResult("crontab -u root /xbrother/app/xtemplate/crond/root");
  }
}
void snHandler(const handy::HttpConnPtr &con) {
  CJsonObject respObj, contentObj;
  respObj.AddEmptySubObject(XwebLabel::DATA);
  string sn;
#ifdef DISABLE_SN
  sn = "";
  respObj[XwebLabel::DATA].Set(XwebLabel::STATUS, 1);
#else
  if (GetSN(sn) != 0) {
    sn = "";
    Errorf("get Sn fail");
  }
  respObj[XwebLabel::DATA].Set(XwebLabel::SN, sn);

  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  if (sn.size() == 0) {
    Errorf("sn is empty");
  } else {
    //----------------------------------------restore
    // license----------------------------------------
    string s_tempkeyname = globalCfg["dir_license"] + "/" + sn;
    string s_fix = ".key";
    string s_fix_bk = ".key-bk";
    char c_key_path[200] = {0};
    char c_key_path_bk[200] = {0};
    memcpy(c_key_path, s_tempkeyname.c_str(), s_tempkeyname.size());
    memcpy(c_key_path + strlen(c_key_path), s_fix.c_str(), s_fix.size());
    memcpy(c_key_path_bk, s_tempkeyname.c_str(), s_tempkeyname.size());
    memcpy(c_key_path_bk + strlen(c_key_path_bk), s_fix_bk.c_str(), s_fix_bk.size());
    string s_key = c_key_path;
    string s_key_bk = c_key_path_bk;
    //----------------------------------------------------------------------------------------------
    if (!File::Exist(s_key) || File::Size(s_key) == 0) {
      Errorf("s_key_bk: %s", s_key_bk.c_str());
      if (File::Exist(s_key_bk)) {
        Shell::ExecCmdWithoutResult("cp " + s_key_bk + " " + s_key);
        Shell::ExecSyncCmdWithoutResult(s_key);
        Errorf("restore license:%s.key", sn.c_str());
      } else {
        Errorf("license %s.key-bk not exist", sn.c_str());
      }
    }
  }

  bool authed = CheckAuth(globalCfg["dir_license"]);
  respObj[XwebLabel::DATA].Set(XwebLabel::STATUS, authed);
#endif
  respObj.SetSucceed();
  con.getResponse().body = Slice(respObj.ToString());
}

void licenseUploadHandler(const handy::HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();
  CJsonObject respObj;

  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);

  if (req.method == "POST") {  // 处理文件上传
    auto contentType = req.getHeader("content-type");
    string::size_type idx = contentType.find("boundary=");
    string boundary = contentType.substr((int)idx + strlen("boundary="));

    MultiPartParser multiPartParser(boundary);
    multiPartParser.Bind(req.getBody().toString());
    string tempkeyname = "";
    for (int i = 0; i < multiPartParser.PartCount(); i++) {
      PartParser *parser = multiPartParser.GetPartParser(i);
      File::Write(globalCfg["dir_license"] + "/" + parser->FileName(), parser->Content());
      if (parser->FileName().size() > 0) {
        tempkeyname = parser->FileName();
      }
    }
    string key_path = globalCfg["dir_license"] + "/" + tempkeyname;
    Shell::ExecSyncCmdWithoutResult(key_path);
    string key_bk_path = key_path + "-bk";
    Shell::ExecCmdWithoutResult("cp " + key_path + " " + key_bk_path);
    Shell::ExecSyncCmdWithoutResult(key_bk_path);
    if (File::Size(key_path) == 0 || !File::Exist(key_path)) {
      Errorf("license upload fail size:%d, %s", File::Size(key_path), key_path.c_str());
      respObj.SetFail();
      con.getResponse().body = Slice(respObj.ToString());
      OpLog::Instance()->WriteOpLog("admin", "系统配置", "更新", getClientIp(con), "上传授权文件", "失败", "");

      return;
    }
  }

  respObj.SetSucceed();
  con.getResponse().body = Slice(respObj.ToString());
  OpLog::Instance()->WriteOpLog("admin", "系统配置", "更新", getClientIp(con), "上传授权文件", "成功", "");
}

void loginHandler(const handy::HttpConnPtr &con) {
  string text = con.getRequest().getBody().toString();
  if (text.empty()) return;
  string content;
  CJsonObject respObj;
  CJsonObject reqTextParser(text);
  if (!reqTextParser.Get("text", content)) {
    Errorf("loginHandler, not found text");
    setResponse(con, HTTP_BAD_REQUEST, "text null");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());

    OpLog::Instance()->WriteOpLog("admin", "系统配置", "登录", getClientIp(con), "系统登录失败: 用户名为空", "失败",
                                  "");
    return;
  }

  std::string strAesSrc, strAesDest;
  encrypt_decrypt_util::AESEncryptDecrypt aes;
  aes.BaseDataDecode(content, strAesSrc);
  aes.DecryptData(strAesSrc, strAesDest);

  // CJsonObject respObj;
  CJsonObject reqContentParser(strAesDest);
  string account;
  if (!reqContentParser.Get("account", account)) {
    Errorf("loginHandler, not found account");
    setResponse(con, HTTP_BAD_REQUEST, "account null");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());

    OpLog::Instance()->WriteOpLog("admin", "系统配置", "登录", getClientIp(con), "系统登录失败: 用户名为空", "失败",
                                  "");
    return;
  }

  string password;
  if (!reqContentParser.Get("password", password)) {
    Errorf("loginHandler, not found password");
    setResponse(con, HTTP_BAD_REQUEST, "password null");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    OpLog::Instance()->WriteOpLog("admin", "系统配置", "登录", getClientIp(con), "系统登录失败: 密码为空", "失败", "");
    return;
  }

  auto auth = AuthManager::Instance();
  string session;
  bool err = auth->Login(getClientIp(con), account, password, session);
  if (!err) {
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    OpLog::Instance()->WriteOpLog("admin", "系统配置", "登录", getClientIp(con), "系统登录失败", "失败", "");
    return;
  }

  respObj.AddEmptySubObject(XwebLabel::DATA);
  respObj[XwebLabel::DATA].Set(XwebLabel::ID, 1);
  respObj[XwebLabel::DATA].Set(XwebLabel::STATUS, "10");
  respObj[XwebLabel::DATA].Set(XwebLabel::NAME, "系统管理员");
  respObj[XwebLabel::DATA].Set(XwebLabel::ACCOUNT, "admin");
  respObj[XwebLabel::DATA].Set(XwebLabel::SESSION, session);

  respObj.SetSucceed();
  con.getResponse().body = Slice(respObj.ToString());

  OpLog::Instance()->WriteOpLog("admin", "系统配置", "登录", getClientIp(con), "系统登录", "成功", "");
}

void logoutHandler(const handy::HttpConnPtr &con) {
  string content = con.getRequest().getBody().toString();
  CJsonObject reqContentParser(content);
  CJsonObject respObj;
  string session;
  if (!reqContentParser.Get(XwebLabel::SESSION, session)) {
    Errorf("logoutHandler not found session");
    setResponse(con, HTTP_BAD_REQUEST, "session null");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());

    OpLog::Instance()->WriteOpLog("admin", "系统配置", "注销", getClientIp(con), "用户注销失败: 错误会话", "失败", "");
    return;
  }

  respObj.SetSucceed();
  con.getResponse().body = Slice(respObj.ToString());

  OpLog::Instance()->WriteOpLog("admin", "系统配置", "注销", getClientIp(con), "用户注销成功", "成功", "");
}

void changePasswordHandler(const handy::HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  string content = req.getBody().toString();
  CJsonObject reqContentParser(content);
  CJsonObject respObj;

  string oldPassword;
  string newPassword;
  reqContentParser.Get("old_password", oldPassword);
  reqContentParser.Get("new_password", newPassword);

  auto auth = AuthManager::Instance();
  bool err = auth->ChangePassword(req.headers["cookie"], oldPassword, newPassword);
  if (!err) {
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    OpLog::Instance()->WriteOpLog("admin", "系统配置", "修改", getClientIp(con), "修改密码失败", "失败", "");
    return;
  }

  respObj.SetSucceed();
  con.getResponse().body = Slice(respObj.ToString());
  OpLog::Instance()->WriteOpLog("admin", "系统配置", "修改", getClientIp(con), "修改密码成功", "成功", "");
}

void whiteListHandler(const handy::HttpConnPtr &con) {
  string content = con.getRequest().getBody().toString();
  CJsonObject respObj;
  CJsonObject reqContentParser(content);

  string ipWhite;
  if (!reqContentParser.Get("ip", ipWhite)) {
    Errorf("whiteListHandler, not found ip");
    setResponse(con, HTTP_BAD_REQUEST, "ip null");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  respObj.SetSucceed();
  con.getResponse().body = Slice(respObj.ToString());
}

void sysVersionInfoHandler(const handy::HttpConnPtr &con) {
  HttpRequest req = con.getRequest();
  CJsonObject respObj, tempObject;
  respObj.AddEmptySubArray("modules");

  string xwebVersion = getXwebVersion();
  respObj.Set("version", xwebVersion);

  string xconfigVersion = getXconfigVersion();
  tempObject.Set("module", "xconfig");
  tempObject.Set("version", xconfigVersion);
  respObj["modules"].Add(tempObject);

  string xboardVersion = getXboardVersion();
  tempObject.Clear();
  tempObject.Set("module", "xboard");
  tempObject.Set("version", xconfigVersion);
  respObj["modules"].Add(tempObject);

  string xnorthVersion = getXnorthVersion();
  tempObject.Clear();
  tempObject.Set("module", "xboard");
  tempObject.Set("version", xconfigVersion);
  respObj["modules"].Add(tempObject);

  S_UpgradeLog upgradeLog;
  getUpgradeLogInfo(upgradeLog);
  tempObject.Clear();
  tempObject.Set("time", upgradeLog.time);
  tempObject.Set("from", upgradeLog.from_version);
  tempObject.Set("to", upgradeLog.to_version);

  respObj.SetSucceedWithData("upgrade_log", tempObject);
  con.getResponse().body = Slice(respObj.ToString());
}

//升级文件上传，分包上传
void recvUpgradeFileHandler(const handy::HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();

  //检查系统是否有足够内存
  string res;
  if (System::GetMachineType() == "RBC02-PRO" || System::GetMachineType() == "FSU-AGO1" || System::GetMachineType() == "RBC02-PHX-CN"
       || System::GetMachineType() == "FAU-C3000-CN") {
    Shell::ExecCmdWithResultOriginal("free | grep Mem | awk '{print $4}'", res);
  } else {
    Shell::ExecCmdWithResultOriginal("free | grep buffers/cache | awk '{print $4}'", res);
  }

  int iRes = atoi(res.c_str());
  if (iRes < 10240) {
    CJsonObject respObj;
    respObj.Add("error_code", "-98");
    respObj.Add("error_msg", "系统内存不足");
    resp.body = Slice(respObj.ToString());
    return;
  }

  if (req.method == "POST") {  // 处理文件上传
    auto contentType = req.getHeader("content-type");
    string::size_type idx = contentType.find("boundary=");
    string boundary = contentType.substr((int)idx + strlen("boundary="));

    MultiPartParser multiPartParser(boundary);
    multiPartParser.Bind(req.getBody().toString());
    string file_name, file_index;
    for (int i = 0; i < multiPartParser.PartCount(); i++) {
      PartParser *parser = multiPartParser.GetPartParser(i);
      if (parser->GetPartType() == Part_Index) {
        Infof("part %d type:index", i);
        file_index = parser->Content();
        if (file_index == "0") {
          float f_available = System::AvailableStorage("home", "M");
          Infof("%s available space: %f", __FUNCTION__, f_available);
          if (f_available <= 60) {
            CJsonObject respObj;
            respObj.Add("error_code", "-99");
            respObj.Add("error_msg", "No enough space");
            resp.body = Slice(respObj.ToString());
            Shell::ExecCmdWithoutResult("rm -rf /xbrother/app/upgrade.tgz*");
            return;
          }
          Infof("its first package, remove unused upgrade.tgz*");
          Shell::ExecCmdWithoutResult("rm -rf /xbrother/app/upgrade.tgz*");
        }
      } else if (parser->GetPartType() == Part_Filename) {
        Infof("part %d type:filename", i);
        file_name = parser->Content();
      } else if (parser->GetPartType() == Part_File) {
        Infof("part %d type:file", i);
        file_name += "-" + file_index;
        File::Write("/xbrother/app/" + file_name, parser->Content());
        Errorf("recv file part:%s", file_index.c_str());
        Shell::ExecSyncCmdWithoutResult("/xbrother/app/" + file_name);
      } else if (parser->GetPartType() == Part_End) {
        Infof("part %d type:end", i);
        File::Merge("/xbrother/app/", "upgrade.tgz");
      } else {
        Errorf("part_type: error %d, rm -rf /xbrother/app/upgrade.tgz-*", parser->GetPartType());
        Shell::ExecCmdWithoutResult("rm -rf /xbrother/app/upgrade.tgz-*");
      }
    }
  }

  CJsonObject respObj;
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}

//执行升级过程
void upgradeHandler(const handy::HttpConnPtr &con) {
  CJsonObject respObj;
  HttpResponse &resp = con.getResponse();

  Infof("upgradeHandler start");
  //先检查是否需要合并
  if (!File::Exist("/xbrother/app/upgrade.tgz")) {
    File::Merge("/xbrother/app/", "upgrade.tgz");
  }

  if (!File::Exist("/xbrother/app/upgrade.tgz") || !File::Exist("/xbrother/app/install.sh")) {
    Errorf("upgrade.tgz or install.sh not exist");
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    OpLog::Instance()->WriteOpLog("admin", "系统配置", "系统升级", getClientIp(con), "升级", "失败", "");
    return;
  }

  //判断升级包是否合法
  Shell::ExecCmdWithoutResult("mkdir /xbrother/upgrade/");
  Infof("%s check upgrade file", __FUNCTION__);
  Shell::ExecCmdWithoutResult("tar -xzf /xbrother/app/upgrade.tgz -C /xbrother/upgrade/");
  if (!File::Exist("/xbrother/upgrade/xweb/xweb") || !File::Exist("/xbrother/upgrade/xboard.v2/bin/xboard.v2") ||
      !File::Exist("/xbrother/upgrade/syswatch/syswatch") || !File::Exist("/xbrother/app/upgrade.sh")) {
    Errorf("%s Update package error");
    CJsonObject respObj;
    respObj.Add("error_code", "-99");
    respObj.Add("error_msg", "Update package error");
    resp.body = Slice(respObj.ToString());
    Shell::ExecCmdWithoutResult("rm -rf /xbrother/upgrade");
    Shell::ExecCmdWithoutResult("rm /xbrother/app/upgrade.tgz");

    OpLog::Instance()->WriteOpLog("admin", "系统配置", "系统升级", getClientIp(con), "升级", "失败", "");
    return;
  }

  OpLog::Instance()->WriteOpLog("admin", "系统配置", "系统升级", getClientIp(con), "升级", "成功", "");

  Shell::ExecCmdWithoutResult("rm -rf /xbrother/upgrade");

  Shell::ExecCmdWithoutResult("cp -r /xbrother/app/xtemplate /xbrother/app/xtemplate-bk");
  Shell::ExecCmdWithoutResult("rm -rf /xbrother/app/xtemplate-bk/plugins");
  Shell::ExecCmdWithoutResult("rm -f /xbrother/app/xtemplate-bk/schema.json");
  Shell::ExecCmdWithoutResult("cp /xbrother/data/oplog.db /xbrother/app/xtemplate-bk");
  Errorf("%s start upgrade", __FUNCTION__);
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());

  //等待超时再重启
  auto rebootHandler = [&]() {
    Infof("start reboot");
    Time::msleep(5000);  // 等待5000ms，足够回复resp给网页的时间
    Shell::ExecCmdWithoutResult("sh /xbrother/app/upgrade.sh ");
  };
  std::thread rebootThread(rebootHandler);
  rebootThread.detach();
}

void backupExportHandler(const handy::HttpConnPtr &con) {
  Infof(__FUNCTION__);
  HttpRequest &req = con.getRequest();
  std::string backupname = req.getArg("backupname");
  HttpResponse &resp = con.getResponse();
  string strDateTime = Time::GetSystemTime();
  string strTemp = String::Strip(String::Strip(strDateTime, "-"), ":");
  string strExpDate = String::Strip(strTemp, " ");

  resp.clear();
  resp.headers["Content-Type"] = "application/octet-stream";
  if (!backupname.empty()) {
    resp.headers["Content-Disposition"] = "attachment; filename=" + backupname;
  } else {
    resp.headers["Content-Disposition"] = "attachment; filename=backup_" + strExpDate + ".tgz";
  }
  resp.setStatus(200, "OK");
   if (!backupname.empty()) {
    con.sendFile("/opt/data/backup/" + backupname);
  } else {
    //不备份plugins目录，避免还原后使用的是旧的so
    Shell::ExecCmdWithoutResult("cp /xbrother/data/oplog.db /xbrother/app/xtemplate");
    Shell::ExecCmdWithoutResult("mkdir /xbrother/app/xtemplate/north_plugin");
    Shell::ExecCmdWithoutResult("cp -f /xbrother/app/xboard.v2/libs/*northor.so /xbrother/app/xtemplate/north_plugin");
    Shell::ExecCmdWithoutResult("rm -f /xbrother/app/xtemplate/north_plugin/libmqtt_northor.so");
    Shell::ExecCmdWithoutResult(
      "if [ -f /etc/init.d/S51setroute ] ; then cp /etc/init.d/S51setroute /xbrother/app/xtemplate; fi");
    Shell::ExecCmdWithoutResult("cd  /xbrother/app/xtemplate && tar -zcvf backup_" + strExpDate + ".tgz" +
                              " --exclude=./plugins --exclude=agents.json --exclude=backup_" + strExpDate + ".tgz" +
                              " ./");
    con.sendFile("/xbrother/app/xtemplate/backup_" + strExpDate + ".tgz");
    Shell::ExecCmdWithoutResult("rm -rf /xbrother/app/xtemplate/backup_" + strExpDate +
                              ".tgz /xbrother/app/xtemplate/oplog.db");

    Shell::ExecCmdWithoutResult("rm -rf /xbrother/app/xtemplate/north_plugin");
  }
  OpLog::Instance()->WriteOpLog("admin", "系统配置", "备份还原", getClientIp(con), "备份导出", "成功", "");
}

struct BackupFile {
    std::string filename;
    std::string creation_time;
};

int createDir(const char *new_path, int perms)
{
	char *saved_path, *cp;
	int saved_ch;
	struct stat st;
	int rc;

	cp = saved_path = strdup(new_path);
	while (*cp && *cp == '/') ++cp;

	while (1) {
		while (*cp && *cp != '/') ++cp;
		if ((saved_ch = *cp) != 0)
			*cp = 0;

		// TOCTOU stat/access-mkdir 修复
		if ( -1 == (rc = mkdir(saved_path, perms)) && errno != EEXIST ) {
			break;
		}

		if (saved_ch != 0)
			*cp = saved_ch;

		while (*cp && *cp == '/') ++cp;
		if (*cp == 0)
			break;
	}

	free(saved_path);
	return rc;
}

std::vector<BackupFile> get_backup_files(const std::string& path) {
    std::vector<BackupFile> backup_files;
    if (access(path.c_str(), F_OK) != 0) {
      if (createDir(path.c_str(), 0755) != 0) {
        Errorf("% fail to create backup path {}", __FUNCTION__, path);
        return backup_files;
      }
    }
    DIR* dir = opendir(path.c_str());
    
    if (!dir) {
        Errorf("%s backup file error", __FUNCTION__);
        return backup_files;
    }

    dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        // 跳过当前目录和上级目录
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) 
            continue;

        std::string filename = entry->d_name;
        
        // 检查文件名是否以"backup"开头并以".tgz"结尾
        if (filename.substr(filename.size() - 4) == ".tgz") {
            
            // 构建完整文件路径
            std::string full_path = path;
            if (full_path.back() != '/') full_path += '/';
            full_path += filename;

            // 获取文件状态信息
            struct stat file_stat;
            if (stat(full_path.c_str(), &file_stat) != 0) {
                perror("获取文件状态失败");
                continue;
            }

            // 转换时间戳为可读格式
            struct tm* timeinfo = localtime(&file_stat.st_mtime);
            char time_buf[80];
            strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", timeinfo);

            // 添加到结果列表
            backup_files.push_back({filename, time_buf});
        }
    }
    
    closedir(dir);
    return backup_files;
}

void backupListHandler(const handy::HttpConnPtr &con) {
  Infof(__FUNCTION__);
  HttpResponse &resp = con.getResponse();
  resp.headers["Content-Type"] = "application/json";
  CJsonObject respObj;
  respObj.AddEmptySubArray("data");

  //获取备份
  std::string backup_path = "/opt/data/backup";
  std::vector<BackupFile> backupList = get_backup_files(backup_path);
  int orderIndex = 0;
  for (auto &bak : backupList) {
    CJsonObject infObj;
    infObj.Set("order", orderIndex++);
    infObj.Set("backupname", bak.filename);
    infObj.Set("backuptime", bak.creation_time);
    respObj["data"].Add(infObj);
  }
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}

void backupDeleteHandler(const handy::HttpConnPtr &con) {
  Infof(__FUNCTION__);
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();
  CJsonObject respObj;
  std::string backupname = req.getArg("backupname");
  if (backupname.empty()) {
    respObj.SetFail(-1, "缺少备份包名");
    resp.body = Slice(respObj.ToString());
    return;
  }
  g_backupStatusMtx.lock();
  g_backupStatus = "delete";
  g_backupStatusMtx.unlock();

  std::string path = "/opt/data/backup/" + backupname;
  int ret = remove(path.c_str());
  Errorf("remove backup %s, ret %d, errno %d", path.c_str(), ret, errno);
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
  g_backupStatusMtx.lock();
  g_backupStatus = "";
  g_backupStatusMtx.unlock();
}

void backupRestoreHandler(const handy::HttpConnPtr &con) {
  Infof(__FUNCTION__);
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();
  CJsonObject respObj;
  std::string backupname = req.getArg("backupname");
  if (backupname.empty()) {
    respObj.SetFail(-1, "缺少备份包名");
    resp.body = Slice(respObj.ToString());
    return;
  }

  g_backupStatusMtx.lock();
  g_backupStatus = "restore";
  g_backupStatusMtx.unlock();

  CJsonObject backupNorthSchema, currNorthSchema;
  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  //因为当前系统中没有而在备份文件schema中被删除的北向
  vector<string> deletedNorths;
  if (backupNorthSchema.ParseFile("/tmp/backup/north_schema.json") &&
      currNorthSchema.ParseFile(globalCfg["file_north_schema"])) {
    std::string backupNorth, currNorth, backupVersion, currVersion;
    int currNorthCount = currNorthSchema["norths"].GetArraySize() - 1;

    for (int i = backupNorthSchema["norths"].GetArraySize() - 1; i >= 0; i--) {
      const CJsonObject &backupNorthObj = backupNorthSchema["norths"][i];
      if (backupNorthObj.Get("northName", backupNorth) && (backupNorth != "MqttNorth") &&
          backupNorthObj.Get("version", backupVersion)) {
        bool existSameNorth = false;
        //在已有的北向中检查该北向版本
        for (int j = currNorthCount; j >= 0; j--) {
          const CJsonObject &currNorthObj = currNorthSchema["norths"][j];
          if (currNorthObj.Get("northName", currNorth) && (currNorth == backupNorth) &&
              currNorthObj.Get("version", currVersion)) {
            existSameNorth = true;
            break;
          }
        }
        if (existSameNorth) {
          Warnf("current %s north version: %s, backup version: %s", backupNorth, currVersion, backupVersion);
          //当前系统也有该北向配置，只允许在版本相同时导入
          if (backupVersion != currVersion) {
            Shell::ExecCmdWithoutResult("rm -rf /tmp/backup");
            Shell::ExecCmdWithoutResult("rm -rf /xbrother/app/xtemplate/backup.tgz");
            std::string errorMsg =
                "已安装" + backupNorth + "北向版本" + currVersion + "与备份版本" + backupVersion + "冲突";
            respObj.SetFail(-98, errorMsg);
            resp.body = Slice(respObj.ToString());
            OpLog::Instance()->WriteOpLog("admin", "系统配置", "备份还原", getClientIp(con), "备份北向版本冲突", "失败",
                                          "");
            g_backupStatusMtx.lock();
            g_backupStatus = "";
            g_backupStatusMtx.unlock();
            return;
          }
        } else {
          //备份文件中有配置，但当前系统没有，删除schema配置
          backupNorthSchema["norths"].Delete(i);
          Warnf(
              "backup %s north not found in current platform, "
              "delete its schema",
              backupNorth);
          deletedNorths.emplace_back(backupNorth + backupVersion);
        }
      }
    }
  }

  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/xtemplate/schema.json  "
      "/xbrother/app/schema.json.bak");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/xtemplate/config_ui.json  "
      "/xbrother/app/config_ui.json.bak");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/xtemplate/config_ui.xml  "
      "/xbrother/app/config_ui.xml.bak");
  Shell::ExecCmdWithoutResult(
      "cp -f /home/xbrother/app/xtemplate/protocol/modbusTCP/alp-driver.json  "
      "/xbrother/app/modus-tcp-alp-driver.json.bak");
  Shell::ExecCmdWithoutResult(
      "cp -f /home/xbrother/app/xtemplate/protocol/snmp/alp-driver.json  "
      "/xbrother/app/snmp-alp-driver.json.bak");
  std::string backup = "tar -zxf /opt/data/backup/" + backupname + " -C /xbrother/app/xtemplate";
  Shell::ExecCmdWithoutResult(backup);
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/schema.json.bak  "
      "/xbrother/app/xtemplate/schema.json");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/config_ui.json.bak  "
      "/xbrother/app/xtemplate/config_ui.json");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/config_ui.xml.bak  "
      "/xbrother/app/xtemplate/config_ui.xml");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/modus-tcp-alp-driver.json.bak  "
      "/home/xbrother/app/xtemplate/protocol/modbusTCP/alp-driver.json");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/snmp-alp-driver.json.bak  "
      "/home/xbrother/app/xtemplate/protocol/snmp/alp-driver.json");
  //  xtemplate目录下 的 agents.json 和 plugins 不需要还原，对文件进行备份
  Shell::ExecCmdWithoutResult("mv /xbrother/app/xtemplate/oplog.db /xbrother/data/ ");
  Shell::ExecCmdWithoutResult(
      "if [ -f /xbrother/app/xtemplate/S51setroute ]; then mv /xbrother/app/xtemplate/S51setroute "
      "/etc/init.d/S51setroute;fi");

  respObj.Set("error_code", "00");
  string errMsg = "还原成功，系统即将重启，请稍后重新登录";
  if (!deletedNorths.empty()) {
    backupNorthSchema.SaveFile(globalCfg["file_north_schema"]);
    string temp = "已保留备份中的北向配置：";
    for (const string &deletedNorth : deletedNorths) {
      temp = temp + deletedNorth + " ";
    }
    errMsg = temp + "请重新导入插件再使用\n" + errMsg;
  }
  respObj.Set("error_msg", errMsg);

  resp.body = Slice(respObj.ToString());
  OpLog::Instance()->WriteOpLog("admin", "系统配置", "备份还原", getClientIp(con), "备份还原", "成功", "");
  //等待超时再重启
  auto rebootHandler = [&]() {
    Time::msleep(5000);  // 等待5000ms，足够回复resp给网页的时间
    Errorf("start reboot");
    Shell::ExecCmdWithoutResult("reboot");
  };
  std::thread rebootThread(rebootHandler);
  rebootThread.detach();
}

void backupBackupHandler(const handy::HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();
  CJsonObject respObj;
  std::string backupname = req.getArg("backupname");
  if (backupname.empty()) {
    respObj.SetFail(-1, "缺少备份包名");
    resp.body = Slice(respObj.ToString());
    return;
  }
  std::string backup_path = "/opt/data/backup";
  std::vector<BackupFile> backupList = get_backup_files(backup_path);
  if (backupList.size() >= 10) {
    respObj.SetFail(-1, "备份包已经到达10个");
    resp.body = Slice(respObj.ToString());
    return;
  }
  g_backupStatusMtx.lock();
  g_backupStatus = "backup";
  g_backupStatusMtx.unlock();

  Shell::ExecCmdWithoutResult("cp /xbrother/data/oplog.db /xbrother/app/xtemplate");
  Shell::ExecCmdWithoutResult(
      "if [ -f /etc/init.d/S51setroute ] ; then cp /etc/init.d/S51setroute /xbrother/app/xtemplate; fi");
  Shell::ExecCmdWithoutResult("cd  /xbrother/app/xtemplate && tar -zcvf " + backupname + ".tgz" +
                              " --exclude=./plugins --exclude=agents.json --exclude=" + backupname + ".tgz" +
                              " ./");
  if (access("/opt/data/backup", F_OK) != 0) {
    Shell::ExecCmdWithoutResult("mkdir -p /opt/data/backup");
  }
  Shell::ExecCmdWithoutResult("mv /xbrother/app/xtemplate/" + backupname + ".tgz" + " /opt/data/backup");           
  Shell::ExecCmdWithoutResult("rm -rf /xbrother/app/xtemplate/oplog.db");
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());

  g_backupStatusMtx.lock();
  g_backupStatus = "";
  g_backupStatusMtx.unlock();
}

void communicationShowHandler(const handy::HttpConnPtr &con) {
  Infof(__FUNCTION__);
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();
  CJsonObject respObj;
  string enable = req.getArg("enable");
  if (enable.empty()) {
    respObj.SetFail(-1, "缺少enable");
    resp.body = Slice(respObj.ToString());
    return;
  }
  JsonConfig::Inst()->SetModule("global", "show", enable == "true" ? "true" : "false");
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}

void communicationStatusHandler(const handy::HttpConnPtr &con) {
  HttpResponse &resp = con.getResponse();
  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  CJsonObject respObj;
  try
  {
     bool ret = globalCfg.at("show") == "true" ? true : false;
     respObj.Set("status", ret);
  }
  catch(...)
  {
     respObj.Set("status", false);
  }
  
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}

void GetLimitIntervalHandler(const handy::HttpConnPtr &con) {
  HttpResponse &resp = con.getResponse();
  CJsonObject respObj;
  CJsonObject schemaJson;
  std::string limitInterval = "50";
  try
  {
    unordered_map<string, string> globalCfg;
    JsonConfig::Inst()->GetModule("global", globalCfg);
    std::string schemaPath = globalCfg["dir_xtemplate"] + "/schema.json";
    //文件不存在或受损 加载默认配置
    if (!schemaJson.ParseFile(schemaPath)) {
      schemaJson.Parse(schemaDefault);
      std::string limitInt = schemaJson["base_info_schema"]["schema"]["properties"]["limit_interval"]["exclusiveMinimum"].ToString();
      limitInterval = std::to_string(std::stoi(limitInt) + 1);
    }
  }
  catch(...)
  {
    Errorf("parse schema error");
  }
  respObj.Set("limit_interval", limitInterval);
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}

void ResetLimitIntervalHandler(const handy::HttpConnPtr &con) {
  HttpResponse &resp = con.getResponse();
  HttpRequest &req = con.getRequest();
  CJsonObject respObj;
  try
  {
    string content = req.getBody().toString();
    nlohmann::json reqContentParser = nlohmann::json::parse(content);
    int miniValue = reqContentParser["limit_interval"];
    unordered_map<string, string> globalCfg;
    JsonConfig::Inst()->GetModule("global", globalCfg);
    std::string schemaPath = "/xbrother/app/xtemplate/schema.json";
    nlohmann::json schemaJson;
    std::ifstream file(schemaPath);
    if (file.is_open()) {
      file >> schemaJson;
      file.close();
      schemaJson["base_info_schema"]["schema"]["properties"]["limit_interval"]["exclusiveMinimum"] = miniValue - 1;
      schemaJson["base_info_schema"]["schema"]["properties"]["limit_interval"]["err:options"]["exclusiveMinimum"] = std::string("最小值为") + std::to_string(miniValue);
    } else {
      Errorf("fail to open schema json file");
    }

    std::ofstream outfile(schemaPath);
    if (outfile.is_open()) {
      outfile << schemaJson;
      outfile.close();
    } else {
      Errorf("fail to open schema json file");
    }
  } catch (const std::exception& exp) {
    Errorf("catch exception: %s", exp.what());
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    return;
  }
  
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}

void backupStatusHandler(const handy::HttpConnPtr &con) {
  HttpResponse &resp = con.getResponse();
  g_backupStatusMtx.lock();
  std::string status = g_backupStatus;
  g_backupStatusMtx.unlock();

  CJsonObject respObj;
  respObj.Set("data", status);
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}

void communicationResetHandler(const handy::HttpConnPtr &con) {
  HttpResponse &resp = con.getResponse();
  CJsonObject respObj;

  Shell::ExecCmdWithoutResult("rm -f /xbrother/data/log/metrics.json");
  Shell::ExecCmdWithoutResult("syswatch restart xboard.v2");

  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}

void backupImportHandler(const handy::HttpConnPtr &con) {
  Infof(__FUNCTION__);
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();

  if (req.method == "POST") {  // 处理文件上传
    auto contentType = req.getHeader("content-type");
    string::size_type idx = contentType.find("boundary=");
    string boundary = contentType.substr((int)idx + strlen("boundary="));
    auto contentDisposition = req.getHeader("content-Disposition");

    MultiPartParser multiPartParser(boundary);
    multiPartParser.Bind(req.getBody().toString());
    std::string backupUrl;
    if (System::GetMachineType() == "RBC02-PRO") {
      std::string backupName = req.getArg("filename");
      backupUrl = "/opt/data/backup/" + backupName;
      std::string backup_path = "/opt/data/backup";
      std::vector<BackupFile> backupList = get_backup_files(backup_path);
      auto it = std::find_if(backupList.begin(), backupList.end(), [backupName](const BackupFile & file){
        return file.filename == backupName;
      });
      if (it != backupList.end()) {
        CJsonObject respObj;
        respObj.SetFail();
        string errMsg = "已经有该备份包，不要再上传";
        respObj.Set("error_msg", errMsg);
        resp.body = Slice(respObj.ToString());
        return;
      }
      g_backupStatusMtx.lock();
      g_backupStatus = "backup";
      g_backupStatusMtx.unlock();
    }
    for (int i = 0; i < multiPartParser.PartCount(); i++) {
      PartParser *parser = multiPartParser.GetPartParser(i);
      if (parser->FileName() == "") {
        continue;
      }
      if (System::GetMachineType() == "RBC02-PRO") {
        File::Write(backupUrl, parser->Content());
      } else {
        File::Write("/xbrother/app/xtemplate/backup.tgz", parser->Content());
      }
    }
    if (System::GetMachineType() == "RBC02-PRO") {
      g_backupStatusMtx.lock();
      g_backupStatus = "";
      g_backupStatusMtx.unlock();
      CJsonObject respObj;
      respObj.Set("error_code", "00");
      string errMsg = "导入成功";
      respObj.Set("error_msg", errMsg);
      resp.body = Slice(respObj.ToString());
      return;
    }
  }

  //对上传的文件进行校验
  Shell::ExecCmdWithoutResult("mkdir -p /tmp/backup");
  Shell::ExecCmdWithoutResult("tar -zxf /xbrother/app/xtemplate/backup.tgz -C /tmp/backup");

  CJsonObject respObj;
  if (!Dir::Exist("/tmp/backup/cmdb/cmdb.db")) {
    Errorf("%s backup file error", __FUNCTION__);
    Shell::ExecCmdWithoutResult("rm -rf /tmp/backup");
    Shell::ExecCmdWithoutResult("rm -rf /xbrother/app/xtemplate/backup.tgz");
    respObj.SetFail(-98, "导入的备份文件有误");
    resp.body = Slice(respObj.ToString());
    OpLog::Instance()->WriteOpLog("admin", "系统配置", "备份还原", getClientIp(con), "备份文件错误", "失败", "");
    g_backupStatusMtx.lock();
    g_backupStatus = "";
    g_backupStatusMtx.unlock();
    return;
  }
  //检查北向版本,只要版本不相同就不允许还原
  //检查backup NorthSchema和current NorthSchema文件
  //(如果检查mainfest文件，可能存在已有mainfest但页面未使用的情况)

  CJsonObject backupNorthSchema, currNorthSchema;
  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  //因为当前系统中没有而在备份文件schema中被删除的北向
  vector<string> deletedNorths;
  if (backupNorthSchema.ParseFile("/tmp/backup/north_schema.json") &&
      currNorthSchema.ParseFile(globalCfg["file_north_schema"])) {
    std::string backupNorth, currNorth, backupVersion, currVersion;
    int currNorthCount = currNorthSchema["norths"].GetArraySize() - 1;

    for (int i = backupNorthSchema["norths"].GetArraySize() - 1; i >= 0; i--) {
      const CJsonObject &backupNorthObj = backupNorthSchema["norths"][i];
      if (backupNorthObj.Get("northName", backupNorth) && (backupNorth != "MqttNorth") &&
          backupNorthObj.Get("version", backupVersion)) {
        bool existSameNorth = false;
        //在已有的北向中检查该北向版本
        for (int j = currNorthCount; j >= 0; j--) {
          const CJsonObject &currNorthObj = currNorthSchema["norths"][j];
          if (currNorthObj.Get("northName", currNorth) && (currNorth == backupNorth) &&
              currNorthObj.Get("version", currVersion)) {
            existSameNorth = true;
            break;
          }
        }
        if (existSameNorth) {
          Warnf("current %s north version: %s, backup version: %s", backupNorth, currVersion, backupVersion);
          //当前系统也有该北向配置，只允许在版本相同时导入
          if (backupVersion != currVersion) {
            Shell::ExecCmdWithoutResult("rm -rf /tmp/backup");
            Shell::ExecCmdWithoutResult("rm -rf /xbrother/app/xtemplate/backup.tgz");
            std::string errorMsg =
                "已安装" + backupNorth + "北向版本" + currVersion + "与备份版本" + backupVersion + "冲突";
            respObj.SetFail(-98, errorMsg);
            resp.body = Slice(respObj.ToString());
            OpLog::Instance()->WriteOpLog("admin", "系统配置", "备份还原", getClientIp(con), "备份北向版本冲突", "失败",
                                          "");
            g_backupStatusMtx.lock();
            g_backupStatus = "";
            g_backupStatusMtx.unlock();
            return;
          }
        } else {
          //备份文件中有配置，但当前系统没有，删除schema配置
          backupNorthSchema["norths"].Delete(i);
          Warnf(
              "backup %s north not found in current platform, "
              "delete its schema",
              backupNorth);
          deletedNorths.emplace_back(backupNorth + backupVersion);
        }
      }
    }
  }

  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/xtemplate/schema.json  "
      "/xbrother/app/schema.json.bak");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/xtemplate/config_ui.json  "
      "/xbrother/app/config_ui.json.bak");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/xtemplate/config_ui.xml  "
      "/xbrother/app/config_ui.xml.bak");
  Shell::ExecCmdWithoutResult(
      "cp -f /home/xbrother/app/xtemplate/protocol/modbusTCP/alp-driver.json  "
      "/xbrother/app/modus-tcp-alp-driver.json.bak");
  Shell::ExecCmdWithoutResult(
      "cp -f /home/xbrother/app/xtemplate/protocol/snmp/alp-driver.json  "
      "/xbrother/app/snmp-alp-driver.json.bak");
  Shell::ExecCmdWithoutResult("tar -zxf /xbrother/app/xtemplate/backup.tgz -C /xbrother/app/xtemplate");
  Shell::ExecCmdWithoutResult("rm -rf /xbrother/app/xtemplate/backup.tgz");
  Shell::ExecCmdWithoutResult("cp -f /xbrother/app/xtemplate/north_plugin/* /xbrother/app/xboard.v2/libs");
  Shell::ExecCmdWithoutResult("rm -rf /xbrother/app/xtemplate/north_plugin");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/schema.json.bak  "
      "/xbrother/app/xtemplate/schema.json");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/config_ui.json.bak  "
      "/xbrother/app/xtemplate/config_ui.json");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/config_ui.xml.bak  "
      "/xbrother/app/xtemplate/config_ui.xml");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/modus-tcp-alp-driver.json.bak  "
      "/home/xbrother/app/xtemplate/protocol/modbusTCP/alp-driver.json");
  Shell::ExecCmdWithoutResult(
      "mv /xbrother/app/snmp-alp-driver.json.bak  "
      "/home/xbrother/app/xtemplate/protocol/snmp/alp-driver.json");
  //  xtemplate目录下 的 agents.json 和 plugins 不需要还原，对文件进行备份
  Shell::ExecCmdWithoutResult("mv /xbrother/app/xtemplate/oplog.db /xbrother/data/ ");
  Shell::ExecCmdWithoutResult(
      "if [ -f /xbrother/app/xtemplate/S51setroute ]; then mv /xbrother/app/xtemplate/S51setroute "
      "/etc/init.d/S51setroute;fi");

  respObj.Set("error_code", "00");
  string errMsg = "还原成功，系统即将重启，请稍后重新登录";
  if (!deletedNorths.empty()) {
    backupNorthSchema.SaveFile(globalCfg["file_north_schema"]);
    string temp = "已保留备份中的北向配置：";
    for (const string &deletedNorth : deletedNorths) {
      temp = temp + deletedNorth + " ";
    }
    errMsg = temp + "请重新导入插件再使用\n" + errMsg;
  }
  respObj.Set("error_msg", errMsg);

  resp.body = Slice(respObj.ToString());

  //等待超时再重启
  auto rebootHandler = [&]() {
    Time::msleep(5000);  // 等待5000ms，足够回复resp给网页的时间
    Errorf("start reboot");
    Shell::ExecCmdWithoutResult("reboot");
  };
  std::thread rebootThread(rebootHandler);
  rebootThread.detach();
}

void sysRebootHandler(const handy::HttpConnPtr &con) {
  string content = con.getRequest().getBody().toString();
  CJsonObject reqContentParser(content);
  CJsonObject respObj;
  string commands;
  bool ret = reqContentParser.Get("commands", commands);
  if (!ret || commands != "reboot_system") {
    Errorf("sysRebootHandler, not found commands:%s", commands.c_str());
    setResponse(con, HTTP_BAD_REQUEST, "commands error");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  CJsonObject dataObj;
  dataObj.Set("commands_exec_result", "success");
  dataObj.Set("time_consuming", "60");

  OpLog::Instance()->WriteOpLog("admin", "系统配置", "重启", getClientIp(con), "系统重启", "成功", "");
  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  con.getResponse().body = Slice(respObj.ToString());

  //等待超时再重启
  auto rebootHandler = [&]() {
    Time::msleep(2000);  // 等待2000ms，足够回复resp给网页的时间
    Errorf("start reboot");
    Shell::ExecCmdWithoutResult("reboot");
  };
  std::thread rebootThread(rebootHandler);
  rebootThread.join();
}

void getSysTimeHandler(const handy::HttpConnPtr &con) {
  CJsonObject respObj, dataObj;
  dataObj.Set("current_time", Time::GetSystemTimeWithWeek());
  string timeServer;
  Shell::ExecCmdWithResultNoEndl(
      "cat /xbrother/app/xtemplate/sync_time.sh | grep 'NTP_SERVER=' | awk -F "
      "'=' '{print $2}'",
      timeServer);
  dataObj.Set("time_server", timeServer);

  string lastUpdate;
  Shell::ExecCmdWithResultNoEndl(
      "cat /xbrother/app/xtemplate/sync_time.sh | grep 'LAST_UPDATE=' | awk -F "
      "'=' '{print $2}'",
      lastUpdate);
  char achar = '_';
  char bchar = ' ';
  std::replace(lastUpdate.begin(), lastUpdate.end(), achar, bchar);
  dataObj.Set("last_update_time", lastUpdate);
  string updateStatus;
  Shell::ExecCmdWithResultNoEndl(
      "cat /xbrother/app/xtemplate/sync_time.sh | grep 'UPDATE_STATUS=' | awk "
      "-F '=' '{print $2}'",
      updateStatus);
  dataObj.Set("update_status", updateStatus);

  string autoUpdate;
  bool bautoUpdate = false;
  Shell::ExecCmdWithResultNoEndl(
      "cat /xbrother/app/xtemplate/sync_time.sh | grep 'AUTO_UPDATE=' | awk -F "
      "'=' '{print $2}'",
      autoUpdate);
  if (autoUpdate == "1") {
    bautoUpdate = true;
  } else {
    bautoUpdate = false;
  }
  dataObj.Set("auto_update", bautoUpdate);

  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  string time_zone_file = globalCfg.at("file_time_zone");
  string time_zone_number;
  if (!Time::GetTimeZone(time_zone_file, time_zone_number)) {
    Errorf("timezone error: %s", time_zone_number.c_str());
  }
  dataObj.Set("time_zone", time_zone_number);

  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  con.getResponse().body = Slice(respObj.ToString());
}

void setSysTimeHandler(const handy::HttpConnPtr &con) {
  string content = con.getRequest().getBody().toString();
  CJsonObject reqContentParser(content);
  CJsonObject respObj;

  S_SysTimeInfo sysTimeInfo;
  if (!reqContentParser.Get("current_time", sysTimeInfo.cur_time)) {
    Errorf("setSysTimeHandler, not found current_time");
    setResponse(con, HTTP_BAD_REQUEST, "current_time null");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  if (!reqContentParser.Get("sync_method", sysTimeInfo.sync_method)) {
    Errorf("setSysTimeHandler, not found sync_method");
    setResponse(con, HTTP_BAD_REQUEST, "sync_method null");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  if (!reqContentParser.Get("time_zone", sysTimeInfo.time_zone)) {
    Errorf("setSysTimeHandler, not found time_zone");
    setResponse(con, HTTP_BAD_REQUEST, "time_zone null");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  sysTimeInfo.time_zone_file = globalCfg.at("file_time_zone");

  // Shell::ExecCmdWithoutResult(
  //     "killall xnorth");  //由于北向中使用了时间戳，修改时间后重启北向服务
  Time::SetSysTimeInfo(sysTimeInfo);
  OpLog::Instance()->WriteOpLog("admin", "系统配置", "时间", getClientIp(con), "更改时间", "成功", "");
  respObj.SetSucceed();
  con.getResponse().body = Slice(respObj.ToString());
}

void getNetworkInfoHandler(const handy::HttpConnPtr &con) {
  NetManager netManager;
  netManager.SearchNetConfig();
  auto vctNetConfig = netManager.GetNetConfigs();
  int bond_status = netManager.GetBondStatus();
  CJsonObject respObj, dataObj;
  dataObj.AddEmptySubArray("interfaces");
  for (auto &config : vctNetConfig) {
    if (config.second.ip_.size() == 0) {
      continue;
    }
    // bond 模式下只返回 bond0，非 bond 模式下不返回 bond0
    if (bond_status == 1 && config.second.interface_name_ != "bond0") {
      continue;
    }
    if (bond_status == 0 && config.second.interface_name_ == "bond0") {
      continue;
    }
    CJsonObject infObj;
    infObj.Set("interface_id", config.second.interface_name_);
    infObj.Set("hardname", config.second.hardware_name_);
    infObj.Set("dhcp", config.second.dhcp_);
    infObj.Set("gateway", config.second.gateway_);
    infObj.Set("ip", config.second.ip_);
    infObj.Set("mac", config.second.mac_addr_);
    infObj.Set("mask", config.second.netmask_);
    infObj.Set("dns1", config.second.dns1_);
    infObj.Set("dns2", config.second.dns2_);

    dataObj["interfaces"].Add(infObj);
  }
  dataObj.Set("status", bond_status);
  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  con.getResponse().body = Slice(respObj.ToString());
}

//一次请求只会修改一个interface
void setNetworkInfoHandler(const handy::HttpConnPtr &con) {
  string content = con.getRequest().getBody().toString();
  CJsonObject respObj;
  CJsonObject reqContentParser(content);

  //解析请求数据中的每个字段
  NetConfig netConfig;
  auto parseNetConfig = [&](const string &key, string &output) {
    if (!reqContentParser["interfaces"][0].Get(key, output)) {
      Errorf("setNetworkInfoHandler, not found %s", key.c_str());
      setResponse(con, HTTP_BAD_REQUEST, key + " null");
      respObj.SetFail();
      con.getResponse().body = Slice(respObj.ToString());
      return false;
    }
    return true;
  };

  int status;
  if (!reqContentParser.Get("status", status)) {
    status = -1;
  }

  if (!parseNetConfig("interface_id", netConfig.interface_name_)) {
    return;
  }
  if (!parseNetConfig("dhcp", netConfig.dhcp_)) {
    return;
  }
  if (!parseNetConfig("ip", netConfig.ip_)) {
    return;
  }
  if (!parseNetConfig("mask", netConfig.netmask_)) {
    return;
  }
  if (!parseNetConfig("gateway", netConfig.gateway_)) {
    return;
  }
  NetManager netManager;
  int cur_status = netManager.GetBondStatus();
  int res = 0;
  Infof("setNetworkInfoHandler: iface=%s status=%d cur_status=%d",
        netConfig.interface_name_.c_str(), status, cur_status);

  // 只改 IP（不改 bond 状态）：先回复 response，再异步执行网络变更
  // 因为 IP 变更会断开当前 HTTP 连接，导致客户端超时
  bool bond_status_changing = (status > -1 && status != cur_status);
  if (!bond_status_changing) {
    Infof("setNetworkInfoHandler: ip change only, respond first then apply async, iface=%s",
          netConfig.interface_name_.c_str());
    OpLog::Instance()->WriteOpLog("admin", "系统配置", "网络", getClientIp(con), "更改网络", "成功", netConfig.interface_name_);
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());

    NetConfig cfgCopy = netConfig;
    auto asyncApply = [cfgCopy]() {
      Time::msleep(1000);
      NetManager mgr;
      NetConfig cfg = cfgCopy;
      int r = mgr.SetNetConfig(cfg, -1);
      Infof("setNetworkInfoHandler async: SetNetConfig result=%d", r);
    };
    std::thread t(asyncApply);
    t.detach();
    return;
  }

  if (status > -1 && status != cur_status) {
    res = netManager.SetBond(netConfig, status);

    if (res == 0 && status == 1) {
      // 开启 bond：先回复成功，再 reboot 使 bond 生效
      Infof("setNetworkInfoHandler: bond open, respond then reboot");
      OpLog::Instance()->WriteOpLog("admin", "系统配置", "网络", getClientIp(con), "打开IP Bonding", "成功", netConfig.interface_name_);
      respObj.SetSucceed();
      con.getResponse().body = Slice(respObj.ToString());

      auto rebootHandler = []() {
        Infof("setNetworkInfoHandler: reboot for bond open");
        Time::msleep(2000);
        Shell::ExecCmdWithoutResult("reboot");
      };
      std::thread rebootThread(rebootHandler);
      rebootThread.detach();
      return;
    }
  } else {
    // set single ethr param
    res = netManager.SetNetConfig(netConfig, status);
  }

  //将获取到的配置值写进系统
  string text = "";
  string result = "";
  // NetManager netManager;
  result = res == 0 ? "成功" : "失败";
  if (status != cur_status) {
    if (status == 1) {
      text = "打开IP Bonding";
    } else if (status == 0) {
      text = "关闭IP Bonding";
    } else {
      Errorf("%s status(%d) error", __FUNCTION__, status);
    }
  } else {
    text = "更改网络";
  }

  OpLog::Instance()->WriteOpLog("admin", "系统配置", "网络", getClientIp(con), text, result, netConfig.interface_name_);
  if (res == 0) {
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }
  switch (res) {
    case -1:
      Errorf("%s set bond param error", __FUNCTION__);
      respObj.SetFail(-96, "无法找到eth1或者eth0，无法进行bond");
      con.getResponse().body = Slice(respObj.ToString());
      break;
    case -2:
      Errorf("%s set bond param error", __FUNCTION__);
      respObj.SetFail(-97, "bond页面状态和实际状态不同步");
      con.getResponse().body = Slice(respObj.ToString());
      break;
    case -3:
      Errorf("%s parse eth:%s failed", __FUNCTION__, netConfig.interface_name_.c_str());
      respObj.SetFail(-98, "无法找到此网卡");
      con.getResponse().body = Slice(respObj.ToString());
      break;
      break;
    case -4:
      Errorf("%s same ip: %s", __FUNCTION__, netConfig.ip_.c_str());
      respObj.SetFail(-99, "不可将两个端口设置为同一IP");
      con.getResponse().body = Slice(respObj.ToString());
      break;

    default:
      break;
  }
}

void setRouteOnStartUp() {
  NetManager netMgr;
  netMgr.InitRouteConfigOnStartUp();
}

void setNetworkRouteHandler(const handy::HttpConnPtr &con) {
  string content = con.getRequest().getBody().toString();
  CJsonObject respObj;
  CJsonObject reqContentParser(content);
  NetManager netMgr;

  std::vector<RouteConfig> routeCfgs;
  std::vector<std::tuple<string, string>> errList;

  for (size_t i = 0; i < reqContentParser["routes"].GetArraySize(); i++) {
    RouteConfig routeCfg;
    reqContentParser["routes"][i].Get("target", routeCfg.target_);
    if (routeCfg.target_.empty()) continue;

    reqContentParser["routes"][i].Get("netmask", routeCfg.netmask_);
    reqContentParser["routes"][i].Get("via", routeCfg.via_);
    reqContentParser["routes"][i].Get("interface", routeCfg.interface_);
    routeCfgs.push_back(routeCfg);
  }

  auto failedCount = netMgr.SetRoutes(routeCfgs, errList, con);
  if (failedCount > 0) {
    respObj.Set("failed_count", failedCount);
    respObj.AddEmptySubArray("failed_list");
    for (const auto &err : errList) {
      CJsonObject errJs;
      errJs.Set("target", std::get<0>(err));
      errJs.Set("err_msg", std::get<1>(err));
      respObj["failed_list"].Add(errJs);
    }
    con.getResponse().setStatus(400, "ip-route(s) set failed");
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }
  respObj.SetSucceed();
  con.getResponse().body = Slice(respObj.ToString());
}
void getNetworkRouteHandler(const handy::HttpConnPtr &con) {
  CJsonObject respObj;
  NetManager netMgr;

  auto configs = netMgr.GetRoutes();
  respObj.AddEmptySubArray("routes");
  for (const auto &config : configs) {
    CJsonObject routeJs;
    routeJs.Set("target", config.second.target_);
    routeJs.Set("netmask", config.second.netmask_);
    routeJs.Set("interface", config.second.interface_);
    routeJs.Set("via", config.second.via_);
    respObj["routes"].Add(routeJs);
  }
  respObj.SetSucceed();
  con.getResponse().body = Slice(respObj.ToString());
}
void getHardwareConfigHandler(const handy::HttpConnPtr &con) {
  CJsonObject respObj;
  CJsonObject dataObj;
  if (System::GetMachineType() == "RBC02-PHX" || System::GetMachineType() == "RBC02-PRO" ||
      System::GetMachineType() == "FSU-AGO1" || System::GetMachineType() == "RBC02-PHX-CN") {
    //彩虹C02凤凰端子
    dataObj.AddEmptySubArray("com");

    CJsonObject tempObj1;
    tempObj1.Set("com", "COM1");
    tempObj1.Set("mode", "-1");
    CJsonObject tempObj2;
    tempObj2.Set("com", "COM2");
    tempObj2.Set("mode", "-1");

    dataObj["com"].Add(tempObj1);
    dataObj["com"].Add(tempObj2);
    dataObj.AddEmptySubArray("io");
    if (File::Exist("/dev/gpio/ai01_mode")) {
      for (int i = 1; i <= 8; i++) {
        std::string aiPath = "/dev/gpio/ai0" + std::to_string(i) + "_mode";
        std::string cmd = "cat " + aiPath;
        std::string res;
        CJsonObject tempObj;

        tempObj.Set("io", "AI" + std::to_string(i));
        tempObj.Set("mode", Shell::ExecCmdWithResultNoEndl(cmd, res));

        dataObj["io"].Add(tempObj);
      }
    }

  } else {
    //彩虹C02
    auto comIoManager = ComIoManager::GetInstance();
    if (!comIoManager->ReadComAiModesFromFile()) {
      Errorf("read com ai modes failed");
      respObj.SetFail();
      con.getResponse().body = Slice(respObj.ToString());
      return;
    }

    dataObj.AddEmptySubArray("com");
    auto genComArray = [&](const string &comName) {
      CJsonObject tempObj;
      tempObj.Set("com", comName);
      tempObj.Set("mode", comIoManager->ReadComMode(comName));

      dataObj["com"].Add(tempObj);
    };

    genComArray("COM1");
    genComArray("COM2");

    dataObj.AddEmptySubArray("io");
    auto addIoArray = [&](const string &ai) {
      string temp_mode;
      CJsonObject tempObj;

      tempObj.Set("io", ai);
      tempObj.Set("mode", comIoManager->AiMode(ai));

      dataObj["io"].Add(tempObj);
    };

    addIoArray("AI1");
    addIoArray("AI2");
    addIoArray("AI3");
    addIoArray("AI4");
  }
  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  con.getResponse().body = Slice(respObj.ToString());
}

void setHardwareConfigHandler(const handy::HttpConnPtr &con) {
  string content = con.getRequest().getBody().toString();
  CJsonObject respObj;

  CJsonObject reqContentParser(content);

  auto comIoManager = ComIoManager::GetInstance();
  comIoManager->ReadComAiModesFromFile();

  map<string, string> mapCom2Status;
  mapCom2Status["COM1"] = comIoManager->ReadComMode("COM1");
  mapCom2Status["COM2"] = comIoManager->ReadComMode("COM2");
  mapCom2Status["AI1"] = comIoManager->AiMode("AI1");
  mapCom2Status["AI2"] = comIoManager->AiMode("AI2");
  mapCom2Status["AI3"] = comIoManager->AiMode("AI3");
  mapCom2Status["AI4"] = comIoManager->AiMode("AI4");

  auto parseValue = [&](const string &content, const string &ioType, string &ioName, string &mode) {
    CJsonObject tempParser(content);
    if (!tempParser.Get(ioType, ioName)) {
      Errorf("setHardwareConfigHandler, not found com");
      con.getResponse().setStatus(400, "not found com");
      respObj.SetFail();
      con.getResponse().body = Slice(respObj.ToString());
      return false;
    }
    ioName = String::ToUpper(ioName);
    if (!tempParser.Get("mode", mode)) {
      Errorf("setHardwareConfigHandler, not found mode");
      con.getResponse().setStatus(400, "not found com mode");
      respObj.SetFail();
      con.getResponse().body = Slice(respObj.ToString());
      return false;
    }

    return true;
  };

  int comArrayLen = reqContentParser["com"].GetArraySize();
  string change_log = "";
  if (comArrayLen > 0) {
    for (int i = 0; i < comArrayLen; i++) {
      CJsonObject comObj;
      if (!reqContentParser["com"].Get(i, comObj)) {
        continue;
      }
      string com, mode;
      if (!parseValue(comObj.ToString(), "com", com, mode)) {
        string temp = "get com mode fail(" + com + ":" + mode + ")";
        Errorf(temp.c_str());
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
      }

      if (mapCom2Status[com] != mode) {
        change_log += com + "更改为" + (mode != "0" ? "RS485" : "RS232") + "; ";
        if (!comIoManager->ChangeComMode(com, mode)) {
          string temp = "write com mode fail(" + com + ":" + mode + ")";
          Errorf(temp.c_str());
        }
      }
    }
  }

  int ioArrayLen = reqContentParser["io"].GetArraySize();
  if (ioArrayLen > 0) {
    for (int i = 0; i < ioArrayLen; i++) {
      CJsonObject ioObj;
      if (!reqContentParser["io"].Get(i, ioObj)) {
        continue;
      }

      string ai, mode;
      if (!parseValue(ioObj.ToString(), "io", ai, mode)) {
        string temp = "get ai mode fail(" + ai + ":" + mode + ")";
        Errorf(temp.c_str());
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
      }
      if (mapCom2Status[ai] != mode) {
        change_log += ai + "更改为" + (mode == "0" ? "电压型" : "电流型") + "; ";
        if (!comIoManager->WriteAiMode(ai, mode)) {
          Errorf("setHardwareConfigHandler, write io mode fail");
        }
      }
    }
  } else {
    Errorf("io array len == 0");
  }

  if (change_log.size() > 0) {
    OpLog::Instance()->WriteOpLog("admin", "系统配置", "硬件", getClientIp(con), "更改端口模式: " + change_log, "成功",
                                  "");
  }

  respObj.SetSucceed();
  con.getResponse().body = Slice(respObj.ToString());
}

void getComlistHandler(const handy::HttpConnPtr &con) {
  CJsonObject respObj, dataObj;
  string res;
  Shell::ExecCmdWithResultOriginal("ls /dev/ttyS* | awk -F 'ttyS' '{print $2}'", res);
  vector<string> vRes = String::Split(res, "\n");

  //对向量进行排序，使前端下拉框列表按递增书序排列
  map<int, string> mRes;
  for (int i = 1; i < vRes.size(); i++) {
    mRes[stoi(vRes[i])] = vRes[i];
  }

  for (auto iter = mRes.begin(); iter != mRes.end(); iter++) {
    Infof("%s", iter->second.c_str());
    dataObj.Add("/dev/ttyS" + iter->second, "COM" + iter->second);
  }
  respObj.Add(XwebLabel::DATA, dataObj);
  respObj.Add("error_code", "00");
  respObj.Add("error_msg", "success");

  con.getResponse().body = Slice(respObj.ToString());
}

void comMsgHandler(const handy::HttpConnPtr &con) {
  string content = con.getRequest().getBody().toString();
  CJsonObject respObj;

  TtySManager ttySManager;
  if (!ttySManager.BindParam(content)) {
    Errorf("comMsgHandler, bindParam fail");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }
  string outputStr;
  int ret = ttySManager.Send(outputStr);
  CJsonObject dataObj;
  dataObj.Set("send_msg", ttySManager.GetSendMsg());
  if (ret == 0) {
    dataObj.Set("recv_msg", outputStr);
    dataObj.Set("tips", "");
  } else if (ret == -1) {
    dataObj.Set("tips", "串口 " + ttySManager.GetCom() + " 发送数据为空");
    dataObj.Set("recv_msg", "");
  } else if (ret == -2) {
    dataObj.Set("tips", "串口 " + ttySManager.GetCom() + " 正在工作");
    dataObj.Set("recv_msg", "");
  } else if (ret == -3) {
    dataObj.Set("tips", "串口 " + ttySManager.GetCom() + " 打开失败");
    dataObj.Set("recv_msg", "");
  } else if (ret == -4) {
    dataObj.Set("tips", "串口 " + ttySManager.GetCom() + " 没有奇偶校验方式");
    dataObj.Set("recv_msg", "");
  } else if (ret == -5) {
    dataObj.Set("tips", "串口 " + ttySManager.GetCom() + " 接收数据失败");
    dataObj.Set("recv_msg", "");
  }

  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  con.getResponse().body = Slice(respObj.ToString());

  OpLog::Instance()->WriteOpLog("admin", "工程配置", "更新", getClientIp(con), "更新串口参数", "成功", content);
}

void getOperateRecord(const handy::HttpConnPtr &con) {
  string content = con.getRequest().getBody().toString();
  Infof("%s request content: %s", __FUNCTION__, content.c_str());
  CJsonObject respObj, dataObj;
  OpLogManager opLogManager(content);
  opLogManager.search(dataObj);

  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  con.getResponse().body = Slice(respObj.ToString());
}

void itemsHandler(const handy::HttpConnPtr &con) {
  CJsonObject attr;
  attr.Set("alarm_bar_rule", "5");
  attr.Set("area", "");
  attr.Set("charge_person", "");
  attr.Set(XwebLabel::CI_TYPE, "1");
  attr.Set("create_date", "");
  attr.Set("creater_name", "");
  attr.Set("description", "");
  attr.Set("device_status_rule", "5");
  attr.Set(XwebLabel::DEVICE_TYPE, "7");
  attr.Set("location", "");
  attr.Set(XwebLabel::NAME, "\u533a\u57df");
  attr.Set(XwebLabel::RESOURCE_ID, "project_root");
  attr.Set("space_type", "1");

  CJsonObject r;
  r.Set(XwebLabel::RESOURCE_ID, "project_root");
  r.Set(XwebLabel::ATTRIBUTES, attr);

  CJsonObject dataObj;
  dataObj.AddEmptySubArray(XwebLabel::RESOURCES);
  dataObj[XwebLabel::RESOURCES].Add(r);

  CJsonObject respObj;
  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);

  con.getResponse().body = Slice(respObj.ToString());
}

void versionHandler(const handy::HttpConnPtr &con) {
  CJsonObject data;
  string au_version = getenv("AU_VERSION");
  string hardware = "";
  if (System::GetMachineType() == "RBC02") {
    hardware = "彩虹C02-RJ45";
  } else if (System::GetMachineType() == "RBA02") {
    hardware = "彩虹A02";
  } else if (System::GetMachineType() == "RBC02-PHX") {
    hardware = "彩虹C02-PHX";
  } else if (System::GetMachineType() == "RBC02-PRO") {
    hardware = "彩虹C02-PRO";
  } else if (System::GetMachineType() == "FSU-AGO1") {
    hardware = "彩虹C02-AGO1";
  } else if (System::GetMachineType() == "RBC02-PHX-CN") {
    hardware = "彩虹C02-PHX-CN";
  } else if (System::GetMachineType() == "FAU-C3000-CN") {
    hardware = "彩虹C02-PHX-CN";
  } else {
    Errorf("wrong hardware info");
  }
  data.Set(XwebLabel::VERSION, au_version);
  data.Set(XwebLabel::HARDWARE, hardware);

  CJsonObject respObj;
  respObj.SetSucceedWithData(XwebLabel::DATA, data);
  con.getResponse().body = Slice(respObj.ToString());
}

string formatBlockSize(const string &src, const string &sUnit) {
  string rtn;
  float fSrc = atol(src.c_str());
  if (sUnit == "G") {
    rtn = to_string(fSrc / 1024 / 1024);
    rtn = rtn.substr(0, rtn.find(".") + 3) + "G";
  } else if (sUnit == "M") {
    rtn = to_string(fSrc / 1024);
    rtn = rtn.substr(0, rtn.find(".") + 3) + "M";
  }
  return rtn;
}

void systemInformationHandler(const handy::HttpConnPtr &con) {
  CJsonObject data;
  string sn = "";
  GetSN(sn);
  data.Set(XwebLabel::SN, sn);

  string hardware = "";
  auto type = System::GetMachineType();
  if (type == "RBC02") {
    hardware = "彩虹C02-RJ45";
  } else if (type == "RBC02-PRO") {
    hardware = "彩虹C02-PRO";
  } else if (type == "RBA02") {
    hardware = "彩虹A02";
  } else if (type == "RBC02-PHX") {
    hardware = "彩虹C02-PHX";
  } else if (type == "FSU-AGO1") {
    hardware = "彩虹C02-AGO1";
  } else if (type == "RBC02-PHX-CN") {
    hardware = "彩虹C02-PHX-CN";
  } else if (type == "FAU-C3000-CN") {
    hardware = "彩虹C02-PHX-CN";
  } else {
    Errorf("wrong hardware info");
  }

  string au_version = getenv("AU_VERSION");
  string product = getenv("PRODUCT");

  data.Set(XwebLabel::HARDWARE, hardware);
  data.Set(XwebLabel::PRODUCT, product);
  data.Set(XwebLabel::VERSION, au_version);

  string result = "";
  Shell::ExecCmdWithResultOriginal("df -k", result);

  vector<string> lineStr;
  lineStr = String::Split(result, "\n");
  data.AddEmptySubArray("blocks");

  for (string &line : lineStr) {
    vector<string> tempV;
    tempV = String::Split(line, " ");
#ifdef ARMV5_GLIBC
    if (tempV.size() >= 6) {
      if (tempV[5].find("/home") != string::npos) {
        CJsonObject tmpobj;
        tmpobj.Set("name", "home");
        tmpobj.Set("description", "主分区");
        tmpobj.Set(XwebLabel::SIZE, formatBlockSize(tempV[1], "M"));
        tmpobj.Set(XwebLabel::USED, formatBlockSize(tempV[2], "M"));
        tmpobj.Set(XwebLabel::AVAILABLE, formatBlockSize(tempV[3], "M"));
        data["blocks"].Add(tmpobj);
      }

      if (tempV[5].find("/media/mmcblk") != string::npos) {
        CJsonObject tmpobj;
        tmpobj.Set("name", "mnt");
        tmpobj.Set("description", "TF卡");
        tmpobj.Set(XwebLabel::SIZE, formatBlockSize(tempV[1], "M"));
        tmpobj.Set(XwebLabel::USED, formatBlockSize(tempV[2], "M"));
        tmpobj.Set(XwebLabel::AVAILABLE, formatBlockSize(tempV[3], "M"));
        data["blocks"].Add(tmpobj);
      }
    }
#else
    if (tempV.size() >= 6) {
      if (tempV[5].find("/app") != string::npos) {
        CJsonObject tmpobj;
        tmpobj.Set("name", "app");
        tmpobj.Set("description", "应用区");
        tmpobj.Set(XwebLabel::SIZE, formatBlockSize(tempV[1], "M"));
        tmpobj.Set(XwebLabel::USED, formatBlockSize(tempV[2], "M"));
        tmpobj.Set(XwebLabel::AVAILABLE, formatBlockSize(tempV[3], "M"));
        data["blocks"].Add(tmpobj);
      }

      if (tempV[5].find("/data") != string::npos) {
        CJsonObject tmpobj;
        tmpobj.Set("name", "data");
        tmpobj.Set("description", "数据区");
        tmpobj.Set(XwebLabel::SIZE, formatBlockSize(tempV[1], "M"));
        tmpobj.Set(XwebLabel::USED, formatBlockSize(tempV[2], "M"));
        tmpobj.Set(XwebLabel::AVAILABLE, formatBlockSize(tempV[3], "M"));
        data["blocks"].Add(tmpobj);
      }

      if (tempV[5].find("/SanDisk") != string::npos) {
        CJsonObject tmpobj;
        tmpobj.Set("name", "SanDisk");
        tmpobj.Set("description", "TF卡");
        tmpobj.Set(XwebLabel::SIZE, formatBlockSize(tempV[1], "M"));
        tmpobj.Set(XwebLabel::USED, formatBlockSize(tempV[2], "M"));
        tmpobj.Set(XwebLabel::AVAILABLE, formatBlockSize(tempV[3], "M"));
        data["blocks"].Add(tmpobj);
      }

      if (tempV[5].find("/media/mmcblk") != string::npos) {
        CJsonObject tmpobj;
        tmpobj.Set("name", "mnt");
        tmpobj.Set("description", "TF卡");
        tmpobj.Set(XwebLabel::SIZE, formatBlockSize(tempV[1], "M"));
        tmpobj.Set(XwebLabel::USED, formatBlockSize(tempV[2], "M"));
        tmpobj.Set(XwebLabel::AVAILABLE, formatBlockSize(tempV[3], "M"));
        data["blocks"].Add(tmpobj);
      }
    }
#endif
  }

  CJsonObject respObj;
  respObj.SetSucceedWithData(XwebLabel::DATA, data);

  con.getResponse().body = Slice(respObj.ToString());
}

void systemTimeSyncHandler(const handy::HttpConnPtr &con) {
  string content = con.getRequest().getBody().toString();
  CJsonObject respObj;
  CJsonObject reqContentParser(content);

  S_NtpInfo ntpInfo;
  if (!reqContentParser.Get("time_server", ntpInfo.time_server)) {
    Errorf("setSysTimeHandler, not found time_server");
    setResponse(con, HTTP_BAD_REQUEST, "time_server null");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  if (!reqContentParser.Get("auto_update", ntpInfo.auto_update)) {
    Errorf("setSysTimeHandler, not found auto_update");
    setResponse(con, HTTP_BAD_REQUEST, "auto_update null");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  if (!reqContentParser.Get("now_update", ntpInfo.now_update)) {
    Errorf("setSysTimeHandler, not found now_update");
    setResponse(con, HTTP_BAD_REQUEST, "now_update, null");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  bool bSyncSuccess = false;
  string strResult;
  string strCmd = "";
  string strOperatorLog;
  strCmd = "/bin/touch /xbrother/app/xtemplate/crond/root";
  Shell::ExecCmdWithoutResult(strCmd);

  if (!ntpInfo.auto_update && !ntpInfo.now_update) {
    // 非手动更新也非自动更新，则应只取消自动同步配置
    //不勾选 删除 定时任务

    strCmd = "sed -i '/sync_time.sh/d'  /xbrother/app/xtemplate/crond/root";
    Shell::ExecCmdWithoutResult(strCmd);
    installSyswatchCronJob();
    reloadRootCrontabForPro();

    string autoUpdate = "0";
    strCmd = "sed -i -e 's/AUTO_UPDATE=.*/AUTO_UPDATE=" + autoUpdate + "/g'  /xbrother/app/xtemplate/sync_time.sh";
    Shell::ExecCmdWithoutResult(strCmd);

    bSyncSuccess = true;
    strOperatorLog = "清空时间同步";
  } else {
    strCmd =
        "sed -i -e 's/NTP_SERVER=.*/NTP_SERVER=" + ntpInfo.time_server + "/g'  /xbrother/app/xtemplate/sync_time.sh";
    Shell::ExecCmdWithoutResult(strCmd);
    if (ntpInfo.auto_update) {
      //勾选自动同步 写入定时同步任务
      string autoUpdate = "1";
      strCmd = "sed -i -e 's/AUTO_UPDATE=.*/AUTO_UPDATE=" + autoUpdate + "/g'  /xbrother/app/xtemplate/sync_time.sh";
      Shell::ExecCmdWithoutResult(strCmd);

      strCmd =
          "echo  '0,15,30,45 * * * * /bin/sh "
          "/xbrother/app/xtemplate/sync_time.sh' > "
          "/xbrother/app/xtemplate/crond/root";

      Shell::ExecCmdWithoutResult(strCmd);
      installSyswatchCronJob();
      reloadRootCrontabForPro();
    } else {
      installSyswatchCronJob();
      reloadRootCrontabForPro();
    }
    //立即同步
#ifdef ARMV5_GLIBC
    strCmd = "/usr/bin/ntpdate -b " + ntpInfo.time_server + " && hwclock -uw";
#else
    strCmd = "/usr/bin/ntpdate -b " + ntpInfo.time_server + " && hwclock -w";
#endif
    if (System::GetMachineType() == "RBC02-PRO") {
      strCmd = "ntpdate -b -u 3883 " + ntpInfo.time_server + " && hwclock -uw";
    }
    Shell::ExecCmdWithResultOriginal(strCmd, strResult);
    Errorf("update time cmd %s, result %s", strCmd.c_str(), strResult.c_str());
    if (strResult.find("step time server") != string::npos) {
      bSyncSuccess = true;
      strCmd =
          "sed -i -e 's/UPDATE_STATUS=.*/UPDATE_STATUS=1/g' "
          "/xbrother/app/xtemplate/sync_time.sh";
      Shell::ExecCmdWithoutResult(strCmd);
    } else {
      bSyncSuccess = false;
      strCmd =
          "sed -i -e 's/UPDATE_STATUS=.*/UPDATE_STATUS=0/g' "
          "/xbrother/app/xtemplate/sync_time.sh";
      Shell::ExecCmdWithoutResult(strCmd);
    }
    std::string lastupsave = Time::GetSystemTime();
    char achar = '_';
    char bchar = ' ';
    std::replace(lastupsave.begin(), lastupsave.end(), bchar, achar);
    strCmd = "sed -i -e 's/LAST_UPDATE=.*/LAST_UPDATE=" + lastupsave +
             "/g'  /xbrother/app/xtemplate/sync_time.sh";
    Shell::ExecCmdWithoutResult(strCmd);
    strOperatorLog = "时间同步";
  }
  if (bSyncSuccess) {
    OpLog::Instance()->WriteOpLog("admin", "系统配置", "时间", getClientIp(con), strOperatorLog, "成功", "");
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
  } else {
    OpLog::Instance()->WriteOpLog("admin", "系统配置", "时间", getClientIp(con), strOperatorLog, "失败", "");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
  }
}

void passThroughGetHandler(const handy::HttpConnPtr &con) {
  string config = PassThrough::Inst()->GetConfig();
  if (config.size() == 0) {
    Errorf("%s fail", __FUNCTION__);
    CJsonObject respObj;
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }
  Infof("%s passThroughGetHandler ok", __FUNCTION__);
  con.getResponse().body = Slice(config);
}

void passThroughPostHandler(const handy::HttpConnPtr &con) {
  string content = con.getRequest().getBody().toString();
  Infof("%s, content:%s", __FUNCTION__, content.c_str());
  CJsonObject req_obj(content);
  CJsonObject respObj;

  ThroughConfig new_config;
  bool ret = req_obj.Get("com", new_config.com);
  ret &= req_obj.Get("port", new_config.port);
  ret &= req_obj.Get("count", new_config.count);
  ret &= req_obj.Get("baudrate", new_config.baudrate);
  float stopbits;
  ret &= req_obj.Get("stopbits", stopbits);
  if (stopbits == 1.5) {
    new_config.stopbits = 3;
  } else {
    new_config.stopbits = stopbits;
  }
  ret &= req_obj.Get("databits", new_config.databits);
  ret &= req_obj.Get("parity", new_config.parity);
  ret &= req_obj.Get("flow_control", new_config.flow_control);
  if (!req_obj.Get("timeout", new_config.timeout)) {
    new_config.timeout = 1000;
  }
  ret &= req_obj.Get("enabled", new_config.enabled);
  string err_msg;
  if (!ret) {
    Errorf("%s Get enabled fail", __FUNCTION__);
    err_msg = "启动失败，参数错误";
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  if (!ret) {
    Errorf("%s fail", __FUNCTION__);
    respObj.SetFail(-99, err_msg);
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  ret = PassThrough::Inst()->UpdateConfig(new_config, err_msg, con);
  if (!ret) {
    Errorf("%s fail", __FUNCTION__);
    respObj.SetFail(-99, err_msg);
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  Errorf("%s update config success", __FUNCTION__);
  respObj.SetSucceed();
  con.getResponse().body = Slice(respObj.ToString());
}

void ioPassthroughGetHandler(const handy::HttpConnPtr &con) {
  using namespace xbrother::xboard;
  string config = IOPassthrough::Inst()->GetConfig();
  if (config.size() == 0) {
    Errorf("%s fail", __FUNCTION__);
    CJsonObject respObj;
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }
  Infof("%s ioPassthroughGetHandler ok", __FUNCTION__);
  con.getResponse().body = Slice(config);
}

void ioPassthroughPostHandler(const handy::HttpConnPtr &con) {
  using namespace xbrother::xboard;
  string content = con.getRequest().getBody().toString();
  Infof("%s, content:%s", __FUNCTION__, content.c_str());
  CJsonObject req_obj(content);
  CJsonObject respObj;

  // 只接收port和enabled两个字段
  int port = 0;
  int enabled = -1;  // 使用-1表示未提供，0和1表示实际值
  bool enableStat;
  
  bool has_port = req_obj.Get("port", port);
  bool has_enabled = req_obj.Get("enabled", enableStat);
  enabled = (enableStat == true) ? 1 : 0;

  // 至少需要提供port或enabled中的一个
  if (!has_port && !has_enabled) {
    Errorf("%s: no port or enabled provided", __FUNCTION__);
    respObj.SetFail(-99, "参数错误：需要提供port或enabled");
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  // 获取旧状态用于操作日志（在更新前获取）
  int enabled_old = 0;
  int port_old = 0;
  auto* io_passthrough = IOPassthrough::Inst();
  string old_config_str = io_passthrough->GetConfig();
  CJsonObject old_config_obj(old_config_str);
  old_config_obj.Get("enabled", enabled_old);
  old_config_obj.Get("port", port_old);

  // 如果只提供了enabled，需要从当前配置中获取port和client_count
  // 如果只提供了port，需要从当前配置中获取enabled和client_count
  int client_count = 5;
  if (has_enabled && !has_port) {
    // 只更新enabled，使用当前的port
    port = port_old;
    old_config_obj.Get("client_count", client_count);
  } else if (has_port && !has_enabled) {
    // 只更新port，使用当前的enabled
    enabled = enabled_old;
    old_config_obj.Get("client_count", client_count);
  } else {
    // 同时提供了port和enabled
    old_config_obj.Get("client_count", client_count);
  }

  // 开启IO透传时，检查是否有设备正在采集（互斥关系：采集和透传不能同时开启）
  if (has_enabled && enabled == 1 && enabled_old != 1) {
    // 检查CMDB中是否有设备正在采集
    std::list<S_Device> all_devices;
    bool excludeFlag = false;
    vector<std::string> board_io_deviceId;
    if (CmdbManager::Instance()->GetDeviceList(all_devices)) {
      for (const auto& device : all_devices) {
        if ((device.m_iIsCollect == 1) && 
          ((strncmp(device.m_sProtocol.c_str(), "protocol=rainbowC02glibc", strlen("protocol=rainbowC02glibc")) == 0) || 
          (strncmp(device.m_sProtocol.c_str(), "protocol=rainbowA02", strlen("protocol=rainbowA02")) == 0))) {
          board_io_deviceId.push_back(device.m_sResourceId);
          excludeFlag = true;
        }
      }
      if (excludeFlag == true) {
        std::string err_msg = "";
        if (!board_io_deviceId.empty()) {
          try {
            nlohmann::json devInfoJson = nlohmann::json::array();
            for (size_t i = 0; i < board_io_deviceId.size(); i++) {
              devInfoJson.push_back(board_io_deviceId[i]);
            }
            err_msg = devInfoJson.dump();
          } catch (const std::exception& e) {
            // 解析IO占用设备信息处理
            Errorf("IO占用设备信息处理报 %s", e.what());
          }
        }
        Errorf("%s: 有设备正在采集，无法开启IO透传。采集与透传是互斥关系，请关闭采集设备", err_msg);
        respObj.SetFail(-80, err_msg);
        con.getResponse().body = Slice(respObj.ToString());
        return;
      }
    } else {
      // 获取设备列表失败，记录警告但不阻止（向后兼容）
      Infof("%s: 获取设备列表失败，跳过采集状态检查", __FUNCTION__);
    }
  }

  string err_msg;
  if (!io_passthrough->UpdateGlobalConfig(port, client_count, enabled, err_msg)) {
    Errorf("%s UpdateGlobalConfig fail: %s", __FUNCTION__, err_msg.c_str());
    respObj.SetFail(-99, err_msg);
    con.getResponse().body = Slice(respObj.ToString());
    
    // 记录操作日志（失败）
    if (has_enabled) {
      string op_log = "IO透传";
      if (enabled_old == 0 && enabled > 0) {
        OpLog::Instance()->WriteOpLog("admin", "工程配置->IO透传", "启用",
                                      getClientIp(con), op_log, "失败", "");
      } else if (enabled_old > 0 && enabled == 0) {
        OpLog::Instance()->WriteOpLog("admin", "工程配置->IO透传", "停止",
                                      getClientIp(con), op_log, "失败", "");
      } else {
        OpLog::Instance()->WriteOpLog("admin", "工程配置->IO透传", "修改",
                                      getClientIp(con), op_log, "失败", "");
      }
    }
    return;
  }

  // 记录操作日志（成功）
  string op_log = "IO透传";
  if (has_enabled) {
    if (enabled_old == 0 && enabled > 0) {
      OpLog::Instance()->WriteOpLog("admin", "工程配置->IO透传", "启用",
                                    getClientIp(con), op_log, "成功", "");
    } else if (enabled_old > 0 && enabled == 0) {
      OpLog::Instance()->WriteOpLog("admin", "工程配置->IO透传", "停止",
                                    getClientIp(con), op_log, "成功", "");
    } else if (enabled_old != enabled) {
      OpLog::Instance()->WriteOpLog("admin", "工程配置->IO透传", "修改",
                                    getClientIp(con), op_log, "成功", "");
    }
  } else if (has_port && port_old != port) {
    // 只更新了port
    OpLog::Instance()->WriteOpLog("admin", "工程配置->IO透传", "修改",
                                  getClientIp(con), op_log, "成功", "");
  }

  Errorf("%s update config success", __FUNCTION__);
  respObj.SetSucceed();
  con.getResponse().body = Slice(respObj.ToString());
}


void comlistGetHandler(const handy::HttpConnPtr &con) {
  string content = con.getRequest().getBody().toString();
  Infof("%s, content:%s", __FUNCTION__, content.c_str());
  CJsonObject req_obj(content);
  CJsonObject respObj;
  string path;
  if (!JsonConfig::Inst()->GetValue("global", "file_sys_com", path)) {
    respObj.SetFail(-99, "file_sys_com路径不存在");
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }
  CJsonObject root_obj;
  if (!root_obj.ParseFile(path)) {
    respObj.SetFail(-99, "解析失败:" + path);
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  CJsonObject dest_obj, dest_data_obj;
  dest_obj.Set("error_code", "00");
  dest_obj.Set("error_msg", "Succeed");

  CJsonObject data_obj = root_obj["data"];
  list<string> keys = data_obj.GetKeyList();
  for (string &key : keys) {
    string res;
    string cmd = "fuser " + key;
    Shell::ExecCmdWithResultOriginal(cmd, res);
    if (res.size() == 0) {
      dest_data_obj.Set(key, data_obj(key));
    }
  }
  dest_obj.Set("data", dest_data_obj);

  Errorf("%s update config success", __FUNCTION__);
  respObj.SetSucceed();
  con.getResponse().body = Slice(dest_obj.ToString());
}