#include <algorithm>
#include <iostream>
#include <thread>
#include <stdlib.h>

#include <handy/handy.h>

#include "server_config.h"
#include "com_io/com_io_manage.h"
#include "network/net_manage.h"
#include "oplog/op_log_manage.h"
#include "cmdb/cmdb_manager.h"
#include "auth/auth_manager.h"
#include "../../common/time_util.h"
#include "../../common/system_util.h"
#include "common/config.h"
#include "eeprom/eeprom.h"
#include "http/multipart_parser.h"

void snHandler(const HttpConnPtr &con) {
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

    XwebConfig *cfg = XwebConfig::Instance();
    unordered_map<string, string> globalCfg;
    cfg->GetModule("global", globalCfg);
    if (sn.size() == 0) {
        Errorf("sn is empty");
    } else {
        //----------------------------------------restore license----------------------------------------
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
        if (!CanAccess(s_key) || GetFileSize(s_key) == 0) {
            Errorf("s_key_bk: %s", s_key_bk.c_str());
            if (CanAccess(s_key_bk)) {
                writeSystemCmdWithoutResult("cp " + s_key_bk + " " + s_key);
                writeSystemCmdWithoutResult("sync");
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

void licenseUploadHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();
    CJsonObject respObj;

    XwebConfig *cfg = XwebConfig::Instance();
    unordered_map<string, string> globalCfg;
    cfg->GetModule("global", globalCfg);

    if (req.method == "POST") { // 处理文件上传
        auto contentType = req.getHeader("content-type");
        string::size_type idx = contentType.find("boundary=");
        string boundary = contentType.substr((int) idx + strlen("boundary="));

        MultiPartParser multiPartParser(boundary);
        multiPartParser.bind(req.getBody().toString());
        string tempkeyname = "";
        for (int i = 0; i < multiPartParser.partCount(); i++) {
            PartParser *parser = multiPartParser.partParser(i);
            file::writeContent(globalCfg["dir_license"] + "/" + parser->fileName(), parser->content());
            if (parser->fileName().size() > 0) {
                tempkeyname = parser->fileName();
            }
        }
        writeSystemCmdWithoutResult("sync");
        string key_path = globalCfg["dir_license"] + "/" + tempkeyname;
        string key_bk_path = key_path + "-bk";
        writeSystemCmdWithoutResult("cp " + key_path + " " + key_bk_path);
        writeSystemCmdWithoutResult("sync");
        if (GetFileSize(key_path) == 0 || !CanAccess(key_path)) {
            Errorf("license upload fail size:%d, %s", GetFileSize(key_path), key_path.c_str());
            respObj.SetFail(99);
            con.getResponse().body = Slice(respObj.ToString());
            OpLog::Instance()->writeOpLog("admin", "系统配置", "更新", getClientIp(con), "上传授权文件", "失败", "");

            return;
        }
    }

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
    OpLog::Instance()->writeOpLog("admin", "系统配置", "更新", getClientIp(con), "上传授权文件", "成功", "");
}

void loginHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject respObj;

    CJsonObject reqContentParser(content);
    string account;
    if (!reqContentParser.Get("account", account)) {
        Errorf("loginHandler, not found account");
        setResponse(con, HTTP_BAD_REQUEST, "account null");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());

        OpLog::Instance()->writeOpLog("admin", "系统配置", "登录", getClientIp(con), "系统登录失败: 用户名为空", "失败", "");
        return;
    }

    string password;
    if (!reqContentParser.Get("password", password)) {
        Errorf("loginHandler, not found password");
        setResponse(con, HTTP_BAD_REQUEST, "password null");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        OpLog::Instance()->writeOpLog("admin", "系统配置", "登录", getClientIp(con), "系统登录失败: 密码为空", "失败", "");
        return;
    }

    auto auth = AuthManager::Instance();
    string session;
    auto err = auth->Login(getClientIp(con), account, password, session);
    if (err != ERROR_NONE) {
        respObj.SetFail(err);
        con.getResponse().body = Slice(respObj.ToString());
        OpLog::Instance()->writeOpLog("admin", "系统配置", "登录", getClientIp(con), "系统登录失败", "失败", "");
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

    OpLog::Instance()->writeOpLog("admin", "系统配置", "登录", getClientIp(con), "系统登录", "成功", "");
}

void logoutHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqContentParser(content);
    CJsonObject respObj;
    string session;
    if (!reqContentParser.Get(XwebLabel::SESSION, session)) {
        Errorf("logoutHandler not found session");
        setResponse(con, HTTP_BAD_REQUEST, "session null");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());

        OpLog::Instance()->writeOpLog("admin", "系统配置", "注销", getClientIp(con), "用户注销失败: 错误会话", "失败", "");
        return;
    }

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());

    OpLog::Instance()->writeOpLog("admin", "系统配置", "注销", getClientIp(con), "用户注销成功", "成功", "");
}

void changePasswordHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    string content = req.getBody().toString();
    CJsonObject reqContentParser(content);
    CJsonObject respObj;

    string oldPassword;
    string newPassword;
    reqContentParser.Get("old_password", oldPassword);
    reqContentParser.Get("new_password", newPassword);

    auto auth = AuthManager::Instance();
    auto err = auth->ChangePassword(req.headers["cookie"], oldPassword, newPassword);
    if (err != ERROR_NONE) {
        respObj.SetFail(err);
        con.getResponse().body = Slice(respObj.ToString());
        OpLog::Instance()->writeOpLog("admin", "系统配置", "修改", getClientIp(con), "修改密码失败", "失败", "");
        return;
    }

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
    OpLog::Instance()->writeOpLog("admin", "系统配置", "修改", getClientIp(con), "修改密码成功", "成功", "");
}

void whiteListHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject respObj;
    CJsonObject reqContentParser(content);

    string ipWhite;
    if (!reqContentParser.Get("ip", ipWhite)) {
        Errorf("whiteListHandler, not found ip");
        setResponse(con, HTTP_BAD_REQUEST, "ip null");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

void sysVersionInfoHandler(const HttpConnPtr &con) {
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
    int ret = getUpgradeLogInfo(upgradeLog);
    tempObject.Clear();
    tempObject.Set("time", upgradeLog.time);
    tempObject.Set("from", upgradeLog.from_version);
    tempObject.Set("to", upgradeLog.to_version);

    respObj.SetSucceedWithData("upgrade_log", tempObject);
    con.getResponse().body = Slice(respObj.ToString());
}

void recvUpgradeFileHandler(const HttpConnPtr &con) {
    HttpRequest req = con.getRequest();
    Slice body = req.getBody();

    CJsonObject respObj, tempObject, versionObject;

    versionObject.Set("from", "1.0.0");
    versionObject.Set("to", "1.0.1");
    respObj.Set("version", versionObject);

    respObj.AddEmptySubArray("modules");
    versionObject.Clear();
    tempObject.Clear();
    versionObject.Set("from", "1.0.0");
    versionObject.Set("to", "1.0.1");
    tempObject.Set("version", versionObject);
    tempObject.Set("module", "xconfig");
    respObj["modules"].Add(tempObject);

    versionObject.Clear();
    tempObject.Clear();
    versionObject.Set("from", "1.0.0");
    versionObject.Set("to", "1.0.1");
    tempObject.Set("version", versionObject);
    tempObject.Set("module", "xboard");
    respObj["modules"].Add(tempObject);

    versionObject.Clear();
    tempObject.Clear();
    versionObject.Set("from", "1.0.0");
    versionObject.Set("to", "1.0.1");
    tempObject.Set("version", versionObject);
    tempObject.Set("module", "xnorth");
    respObj["modules"].Add(tempObject);

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

void upgradeHandler(const HttpConnPtr &con) {
    CJsonObject respObj;
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

void backupExportHandler(const HttpConnPtr &con) {
    HttpResponse &resp = con.getResponse();
    string strDateTime = GetSystemTime();
    string strTemp = stripString(stripString(strDateTime, "-"), ":");
    string strExpDate = stripString(strTemp, " ");

    resp.clear();
    resp.headers["Content-Type"] = "application/octet-stream";
    resp.headers["Content-Disposition"] = "attachment; filename=backup_" + strExpDate + ".tgz";
    resp.setStatus(200, "OK");

    //不备份plugins目录，避免还原后使用的是旧的so
    writeSystemCmdWithoutResult("cp -r /xbrother/app/xtemplate /xbrother/app/xtemplate-bk");
    writeSystemCmdWithoutResult("rm -rf /xbrother/app/xtemplate-bk/plugins");
    writeSystemCmdWithoutResult("cp /xbrother/app/xboard/config/xtsdb.json /xbrother/app/xtemplate-bk");
    writeSystemCmdWithoutResult("cd /xbrother/app && tar -czf /tmp/backup_"+strExpDate+".tgz xtemplate-bk");
    con.sendFile("/tmp/backup_" + strExpDate + ".tgz");
    writeSystemCmdWithoutResult("rm -rf /tmp/backup_" + strExpDate + ".tgz");
    OpLog::Instance()->writeOpLog("admin", "系统配置", "备份还原", getClientIp(con), "备份导出", "成功", "");
}

void backupImportHandler(const HttpConnPtr &con) {
    HttpRequest &req = con.getRequest();
    HttpResponse &resp = con.getResponse();

    if (req.method == "POST") { // 处理文件上传
        auto contentType = req.getHeader("content-type");
        string::size_type idx = contentType.find("boundary=");
        string boundary = contentType.substr((int) idx + strlen("boundary="));

        MultiPartParser multiPartParser(boundary);
        multiPartParser.bind(req.getBody().toString());
        for (int i = 0; i < multiPartParser.partCount(); i++) {
            PartParser *parser = multiPartParser.partParser(i);
            if (parser->fileName() == "") {
                continue;
            }
            file::writeContent("/tmp/backup.tgz", parser->content());
        }
    }

    //xtemplate目录下 的 agents.json 和 plugins 不需要还原，对文件进行备份
    //writeSystemCmdWithoutResult("cp /xbrother/app/xtemplate/agents.json /tmp/");
    //writeSystemCmdWithoutResult("cp -r /xbrother/app/xtemplate/plugins/ /tmp/");

    writeSystemCmdWithoutResult("tar -zxf /tmp/backup.tgz -C /xbrother/app/");
    writeSystemCmdWithoutResult("tar -zxf /tmp/backup.tgz -C /tmp");
    writeSystemCmdWithoutResult("rm -rf /tmp/backup.tgz");

    //恢复文件
    //writeSystemCmdWithoutResult("mv /tmp/agents.json /xbrother/app/xtemplate/ ");
    //writeSystemCmdWithoutResult("rm -rf  /xbrother/app/xtemplate/plugins ");
    //writeSystemCmdWithoutResult("mv /tmp/plugins /xbrother/app/xtemplate/ ");
    writeSystemCmdWithoutResult("mv /xbrother/app/xtemplate/xtsdb.json /xbrother/app/xboard/config/ ");

    CJsonObject respObj;
    respObj.SetSucceed();
    resp.body = Slice(respObj.ToString());
    OpLog::Instance()->writeOpLog("admin", "系统配置", "备份还原", getClientIp(con), "导入备份", "成功", "");

    //等待超时再重启
    auto rebootHandler = [&]() {
        WaitTimeout(5000); // 等待5000ms，足够回复resp给网页的时间
        Errorf("start reboot");
        writeSystemCmdWithoutResult("reboot");
    };
    std::thread rebootThread(rebootHandler);
    rebootThread.detach();
}

void sysRebootHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqContentParser(content);
    CJsonObject respObj;
    string commands;
    bool ret = reqContentParser.Get("commands", commands);
    if (!ret || commands != "reboot_system") {
        Errorf("sysRebootHandler, not found commands:%s", commands.c_str());
        setResponse(con, HTTP_BAD_REQUEST, "commands error");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    CJsonObject dataObj;
    dataObj.Set("commands_exec_result", "success");
    dataObj.Set("time_consuming", "60");

    OpLog::Instance()->writeOpLog("admin", "系统配置", "重启", getClientIp(con), "系统重启", "成功", "");
    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());

    //等待超时再重启
    auto rebootHandler = [&]() {
        WaitTimeout(2000); // 等待2000ms，足够回复resp给网页的时间
        Errorf("start reboot");
        writeSystemCmdWithoutResult("reboot");
    };
    std::thread rebootThread(rebootHandler);
    rebootThread.join();
}

void getSysTimeHandler(const HttpConnPtr &con) {
    CJsonObject respObj, dataObj;
    dataObj.Set("current_time", GetSystemTimeWithWeek());
    string timeServer;
    writeSystemCmdWithResultNoEndl("cat /xbrother/app/xtemplate/sync_time.sh | grep 'NTP_SERVER=' | awk -F '=' '{print $2}'", timeServer);
    dataObj.Set("time_server", timeServer);

    string lastUpdate;
    writeSystemCmdWithResultNoEndl("cat /xbrother/app/xtemplate/sync_time.sh | grep 'LAST_UPDATE=' | awk -F '=' '{print $2}'", lastUpdate);
    dataObj.Set("last_update_time", lastUpdate);
    string updateStatus;
    writeSystemCmdWithResultNoEndl("cat /xbrother/app/xtemplate/sync_time.sh | grep 'UPDATE_STATUS=' | awk -F '=' '{print $2}'", updateStatus);
    dataObj.Set("update_status", updateStatus);

    string autoUpdate;
    bool bautoUpdate = false;
    writeSystemCmdWithResultNoEndl("cat /xbrother/app/xtemplate/sync_time.sh | grep 'AUTO_UPDATE=' | awk -F '=' '{print $2}'", autoUpdate);
    if (autoUpdate == "1") {
        bautoUpdate = true;
    } else {
        bautoUpdate = false;
    }
    dataObj.Set("auto_update", bautoUpdate);

    XwebConfig *cfg = XwebConfig::Instance();
    unordered_map<string, string> globalCfg;
    cfg->GetModule("global", globalCfg);
    string time_zone_file = globalCfg.at("file_time_zone");
    string time_zone_number;
    if (GetTimeZone(time_zone_file, time_zone_number) != ERROR_NONE) {
        respObj.SetFail();
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    dataObj.Set("time_zone", time_zone_number);

    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

void setSysTimeHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject reqContentParser(content);
    CJsonObject respObj;

    S_SysTimeInfo sysTimeInfo;
    if (!reqContentParser.Get("current_time", sysTimeInfo.cur_time)) {
        Errorf("setSysTimeHandler, not found current_time");
        setResponse(con, HTTP_BAD_REQUEST, "current_time null");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    if (!reqContentParser.Get("sync_method", sysTimeInfo.sync_method)) {
        Errorf("setSysTimeHandler, not found sync_method");
        setResponse(con, HTTP_BAD_REQUEST, "sync_method null");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    if (!reqContentParser.Get("time_zone", sysTimeInfo.time_zone)) {
        Errorf("setSysTimeHandler, not found time_zone");
        setResponse(con, HTTP_BAD_REQUEST, "time_zone null");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    XwebConfig *cfg = XwebConfig::Instance();
    unordered_map<string, string> globalCfg;
    cfg->GetModule("global", globalCfg);
    sysTimeInfo.time_zone_file = globalCfg.at("file_time_zone");

    SetSysTimeInfo(sysTimeInfo);
    OpLog::Instance()->writeOpLog("admin", "系统配置", "时间", getClientIp(con), "更改时间", "成功", "");
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

void getNetworkInfoHandler(const HttpConnPtr &con) {
    NetManager netManager;
    netManager.searchNetConfig();
    vector<S_NetConfig> vctNetConfig = netManager.getNetConfigs();
    CJsonObject respObj, dataObj;
    dataObj.AddEmptySubArray("interfaces");
    for (auto &config : vctNetConfig) {
        if (config.m_sIp.size() == 0) {
            continue;
        }
        CJsonObject infObj;
        infObj.Set("interface_id", config.m_sInterfaceId);
        infObj.Set("hardname", config.m_sHardname);
        infObj.Set("dhcp", config.m_sDhcp);
        infObj.Set("gateway", config.m_sGateway);
        infObj.Set("ip", config.m_sIp);
        infObj.Set("mac", config.m_sHwaddr);
        infObj.Set("mask", config.m_sNetmask);
        infObj.Set("dns1", config.m_sDns1);
        infObj.Set("dns2", config.m_sDns2);

        dataObj["interfaces"].Add(infObj);
    }
    dataObj.Set("status", netManager.GetBondStatus());
    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

//一次请求只会修改一个interface
void setNetworkInfoHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject respObj;
    CJsonObject reqContentParser(content);

    //解析请求数据中的每个字段
    S_NetConfig netConfig;
    auto parseNetConfig = [&](const string &key, string &output) {
        if (!reqContentParser["interfaces"][0].Get(key, output)) {
            Errorf("setNetworkInfoHandler, not found %s", key.c_str());
            setResponse(con, HTTP_BAD_REQUEST, key + " null");
            respObj.SetFail(ERROR_PARAM_ERROR);
            con.getResponse().body = Slice(respObj.ToString());
            return ERROR_READ_FAIL;
        }
        return ERROR_NONE;
    };

    if (parseNetConfig("interface_id", netConfig.m_sInterfaceId) != ERROR_NONE) {
        return;
    }
    if (parseNetConfig("dhcp", netConfig.m_sDhcp) != ERROR_NONE) {
        return;
    }
    if (parseNetConfig("ip", netConfig.m_sIp) != ERROR_NONE) {
        return;
    }
    if (parseNetConfig("mask", netConfig.m_sNetmask) != ERROR_NONE) {
        return;
    }
    if (parseNetConfig("gateway", netConfig.m_sGateway) != ERROR_NONE) {
        return;
    }

    int status;
    if (!reqContentParser.Get("status", status)) {
        status = -1;
    }

    //将获取到的配置值写进系统
    string text = "";
    string result = "";
    NetManager netManager;
    int cur_status = netManager.GetBondStatus();
    result = netManager.setNetConfig(netConfig, status) == ERROR_NONE ? "成功" : "失败";
    if (status >= 0 && status != cur_status) {
        text = "更改网络及bond状态";
    } else {
        text = "更改网络";
    }

    OpLog::Instance()->writeOpLog("admin", "系统配置", "网络", getClientIp(con), text, result, netConfig.m_sInterfaceId);
    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
    return;
}

void getHardwareConfigHandler(const HttpConnPtr &con) {
    CJsonObject respObj;

    auto comIoManager = ComIoManager::GetInstance();
    if (comIoManager->readComAiModesFromFile() != ERROR_NONE) {
        Errorf("read com ai modes failed");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    CJsonObject dataObj;
    dataObj.AddEmptySubArray("com");
    auto genComArray = [&](const string &comName) {
        CJsonObject tempObj;
        tempObj.Set("com", comName);
        tempObj.Set("mode", comIoManager->readComMode(comName));

        dataObj["com"].Add(tempObj);
    };

    genComArray("COM1");
    genComArray("COM2");

    dataObj.AddEmptySubArray("io");
    auto addIoArray = [&](const string &ai) {
        string temp_mode;
        CJsonObject tempObj;

        tempObj.Set("io", ai);
        tempObj.Set("mode", comIoManager->aiMode(ai));

        dataObj["io"].Add(tempObj);
    };

    addIoArray("AI1");
    addIoArray("AI2");
    addIoArray("AI3");
    addIoArray("AI4");

    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

void setHardwareConfigHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    E_ERROR err_code;
    CJsonObject respObj;

    CJsonObject reqContentParser(content);

    auto comIoManager = ComIoManager::GetInstance();
    comIoManager->readComAiModesFromFile();

    map<string, string> mapCom2Status;
    mapCom2Status["COM1"] = comIoManager->readComMode("COM1");
    mapCom2Status["COM2"] = comIoManager->readComMode("COM2");
    mapCom2Status["AI1"] = comIoManager->aiMode("AI1");
    mapCom2Status["AI2"] = comIoManager->aiMode("AI2");
    mapCom2Status["AI3"] = comIoManager->aiMode("AI3");
    mapCom2Status["AI4"] = comIoManager->aiMode("AI4");

    auto parseValue = [&](const string &content, const string &ioType, string &ioName, string &mode) {
        CJsonObject tempParser(content);
        if (!tempParser.Get(ioType, ioName)) {
            Errorf("setHardwareConfigHandler, not found com");
            con.getResponse().setStatus(400, "not found com");
            respObj.SetFail(ERROR_PARAM_ERROR);
            con.getResponse().body = Slice(respObj.ToString());
            return ERROR_READ_FAIL;
        }
        ioName = toUpper(ioName);
        if (!tempParser.Get("mode", mode)) {
            Errorf("setHardwareConfigHandler, not found mode");
            con.getResponse().setStatus(400, "not found com mode");
            respObj.SetFail(ERROR_PARAM_ERROR);
            con.getResponse().body = Slice(respObj.ToString());
            return ERROR_READ_FAIL;
        }

        return ERROR_NONE;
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
            if (parseValue(comObj.ToString(), "com", com, mode) != ERROR_NONE) {
                string temp = "get com mode fail(" + com + ":" + mode + ")";
                Errorf(temp.c_str());
                respObj.SetFail(ERROR_PARAM_ERROR);
                con.getResponse().body = Slice(respObj.ToString());
                return;
            }

            if (mapCom2Status[com] != mode) {
                change_log += com + "更改为" + (mode != "0" ? "RS485" : "RS232") + "; ";
                if (comIoManager->ChangeComMode(com, mode) != ERROR_NONE) {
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
            if (parseValue(ioObj.ToString(), "io", ai, mode) != ERROR_NONE) {
                string temp = "get ai mode fail(" + ai + ":" + mode + ")";
                Errorf(temp.c_str());
                respObj.SetFail(ERROR_PARAM_ERROR);
                con.getResponse().body = Slice(respObj.ToString());
                return;
            }
            if (mapCom2Status[ai] != mode) {
                change_log += ai + "更改为" + (mode == "0" ? "电压型" : "电流型") + "; ";
                if (comIoManager->writeAiMode(ai, mode) != ERROR_NONE) {
                    Errorf("setHardwareConfigHandler, write io mode fail");
                }
            }
        }
    } else {
        Errorf("io array len == 0");
    }

    if (change_log.size() > 0) {
        OpLog::Instance()->writeOpLog("admin", "系统配置", "硬件", getClientIp(con), "更改端口模式: " + change_log, "成功", "");
    }

    respObj.SetSucceed();
    con.getResponse().body = Slice(respObj.ToString());
}

void comMsgHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject respObj;

    TtySManager ttySManager;
    if (ttySManager.bindParam(content) != ERROR_NONE) {
        Errorf("comMsgHandler, bindParam fail");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }
    string outputStr;
    E_ERROR ret = ttySManager.send(outputStr);
    CJsonObject dataObj;
    dataObj.Set("send_msg", ttySManager.getSendMsg());
    if (ret == ERROR_NONE) {
        dataObj.Set("recv_msg", outputStr);
        dataObj.Set("tips", "");
    } else if (ret == ERROR_READ_FAIL) {
        dataObj.Set("tips", "timeout");
        dataObj.Set("recv_msg", "");
    } else {
        dataObj.Set("tips", "open " + ttySManager.getCom() + " fail");
        dataObj.Set("recv_msg", "");
    }

    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());

    OpLog::Instance()->writeOpLog("admin", "工程配置", "更新", getClientIp(con), "更新串口参数", "成功", content);
}

void getOperateRecord(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject respObj, dataObj;
    OpLogManager opLogManager(content);
    opLogManager.search(dataObj);

    respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
    con.getResponse().body = Slice(respObj.ToString());
}

void itemsHandler(const HttpConnPtr &con) {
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

void versionHandler(const HttpConnPtr &con) {
    CJsonObject data;
    data.Set(XwebLabel::VERSION, "V300R004C00");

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

void systemInformationHandler(const HttpConnPtr &con) {
    CJsonObject data;
    string sn;
    GetSN(sn);
    data.Set(XwebLabel::SN, sn);

    string hardware = "";
    if (getMachineType() == "RBC02") {
        hardware = "彩虹C02";
    } else if (getMachineType() == "RBA02") {
        hardware = "彩虹A02";
    } else {
        Errorf("wrong hardware info");
    }
    string au_version = getenv("AU_VERSION");
    string product = getenv("PRODUCT");

    data.Set(XwebLabel::HARDWARE, hardware);
    data.Set(XwebLabel::PRODUCT, product);
    data.Set(XwebLabel::VERSION, au_version);

    string result = "";
    writeSystemCmdWithResultOriginal("df -k", result);

    vector<string> lineStr;
    lineStr = splitString(result, "\n");
    data.AddEmptySubArray("blocks");

    for (string &line : lineStr) {
        vector<string> tempV;
        tempV = splitString(line, " ");
#ifdef ARMV5_GLIBC
        if (tempV.size() >= 6) {
            if (tempV[5].find("/home") != string::npos) {
                CJsonObject tmpobj;
                tmpobj.Set("name","home");
                tmpobj.Set("description","主分区");
                tmpobj.Set(XwebLabel::SIZE, formatBlockSize(tempV[1],"M"));
                tmpobj.Set(XwebLabel::USED, formatBlockSize(tempV[2],"M"));
                tmpobj.Set(XwebLabel::AVAILABLE, formatBlockSize(tempV[3],"M"));
                data["blocks"].Add(tmpobj);
            }

            if (tempV[5].find("/media/mmcblk0p1") != string::npos) {
                CJsonObject tmpobj;
                tmpobj.Set("name","mnt");
                tmpobj.Set("description","TF卡");
                tmpobj.Set(XwebLabel::SIZE, formatBlockSize(tempV[1],"M"));
                tmpobj.Set(XwebLabel::USED, formatBlockSize(tempV[2],"M"));
                tmpobj.Set(XwebLabel::AVAILABLE, formatBlockSize(tempV[3],"M"));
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
        }
#endif
    }

    CJsonObject respObj;
    respObj.SetSucceedWithData(XwebLabel::DATA, data);

    con.getResponse().body = Slice(respObj.ToString());
}

void systemTimeSyncHandler(const HttpConnPtr &con) {
    string content = con.getRequest().getBody().toString();
    CJsonObject respObj;
    CJsonObject reqContentParser(content);

    S_NtpInfo ntpInfo;
    if (!reqContentParser.Get("time_server", ntpInfo.time_server)) {
        Errorf("setSysTimeHandler, not found time_server");
        setResponse(con, HTTP_BAD_REQUEST, "time_server null");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    if (!reqContentParser.Get("auto_update", ntpInfo.auto_update)) {
        Errorf("setSysTimeHandler, not found auto_update");
        setResponse(con, HTTP_BAD_REQUEST, "auto_update null");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    if (!reqContentParser.Get("now_update", ntpInfo.now_update)) {
        Errorf("setSysTimeHandler, not found now_update");
        setResponse(con, HTTP_BAD_REQUEST, "now_update, null");
        respObj.SetFail(ERROR_PARAM_ERROR);
        con.getResponse().body = Slice(respObj.ToString());
        return;
    }

    bool bSyncSuccess = false;
    string strResult;
    string strCmd = "";
    string strOperatorLog;
    strCmd = "/bin/touch /xbrother/app/xtemplate/crond/root";
    writeSystemCmdWithoutResult(strCmd);

    if (!ntpInfo.auto_update && !ntpInfo.now_update) {
        // 非手动更新也非自动更新，则应只取消自动同步配置
        //不勾选 删除 定时任务
        strCmd = "sed -i '/sync_time.sh/d'  /xbrother/app/xtemplate/crond/root";
        writeSystemCmdWithoutResult(strCmd);
        string autoUpdate = "0";
        strCmd = "sed -i -e 's/AUTO_UPDATE=.*/AUTO_UPDATE=" + autoUpdate + "/g'  /xbrother/app/xtemplate/sync_time.sh";
        writeSystemCmdWithoutResult(strCmd);

        bSyncSuccess = true;
        strOperatorLog = "清空时间同步";
    } else {
        strCmd = "sed -i -e 's/NTP_SERVER=.*/NTP_SERVER=" + ntpInfo.time_server + "/g'  /xbrother/app/xtemplate/sync_time.sh";
        writeSystemCmdWithoutResult(strCmd);
        if (ntpInfo.auto_update) {
            //勾选自动同步 写入定时同步任务
            string autoUpdate = "1";
            strCmd = "sed -i -e 's/AUTO_UPDATE=.*/AUTO_UPDATE=" + autoUpdate + "/g'  /xbrother/app/xtemplate/sync_time.sh";
            writeSystemCmdWithoutResult(strCmd);
            strCmd = "echo  '0,15,30,45 * * * * /bin/sh /xbrother/app/xtemplate/sync_time.sh' > /xbrother/app/xtemplate/crond/root";
            writeSystemCmdWithoutResult(strCmd);
        }
        //立即同步
#ifdef ARMV5_GLIBC
        strCmd= "/usr/bin/ntpdate -b "+ ntpInfo.time_server+" && hwclock -uw";
#else
        strCmd = "/usr/bin/ntpdate -b " + ntpInfo.time_server + " && hwclock -w";
#endif
        writeSystemCmdWithResultNoEndl(strCmd, strResult);
        if (strResult.find("step time server") != string::npos) {
            bSyncSuccess = true;
            strCmd = "sed -i -e 's/UPDATE_STATUS=.*/UPDATE_STATUS=1/g' /xbrother/app/xtemplate/sync_time.sh";
            writeSystemCmdWithoutResult(strCmd);
        } else {
            bSyncSuccess = false;
            strCmd = "sed -i -e 's/UPDATE_STATUS=.*/UPDATE_STATUS=0/g' /xbrother/app/xtemplate/sync_time.sh";
            writeSystemCmdWithoutResult(strCmd);
        }
        strCmd = "sed -i -e 's/LAST_UPDATE=.*/LAST_UPDATE=" + GetSystemTime() + "/g'  /xbrother/app/xtemplate/sync_time.sh";
        writeSystemCmdWithoutResult(strCmd);
        strOperatorLog = "时间同步";
    }
    if (bSyncSuccess) {
        OpLog::Instance()->writeOpLog("admin", "系统配置", "时间", getClientIp(con), strOperatorLog, "成功", "");
        respObj.SetSucceed();
        con.getResponse().body = Slice(respObj.ToString());
    } else {
        OpLog::Instance()->writeOpLog("admin", "系统配置", "时间", getClientIp(con), strOperatorLog, "失败", "");
        respObj.SetFail(ERROR_NTP_UPDATE_FAIL);
        con.getResponse().body = Slice(respObj.ToString());
    }
}
