#include <fstream>

#include "default_config.h"
#include "oplog/oplog.h"
#include "server_config.h"
using namespace handy;
void northConfigHandler(const handy::HttpConnPtr& con) {
  CJsonObject respObj;
  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  if (!respObj.ParseFile(globalCfg["file_north_config"])) {
    if (!respObj.Parse(northConfigDefault)) {
      Errorf("north config parse any exist json failed!");
      respObj.SetFail(-99, "找不到北向配置");
    }
  }
  con.getResponse().body = Slice(respObj.ToString());
}

//导入北向插件包
void northConfigImportHandler(const handy::HttpConnPtr& con) {
  /*
      tar包：xxx.tar
      |-- mainfest.json 插件包描述文件
      |-- alp-driver.json schema样式和协议详细信息等
      |-- libxxx_driver.so 驱动脚本
      |-- xxx.json与其他文件：移动到north/xxx/文件夹中
  */

  HttpRequest& req = con.getRequest();
  HttpResponse& resp = con.getResponse();

  auto contentType = req.getHeader("content-type");
  string boundary = contentType.substr((int)contentType.find("boundary=") +
                                       strlen("boundary="));
  MultiPartParser multiPartParser(boundary);
  multiPartParser.Bind(req.getBody().toString());

  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  CJsonObject respObj;
  do {
    bool restartXboard = false;
    for (int i = 0; i < multiPartParser.PartCount(); i++) {
      CJsonObject mainfestObj;
      // 0--预处理文件
      {
        PartParser* parser = multiPartParser.GetPartParser(i);
        File::Write("/tmp/north_tmp.tar", parser->Content());
        Shell::ExecCmdWithoutResult("mkdir /tmp/north_tmp");
        string tarResult;
        Shell::ExecCmdWithResultOriginal(
            "tar -xvf /tmp/north_tmp.tar -C /tmp/north_tmp", tarResult);
        //检查文件是否都存在
        if (tarResult.find("mainfest.json") == string::npos) {
          respObj.SetFail(-99, "插件包描述文件缺失");
          break;
        }
        if (!mainfestObj.ParseFile("/tmp/north_tmp/mainfest.json")) {
          Errorf("/tmp/north_tmp/mainfest.json parse failed");
          respObj.SetFail(-99, "插件包描述文件解析失败");
          break;
        }
      }
      // 1--检查文件
      // ps: northName-xboard使用的北向名称
      string northName, libName, descName, needVersion;
      mainfestObj.Get("name", northName);
      mainfestObj.Get("shared_library", libName);
      mainfestObj.Get("description", descName);
      mainfestObj.Get("au_version", needVersion);
      if (libName.empty() || descName.empty()) {
        respObj.SetFail(-99, "插件包描述文件不完整");
        break;
      }
      if (!file::fileExists("/tmp/north_tmp/" + libName)) {
        respObj.SetFail(-99, "插件包动态库缺失");
        break;
      }
      if (!needVersion.empty() && !SupportVersion(needVersion)) {
        respObj.SetFail(-99, "暂不支持的插件版本:" + needVersion);
        break;
      }
      CJsonObject tempObj;
      string temp;
      if (mainfestObj.Get("config", tempObj)) {
        //有待检查的配置文件，检查配置文件是否存在
        for (int i = 0, n = tempObj.GetArraySize(); i < n; ++i) {
          tempObj.Get(i, temp);
          if (!file::fileExists("/tmp/north_tmp/" + temp)) {
            respObj.SetFail(-99, "插件包配置文件" + temp + "缺失");
            Shell::ExecCmdWithoutResult("rm -r /tmp/north_tmp*");
            resp.body = Slice(respObj.ToString());
            return;
          }
        }
      }
      //执行预处理指令
      if (mainfestObj["commands"].Get("prepare", temp)) {
        if (system(temp.c_str()) != 0) {
          respObj.SetFail(-99, "执行预处理指令 " + temp + " 失败");
          Shell::ExecCmdWithoutResult("rm -r /tmp/north_tmp*");
          resp.body = Slice(respObj.ToString());
          return;
        }
      }
      //执行常规指令
      if (mainfestObj["commands"].Get("regular", temp)) system(temp.c_str());

      string descPath = "/tmp/north_tmp/" + descName;
      // 2-- 合并配置
      CJsonObject alpObj, schemaObj;
      if (!alpObj.ParseFile(descPath)) {
        respObj.SetFail(-99, "协议配置文件解析失败");
        break;
      }
      alpObj.Get("uiSchema", schemaObj);
      // ps: name-web使用的北向名称
      string name, title;
      alpObj.Get("name", name);
      alpObj.Get("title", title);
      schemaObj.Add("name", name);
      schemaObj.Add("title", title);

      CJsonObject northCfgObj;
      if (!northCfgObj.ParseFile(globalCfg["file_north_config"])) {
        if (!northCfgObj.Parse(northConfigDefault)) {
          Errorf("north config parse any exist json failed!");
        }
      }
      //如果已有该north配置，将其删除
      for (int i = 0, n = northCfgObj["norths"].GetArraySize(); i < n; i++) {
        string oldName;
        northCfgObj["norths"][i].Get("name", oldName);
        if (oldName == name) {
          northCfgObj["norths"].Delete(i);
          restartXboard = true;
          break;
        }
      }
      northCfgObj["norths"].Add(schemaObj);
      northCfgObj.SaveFile(globalCfg["file_north_config"]);
      // 3-- 移动文件
      //移动库文件 TODO如果libName与xboard的北向配置不相同，使用xboard配置的名称
      Shell::ExecCmdWithoutResult("mv /tmp/north_tmp/" + libName + " " +
                                  globalCfg["dir_libs"]);
      //移动剩余配置文件
      Shell::ExecCmdWithoutResult("mv /tmp/north_tmp " +
                                  globalCfg["dir_norths"] + "/" + name);
      //执行清理指令
      if (mainfestObj["commands"].Get("clean", temp)) system(temp.c_str());

      OpLog::Instance()->WriteOpLog("admin", "工程配置->北向连接", "新增配置",
                                    getClientIp(con), "新增" + northName,
                                    "成功");
      respObj.SetSucceed();
    }
    // 4-- 假如是修改北向配置，通知xboard重启
    if (restartXboard) system("killall -9 xboard.v2");

  } while (0);
  Shell::ExecCmdWithoutResult("rm -r /tmp/north_tmp*");
  resp.body = Slice(respObj.ToString());
}

