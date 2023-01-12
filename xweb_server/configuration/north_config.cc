#include <fstream>

#include "default_config.h"
#include "oplog/oplog.h"
#include "server_config.h"

#define NORTH_TEMP_PATH "/tmp/north_tmp/"

using namespace handy;
void northConfigHandler(const handy::HttpConnPtr& con) {
  CJsonObject respObj;
  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  if (!respObj.ParseFile(globalCfg["file_north_schema"])) {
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
    int packageNum = multiPartParser.PartCount();
    if (packageNum < 1) {
      respObj.SetFail(-99, "无法识别的插件包内容");
      Errorf("northConfigImport recv package: %s", req.getBody().toString());
      resp.body = Slice(respObj.ToString());
      return;
    }
    bool updateSuccessFlag = false;
    for (int i = 0; i < packageNum; i++) {
      CJsonObject mainfestObj;
      //各项配置文件
      vector<string> configFiles;
      // 0--预处理文件
      {
        PartParser* parser = multiPartParser.GetPartParser(i);
        if (parser->FileName().empty()) {
          //传进来的formdata或者是这个Parser有bug，会导致含有空的body
          if (i > 0) {
            break;  //一个body为空就后面的都为空，直接退出
          } else {
            respObj.SetFail(-99, "无法识别的插件包内容");
            Errorf("northConfigImport recv package: %s",
                   req.getBody().toString());
            resp.body = Slice(respObj.ToString());
            return;
          }
        }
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
        configFiles.emplace_back("/tmp/north_tmp/mainfest.json");
      }
      // 1--检查各项文件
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
      if (!file::fileExists(NORTH_TEMP_PATH + libName)) {
        respObj.SetFail(-99, "插件包动态库缺失");
        break;
      }
      if (!needVersion.empty() && !SupportVersion(needVersion)) {
        respObj.SetFail(-99, "暂不支持的插件版本:" + needVersion);
        break;
      }
      CJsonObject commandsObj, tempObj;
      bool withCommand = false;
      if (mainfestObj.Get("commands", commandsObj)) withCommand = true;
      string temp;
      if (mainfestObj.Get("config", tempObj)) {
        string configFilePath;
        //有待检查的配置文件，检查配置文件是否存在
        for (int i = 0, n = tempObj.GetArraySize(); i < n; ++i) {
          tempObj.Get(i, temp);
          configFilePath = NORTH_TEMP_PATH + temp;
          if (!file::fileExists(configFilePath)) {
            respObj.SetFail(-99, "插件包配置文件" + temp + "缺失");
            Shell::ExecCmdWithoutResult("rm -r /tmp/north_tmp*");
            resp.body = Slice(respObj.ToString());
            return;
          }
          configFiles.emplace_back(configFilePath);
        }
      }
      // 2--执行条件指令
      if (withCommand && commandsObj.Get("premise", tempObj)) {
        tempObj.Get("type", temp);
        bool cmdFailed = false;
        if (temp == "shell") {
          tempObj.Get("command", temp);
          if (system(temp.c_str()) != 0) {
            cmdFailed = true;
          }
        } else if (temp == "expression") {
          tempObj.Get("command", temp);
          string tempResult;
          //执行结果不为1，则执行指令失败
          if (Shell::ExecCmdWithResultOriginal(temp, tempResult)) {
            if (tempResult.empty() || tempResult[0] != '1') {
              cmdFailed = true;
            }
          }
        } else {
          respObj.SetFail(-99, "未知的预处理指令类型： " + temp);
          Shell::ExecCmdWithoutResult("rm -r /tmp/north_tmp*");
          resp.body = Slice(respObj.ToString());
          return;
        }
        if (cmdFailed) {
          respObj.SetFail(-99, "执行条件指令 " + temp + " 失败");
          Shell::ExecCmdWithoutResult("rm -r /tmp/north_tmp*");
          resp.body = Slice(respObj.ToString());
          return;
        }
      }
      // 3--执行预处理指令
      if (withCommand && commandsObj.Get("prepare", temp)) system(temp.c_str());
      // 4-- 合并配置
      string descPath = NORTH_TEMP_PATH + descName;

      CJsonObject alpObj, schemaObj;
      if (!alpObj.ParseFile(descPath)) {
        respObj.SetFail(-99, "协议配置文件解析失败");
        break;
      }
      configFiles.emplace_back(descPath);
      alpObj.Get("uiSchema", schemaObj);
      // ps: name-web使用的北向名称
      string name, title, version;
      alpObj.Get("name", name);
      alpObj.Get("title", title);
      alpObj.Get("version", version);
      if (name.empty() || title.empty() || version.empty()) {
        respObj.SetFail(-99, "协议配置文件缺失关键key");
        Errorf("north alp-driver.json get name:%s, title:%s, version:%s", name,
               title, version);
        break;
      }
      schemaObj.Add("name", name);
      schemaObj.Add("title", title);
      schemaObj.Add("version", version);

      CJsonObject northCfgObj;
      if (!northCfgObj.ParseFile(globalCfg["file_north_schema"])) {
        if (!northCfgObj.Parse(northConfigDefault)) {
          Errorf("north config parse any exist json failed!");
        }
      }
      try {
        //如果已有该north配置： 导入新版-替换；导入旧版-删除
        for (int i = 0, n = northCfgObj["norths"].GetArraySize(); i < n; i++) {
          northCfgObj["norths"][i].Get("name", temp);
          if (temp == name) {
            //检查版本，不允许回退
            if (northCfgObj["norths"][i].Get("version", temp)) {
              if (version.compare(temp) < 0) {
                respObj.SetFail(-99, "该" + title + "已经是更高版本：" + temp);
                Shell::ExecCmdWithoutResult("rm -r /tmp/north_tmp*");
                resp.body = Slice(respObj.ToString());
                return;
              }
            }
            northCfgObj["norths"].Delete(i);
            updateSuccessFlag = true;
            break;
          }
        }
        northCfgObj["norths"].Add(schemaObj);
        northCfgObj.SaveFile(globalCfg["file_north_schema"]);
      } catch (const std::exception& e) {
        respObj.SetFail(-99, "协议配置更新失败");
        Errorf("north config update failed! %s", e.what());
        break;
      }

      // 5-- 移动文件
      //移动库文件 TODO如果libName与xboard的北向配置不相同，使用xboard配置的名称
      Shell::ExecCmdWithoutResult("mv /tmp/north_tmp/" + libName + " " +
                                  globalCfg["dir_libs"]);
      //移动剩余配置文件
      const string& northDir = globalCfg["dir_norths"];
      string protocolNorthDir = northDir + "/" + name;

      if (access(protocolNorthDir.c_str(), F_OK) != 0) {
        if (access(northDir.c_str(), F_OK) != 0) {
          Shell::ExecCmdWithoutResult("mkdir " + northDir);
        }
        Shell::ExecCmdWithoutResult("mkdir " + protocolNorthDir);
        Infof("make north dir: %s", protocolNorthDir);
      }
      temp = "mv ";
      for (const string& configFile : configFiles) {
        temp += configFile + " ";
      }
      temp += globalCfg["dir_norths"] + "/" + name;
      Shell::ExecCmdWithoutResult(temp.c_str());
      // 6--执行清理指令
      if (withCommand && commandsObj.Get("clean", temp)) system(temp.c_str());
      temp = updateSuccessFlag ? "新增" : "更新";
      OpLog::Instance()->WriteOpLog("admin", "工程配置->北向连接",
                                    temp + "配置", getClientIp(con),
                                    temp + northName, "成功");
      respObj.SetSucceed();
    }
    // 6--修改了动态库，xboard需要重启
    Infof("north config update, restart xboard");
    system("killall -9 xboard.v2");

  } while (0);
  Shell::ExecCmdWithoutResult("rm -rf /tmp/north_tmp/*");
  resp.body = Slice(respObj.ToString());
}

