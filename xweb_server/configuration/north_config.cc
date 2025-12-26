#include <cinatra.hpp>
#include <fstream>

#include "cmdb/cmdb_manager.h"
#include "default_config.h"
#include "oplog/oplog.h"
#include "server_config.h"

#define NORTH_TEMP_PATH "/xbrother/north_tmp/"

using namespace handy;
using defer = std::shared_ptr<void>;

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

  //如果有需要动态配置默认值的(dynamicDefault为true)，请求xboard填充默认值
  // PS:该动态默认值请求不多，一台AU02最多一个需要动态默认参数的北向
  auto& northArray = respObj["norths"];
  for (int i = 0, n = northArray.GetArraySize(); i < n; ++i) {
    bool dynamicDefault = false;
    auto& tempNorth = northArray[i];
    if (tempNorth.Get("dynamicDefault", dynamicDefault) && dynamicDefault) {
      //直接使用northName作为protocol参数，要求xboard同时兼容protocol
      string northName;
      if (!tempNorth.Get("northName", northName)) continue;
      auto cli = cinatra::client_factory::instance().new_client();
      string uri =
          "http://" + CmdbManager::Instance()->GetXboardIP() +
          "/api/v2/configs/xbroker/xnorth/advanced?protocol=" + northName +
          "&action=dynamicDefault";
      cinatra::response_data resp = cli->post(uri, "", 10);
      //默认值来源
      CJsonObject defaultValues;
      if (resp.status == 200 && resp.resp_body.size() > 0 &&
          defaultValues.Parse(resp.resp_body.data())) {
        //需要填充默认值的properties
        auto& northProperties = tempNorth["schema"]["properties"];
        for (const string& vKey : defaultValues.GetKeyList()) {
          //充分信任 默认值中的键值对一定存在于schema中
          northProperties[vKey].Set("default", defaultValues[vKey]);
        }
      }
      cli->close();
    }
    //断点续传默认值由是否存在TF卡决定
    std::string northName;
    tempNorth.Get("northName", northName);
    bool isTF = CheckTF();
    if (northName == "MqttNorth" &&
        (isTF || System::GetMachineType() == "RBC02-PRO")) {
      tempNorth["schema"]["properties"]["continueTimeObj"]["properties"]
               ["breakPoint"]
                   .Replace("default", true, true);
      if (!isTF) {
        tempNorth["schema"]["properties"]["continueTimeObj"]["properties"]
                 ["continueTime"]
                     .Replace("default", 3);
      }
    }
  }
  con.getResponse().body = Slice(respObj.ToString());
}