//删除北向插件包，包含所有北向的schema、配置文件和动态库
void northConfigDeleteHandler(const handy::HttpConnPtr& con) {
  HttpRequest& req = con.getRequest();
  HttpResponse& resp = con.getResponse();
  CJsonObject respObj;
  do {
    bool restartXboard = false;
    const string& targetName = req.args["name"];
    unordered_map<string, string> globalCfg;
    JsonConfig::Inst()->GetModule("global", globalCfg);
    string targetDir = globalCfg["dir_norths"] + "/" + targetName;
    string mainfestPath = targetDir + "/mainfest.json";
    CJsonObject mainfestObj;
    if (!mainfestObj.ParseFile(mainfestPath)) {
      Errorf("%s not found, skip delete target north: %s", mainfestPath,
             targetName);
      respObj.SetFail(-99, "找不到配置，可能已删除");
      break;
    }
    //删除schema
    CJsonObject northCfgObj;
    if (!northCfgObj.ParseFile(globalCfg["file_north_config"])) {
      Errorf("%s parse failed, skip delete target north: %s",
             globalCfg["file_north_config"], targetName);
      respObj.SetFail(-99, "找不到配置，可能已删除");
      break;
    }
    for (int i = 0, n = northCfgObj["norths"].GetArraySize(); i < n; i++) {
      string oldName;
      northCfgObj["norths"][i].Get("name", oldName);
      if (oldName == targetName) {
        northCfgObj["norths"].Delete(i);
        northCfgObj.SaveFile(globalCfg["file_north_config"]);
        restartXboard = true;
        break;
      }
    }
    string libName;
    mainfestObj.Get("shared_library", libName);
    Shell::ExecCmdWithoutResult("rm " + globalCfg["dir_libs"] + "/" + libName);
    Shell::ExecCmdWithoutResult("rm -r " + targetDir);
    if (restartXboard) system("killall -9 xboard.v2");
    respObj.SetSucceed();
  } while (0);

  resp.body = Slice(respObj.ToString());
}