//删除北向插件包，包含所有北向的schema、配置文件和动态库
void northConfigDeleteHandler(const handy::HttpConnPtr& con) {
  HttpRequest& req = con.getRequest();
  HttpResponse& resp = con.getResponse();
  CJsonObject respObj;
  do {
    const string& targetName = req.args["name"];
    if (targetName.empty()) {
      respObj.SetFail(-99, "北向名称参数缺失！");
      break;
    }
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
    string libName;
    if (!mainfestObj.Get("shared_library", libName) || libName.empty()) {
      respObj.SetFail(-99, "找不到动态库，可能已删除");
      Errorf("%s not found, check key: \"shared_library\" in mainfest file: %s",
             libName, mainfestPath);
      break;
    }
    //删除schema
    CJsonObject northCfgObj;
    if (!northCfgObj.ParseFile(globalCfg["file_north_schema"])) {
      Errorf("%s parse failed, skip delete target north: %s",
             globalCfg["file_north_schema"], targetName);
      respObj.SetFail(-99, "找不到配置，可能已删除");
      break;
    }
    for (int i = 0, n = northCfgObj["norths"].GetArraySize(); i < n; i++) {
      string oldName;
      northCfgObj["norths"][i].Get("name", oldName);
      if (oldName == targetName) {
        northCfgObj["norths"].Delete(i);
        northCfgObj.SaveFile(globalCfg["file_north_schema"]);
        break;
      }
    }

    Shell::ExecCmdWithoutResult("rm " + globalCfg["dir_libs"] + "/" + libName);
    Shell::ExecCmdWithoutResult("rm -rf " + targetDir);
    system("killall -9 xboard.v2");
    respObj.SetSucceed();
  } while (0);

  resp.body = Slice(respObj.ToString());
}