//导入北向插件包
void northConfigImportHandler(const handy::HttpConnPtr& con) {
  /*
      tar包：xxx.tar
      |-- armv5处理器架构命名文件夹名,向前匹配
          |-- mainfest.json 插件包描述文件
          |-- uiSchema.json 插件配置文件，schema样式和协议详细信息等
          |-- libxxx_driver.so 驱动脚本
          |-- 其他配置文件：移动到north/xxx/文件夹中
  */

  HttpRequest& req = con.getRequest();
  HttpResponse& resp = con.getResponse();

  CJsonObject respObj;
  defer _{nullptr, [&](auto&&) {
            resp.body = Slice(respObj.ToString());
            malloc_trim(0);
          }};
  {
    // 0--解压文件
    string tempDir = NORTH_TEMP_PATH;
    {
      auto freeDiskSpaceMB = System::AvalableDiskSpace("/home", 'M');
      float needSpaceMB = (req.getBody().size() >> 20) * 2.5;
      if (freeDiskSpaceMB < needSpaceMB) {
        respObj.SetFail(-99, "剩余磁盘空间不足");
        Errorf("mount /home free: %f Mb, while northConfigImport need: %f Mb",
               freeDiskSpaceMB, needSpaceMB);
        return;
      }
      //直接将二进制流写入文件
      File::Write("/xbrother/north_tmp.tar", req.getBody().toString());
      Shell::ExecCmdWithoutResult("mkdir -p " + tempDir);
      string hostArch, tarDirsStr;
      Shell::ExecCmdWithResultNoEndl("arch", hostArch);
      //解压并查找列出目录
      string tarcmd = "tar -xvf /xbrother/north_tmp.tar -C " + tempDir +
                      " |grep \"/$\" |awk -F\"/\" '{print $1}' ";
      Shell::ExecCmdWithResultOriginal(tarcmd, tarDirsStr);
      if (tarDirsStr.empty()) {
        respObj.SetFail(-99, "非法的插件包格式");
        Shell::ExecCmdWithoutResult("rm -rf /xbrother/north_tmp*");
        return;
      }
      auto tarDirs = String::Split(tarDirsStr, "\n");
      string targetTarDir;
      for (const auto& tarDir : tarDirs) {
        if (hostArch.substr(0, tarDir.size()) == tarDir) {
          targetTarDir = tarDir;
          break;
        }
        if ((hostArch.substr(0, tarDir.size()).find("armv7") !=
             std::string::npos) &&
            (tarDir.find("armv5") != std::string::npos)) {
          targetTarDir = tarDir;
          break;
        }
      }
      if (targetTarDir.empty()) {
        do {
          if (String::ToLower(hostArch) == "aarch64") {
            //如果是aarch64架构，允许向下兼容找arm的安装包
            for (const auto& tarDir : tarDirs) {
              if (tarDir.substr(0, 3) == "arm") {
                targetTarDir = tarDir;
                break;
              }
              if ((hostArch.substr(0, tarDir.size()).find("armv7") !=
                  std::string::npos) &&
                 (tarDir.find("armv5") != std::string::npos)) {
                targetTarDir = tarDir;
                break;
              }
            }
            if (!targetTarDir.empty()) break;
          };
          respObj.SetFail(-99, "找不到目标架构 " + hostArch + " 可用的安装包");
          Shell::ExecCmdWithoutResult("rm -rf /xbrother/north_tmp*");
          return;
        } while (0);
      }
      tempDir = tempDir + targetTarDir + "/";
      Shell::ExecCmdWithoutResult("rm /xbrother/north_tmp.tar");
    }
    //函数退出前删除临时目录
    defer __{nullptr, [&](auto&&) {
               Shell::ExecCmdWithoutResult("rm -rf /xbrother/north_tmp");
             }};

    // 1--检查各项文件
    CJsonObject mainfestObj;
    //插件包描述文件
    string mainfestPath = tempDir + "mainfest.json";
    if (access(mainfestPath.c_str(), F_OK) != 0) {
      Errorf("mainfest.json file: %s not exist", mainfestPath);
      respObj.SetFail(-99, "找不到插件包描述文件");
      return;
    }
    if (!mainfestObj.ParseFile(mainfestPath)) {
      Errorf("mainfest.json file: %s parse failed", mainfestPath);
      respObj.SetFail(-99, "插件包描述文件解析失败");
      return;
    }

    string northName, libName, UIFile, needVersion;
    mainfestObj.Get("northName", northName);
    mainfestObj.Get("sharedLibrary", libName);
    mainfestObj.Get("uiSchema", UIFile);
    mainfestObj.Get("minPlatformVersion", needVersion);
    Warnf(
        "import north name: %s, shared library name: %s,"
        " uiSchema file name: %s minimum platform version: %s",
        northName, libName, UIFile, needVersion);

    if (northName.empty() || libName.empty() || UIFile.empty()) {
      respObj.SetFail(-99, "插件包描述文件不完整");
      return;
    }
    string temp = tempDir + libName;
    if (access(temp.c_str(), F_OK) != 0) {
      respObj.SetFail(-99, "插件包动态库缺失");
      return;
    }
    UIFile = tempDir + UIFile;
    if (access(UIFile.c_str(), F_OK) != 0) {
      respObj.SetFail(-99, "插件配置文件缺失");
      return;
    }

    if (!needVersion.empty() && !SupportVersion(needVersion)) {
      respObj.SetFail(-99, "暂不支持的平台版本:" + needVersion);
      return;
    }
    CJsonObject commandsObj, tempObj;
    bool withCommand = false;
    if (mainfestObj.Get("commands", commandsObj)) withCommand = true;
    vector<string> configFiles;
    if (mainfestObj.Get("configs", tempObj)) {
      string configFilePath;
      //有待检查的配置文件，检查配置文件是否存在
      for (int i = 0, n = tempObj.GetArraySize(); i < n; ++i) {
        tempObj.Get(i, temp);
        configFilePath = tempDir + temp;
        if (!file::fileExists(configFilePath)) {
          respObj.SetFail(-99, "插件包自定义配置文件" + temp + "缺失");
          return;
        }
        configFiles.emplace_back(configFilePath);
      }
    }
    // 2--执行条件指令
    if (withCommand && commandsObj.Get("require", tempObj)) {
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
        if (Shell::ExecCmdWithResultNoEndl(temp, tempResult)) {
          if (tempResult.empty() || tempResult[0] != '1') {
            cmdFailed = true;
          }
        }
      } else {
        respObj.SetFail(-99, "未知的预处理指令类型： " + temp);
        return;
      }
      if (cmdFailed) {
        respObj.SetFail(-99, "执行条件指令 " + temp + " 失败");
        return;
      }
    }
    // 3--执行预处理指令
    if (withCommand && commandsObj.Get("prepare", temp)) system(temp.c_str());
    // 4-- 合并配置
    CJsonObject schemaObj;
    if (!schemaObj.ParseFile(UIFile)) {
      respObj.SetFail(-99, "插件配置文件解析失败");
      return;
    }
    // ps: northName为xboard配置的北向名称，用作接口调用参数
    string title, version;
    schemaObj.Get("northName", northName);
    schemaObj.Get("title", title);
    schemaObj.Get("version", version);
    if (northName.empty() || title.empty() || version.empty()) {
      respObj.SetFail(-99, "插件配置文件缺失关键key");
      Errorf("north uiSchema.json get northName:%s, title:%s, version:%s",
             northName, title, version);
      return;
    }
    unordered_map<string, string> globalCfg;
    JsonConfig::Inst()->GetModule("global", globalCfg);
    CJsonObject northCfgObj;
    if (!northCfgObj.ParseFile(globalCfg["file_north_schema"])) {
      if (!northCfgObj.Parse(northConfigDefault)) {
        Errorf("north config parse any exist json failed!");
        //应当认为是不可能发生的错误
        respObj.SetFail(-99, "内置北向配置解析失败");
        return;
      }
    }
    bool isUpdate = false;
    //配置文件目录
    string protocolNorthDir = globalCfg["dir_norths"] + "/" + northName;
    string errMsg;
    try {
      //检查northschema,如果已有该north配置： 导入新版-替换；导入旧版-报错
      for (int i = 0, n = northCfgObj["norths"].GetArraySize(); i < n; i++) {
        northCfgObj["norths"][i].Get("northName", temp);
        if (temp == northName) {
          //检查版本，不允许回退
          if (northCfgObj["norths"][i].Get("version", temp)) {
            if (String::BigDataCompare(version, temp, ".") < 0) {
              respObj.SetFail(-99, "插件包" + title + version + "版本过低");
              return;
            }
          }
          northCfgObj["norths"].Delete(i);
          isUpdate = true;
          break;
        }
      }
      //检查是否有schema中没有但对应北向目录下有配置的（来自备份还原
      if (!isUpdate) {
        if (tempObj.ParseFile(protocolNorthDir + "/mainfest.json") &&
            tempObj.Get("version", temp)) {
          if (String::BigDataCompare(version, temp, ".") < 0) {
            respObj.SetFail(-99,
                            "系统中存在更高版本" + title + temp + "的配置");
            return;
          } else {
            errMsg = "已继承尚未使用的" + title + temp + "插件配置\n";
          }
        }
      }
      northCfgObj["norths"].Add(schemaObj);
      northCfgObj.SaveFile(globalCfg["file_north_schema"]);
    } catch (const std::exception& e) {
      respObj.SetFail(-99, "协议配置更新失败");
      Errorf("north config update failed! %s", e.what());
      return;
    }

    // 5-- 移动文件
    //移动库文件 TODO如果libName与xboard的北向配置不相同，使用xboard配置的名称

    //如果是新增的插件,将desc.json写入到norths.json中
    {
      CJsonObject descObj, northsObj;
      std::string descPath = tempDir + "desc.json";
      auto fileNorths = globalCfg["file_norths"];
      if (descObj.ParseFile(descPath) && descObj.Get("name", temp) &&
          northsObj.ParseFile(fileNorths)) {
        auto& northsArray = northsObj["norths"];
        std::string currNorthName;
        for (int j = 0; j < northsArray.GetArraySize(); j++) {
          northsArray.Get("name", currNorthName);
          if (temp == currNorthName) {
            northsArray.Delete(j);
            break;
          }
        }
        northsArray.Add(descObj);
        northsObj.SaveFile(fileNorths);
        Warnf("update %s to %s success", descPath, fileNorths);
      }
    }

    string cmddd = "mv " + tempDir + libName + " " + globalCfg["dir_libs"];
    Shell::ExecCmdWithoutResult(cmddd);

    if (access(protocolNorthDir.c_str(), F_OK) != 0) {
      Shell::ExecCmdWithoutResult("mkdir -p " + protocolNorthDir);
      Warnf("create north dir: %s", protocolNorthDir);
    }
    //必须移动的：安装文件、UI文件
    Shell::ExecCmdWithoutResult("mv " + mainfestPath + " " + UIFile + " " +
                                protocolNorthDir);
    //必须移动的配置文件:latest下的配置文件
    temp = tempDir + "latest";
    if (access(temp.c_str(), F_OK) == F_OK) {
      temp = "mv -f " + temp + "/* " + protocolNorthDir;
      Warnf("execute cmd: %s", temp);
      Shell::ExecCmdWithoutResult(temp);
    }
    //没有才移动的:configs指定的配置文件
    temp = "mv -n ";
    for (const string& configFile : configFiles) {
      temp += configFile + " ";
    }
    temp += protocolNorthDir;
    Warnf("execute cmd: %s", temp);
    Shell::ExecCmdWithoutResult(temp);
    // 6--执行清理指令
    if (withCommand && commandsObj.Get("clean", temp)) system(temp.c_str());
    temp = isUpdate ? "更新插件" : "导入插件";
    OpLog::Instance()->WriteOpLog("admin", "工程配置->北向连接", temp,
                                  getClientIp(con), temp + northName + version,
                                  "成功");
    // 6--修改了动态库，xboard需要重启
    Warnf("north config update, restart xboard");
    if (!RestartXboard()) {
      errMsg += "导入成功，但重启采集失败\n建议在后台手动重启并清除浏览器缓存";
    } else {
      errMsg += "导入成功,建议在采集自动重启后清除缓存";
    }

    respObj.Set("error_code", "00");
    respObj.Set("error_msg", errMsg);
  }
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
    if (!mainfestObj.Get("sharedLibrary", libName) || libName.empty()) {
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
      northCfgObj["norths"][i].Get("northName", oldName);
      if (oldName == targetName) {
        northCfgObj["norths"].Delete(i);
        northCfgObj.SaveFile(globalCfg["file_north_schema"]);
        break;
      }
    }

    Shell::ExecCmdWithoutResult("rm " + globalCfg["dir_libs"] + "/" + libName);
    Shell::ExecCmdWithoutResult("rm -rf " + targetDir);
    if (!RestartXboard()) {
      Errorf("restart xboard.v2 when delete %s failed!", targetName);
    }
    respObj.SetSucceed();
  } while (0);

  resp.body = Slice(respObj.ToString());
}

bool CheckTF() {
  FILE* pp = popen("cat /proc/mounts | grep \"/media/mmcblk\"", "r");
  if (!pp) {
    Errorf("SetOption openFile Failed");
    return false;
  } else {
    char tmp[1024];
    if (fgets(tmp, sizeof(tmp), pp) != NULL) {
      Infof("CheckTF, TF Card:%s", tmp);
    } else {
      Infof("CheckTF, None TF Card ");
      pclose(pp);
      return false;
    }
  }
  pclose(pp);
  return true;
}