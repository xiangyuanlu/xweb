#include <time.h>

#include <algorithm>
#include <iostream>

#include "cmdb/cmdb_manager.h"
#include "server_config.h"
#include "template/loadManage.h"

using namespace xbrother;

void protocolListHandler(const HttpConnPtr &con) {
  CJsonObject respObj;
  S_Page page;
  string number = con.getRequest().getArg(XwebLabel::NUMBER);
  if (number.size() == 0) {
    page.number = 1;
  } else {
    page.number = String::DecStringToInt(number);
  }
  string size = con.getRequest().getArg(XwebLabel::SIZE);
  if (size.size() == 0) {
    page.size = 10000;
  } else {
    page.size = String::DecStringToInt(size);
  }

  CJsonObject dataObj;
  dataObj.AddEmptySubArray(XwebLabel::PROTOCOLS);
  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);

  CJsonObject obj;
  if (!obj.ParseFile(globalCfg["file_protocols"])) {
    Errorf("protocolListHandler ParseFile error");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }
  int lenArr = obj["protocols"].GetArraySize();
  int index = (page.number - 1) * page.size;
  for (int i = index; i < lenArr; i++) {
    if ((i - index) >= page.size) break;
    CJsonObject tmpObj;
    obj["protocols"].Get(i, tmpObj);
    dataObj[XwebLabel::PROTOCOLS].Add(tmpObj);
  }
  page.total = lenArr;

  CJsonObject pageObj;
  pageObj.Set(XwebLabel::NUMBER, page.number);
  pageObj.Set(XwebLabel::SIZE, page.size);
  pageObj.Set(XwebLabel::TOTAL, page.total);

  dataObj.Set(XwebLabel::PAGE, pageObj);

  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  con.getResponse().body = Slice(respObj.ToString());
}

bool moveToProtocolPath(std::vector<string> &files, const string &protoPath) {
  int file_cnt = files.size();
  for (int i = 0; i < file_cnt; i++) {
    auto src = String::Replace(
        String::Replace(String::Replace(files[i], "(", "\\("), ")", "\\)"), " ",
        "\\ ");
    string dst = protoPath;
    string cmd = "mv " + src + " " + dst;
    auto r = system(cmd.c_str());
    if (r != 0) {
      Errorf("move fail, cmd:%s", cmd.c_str());
      return false;
    }
  }
  return true;
}

//导入协议文件：导入协议组态输出的tar包或lua脚本或json文件
void protocolImportHandler(const HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();

  CJsonObject respObj;
  if (req.method != "POST") {  // 处理文件上传
    Errorf("pluginImportHandler fail method != POST");
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    return;
  }
  auto contentType = req.getHeader("content-type");
  string::size_type idx = contentType.find("boundary=");
  string boundary = contentType.substr((int)idx + strlen("boundary="));

  // 0--解析出协议描述文件
  MultiPartParser multiPartParser(boundary);
  multiPartParser.Bind(req.getBody().toString());

  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  for (int i = 0; i < multiPartParser.PartCount(); i++) {
    PartParser *parser = multiPartParser.GetPartParser(i);
    const string fileName = parser->FileName();
    if (fileName.empty()) {
      continue;
    }
    // tar包?
    bool withCfg = false;
    //文件名后缀
    const string suffix = fileName.substr(fileName.rfind(".") + 1);

    // 1解压,指定协议文件位置
    if ("tar" == suffix || "TAR" == suffix) {
      withCfg = true;
      File::Write("/tmp/driver.tar", parser->Content());
      // 使用协议组态输出的tar包
      /*
      tar包：xxx.tar
      |-- alp-driver.json 协议详细信息
      |-- main.gen.lua 驱动脚本
      |-- main.dsl.json 原始dsl文件
      |-- manifest.json 驱动描述信息(暂不使用)
      */
      // 解压.tar
      Shell::ExecCmdWithoutResult("tar -xvf /tmp/driver.tar -C /tmp/");
      Shell::ExecCmdWithoutResult("rm /tmp/driver.tar /tmp/manifest.json");

      if (!File::Exist("/tmp/alp-driver.json")) {
        Errorf("the tar packget is half-baked");
        respObj.SetFail(-99, "half-baked packget");
        resp.body = Slice(respObj.ToString());
        return;
      }
    } else {
      //保留协议文件导入功能,但需要按新的格式
      if ("json" != suffix && "JSON" != suffix) {
        Errorf("wrong protocol suffix");
        respObj.SetFail(-99, "wrong protocol suffix");
        resp.body = Slice(respObj.ToString());
        return;
      }
      File::Write("/tmp/alp-driver.json", parser->Content());
    }
    // 2基本信息校验
    CJsonObject alpDriverObj;
    bool parseRes = alpDriverObj.ParseFile("/tmp/alp-driver.json");
    Shell::ExecCmdWithoutResult("rm /tmp/alp-driver.json");
    if (!parseRes) {
      Errorf("json file format error");
      respObj.SetFail();
      resp.body = Slice(respObj.ToString());
      return;
    }
    string protocolName, desc, agent, version;
    CJsonObject transferList;
    alpDriverObj.Get(XwebLabel::DESCRIPTION, desc);
    alpDriverObj.Get(XwebLabel::VERSION, version);
    alpDriverObj.Get("name", protocolName);
    alpDriverObj.Get("tlp_driver_name", agent);
    alpDriverObj.Get("validate_tlp_names", transferList);
    if (protocolName == "" || version == "" || agent == "" ||
        transferList.IsEmpty()) {
      Errorf("key information not found");
      respObj.SetFail();
      resp.body = Slice(respObj.ToString());
      return;
    }
    //创建协议目录
    auto targetDir = globalCfg["dir_protocol"] + "/" + protocolName;
    if (!File::Exist(targetDir))
      Shell::ExecCmdWithoutResult("mkdir " + targetDir);
    // 3如果是导入的tar包
    if (withCfg) {
      //映射通信配置(validate_tlp_names中使用的是ke平台配置的写法
      CJsonObject transferObj;
      const std::map<std::string, std::string> transfersMap = {
          {"embedded-serial", "ComTransfer"},
          {"embedded-tcp", "TcpTransfer"},
          {"embedded-udp", "UdpTransfer"},
          {"unspecified", "VirtualTransfer"}};
      string transfer;
      for (int i = 0, n = transferList.GetArraySize(); i < n; i++) {
        transferList.Get(i, transfer);
        try {
          transferObj.Add(transfersMap.at(transfer));
        } catch (const std::exception &e) {
          Errorf("can not mapping transfer,%s ,use origin", e.what());
          transferObj.Add(transfer);
        }
      }
      alpDriverObj.Replace("validate_tlp_names", transferObj);

      //驱动脚本和dsl文件
      Shell::ExecCmdWithoutResult("mv /tmp/main.gen.lua /tmp/main.dsl.json " +
                                  targetDir);
    }

    // 4移动到protocol/xxx/下
    alpDriverObj.SaveFile(targetDir + "/alp-driver.json");

    // 5将协议基本信息写入protocols.json
    // proObj: protocols.json：所有协议的描述
    // newObj：protocols.json中的子json
    CJsonObject proObj, newObj;
    if (File::Exist(globalCfg["file_protocols"])) {
      proObj.ParseFile(globalCfg["file_protocols"]);
    } else {
      proObj.AddEmptySubArray(XwebLabel::PROTOCOLS);
    }
    newObj.Set(XwebLabel::NAME, protocolName);
    newObj.Set(XwebLabel::DESC, desc);
    newObj.Set(XwebLabel::VERSION, version);
    newObj.Set(XwebLabel::AGENT, agent);
    newObj.Set(XwebLabel::UPDATE_AT, Time::GetSystemTimeCount());

    if (protocolName == "lecs" || protocolName == "modbusASCII" ||
        protocolName == "modbusRTU" || protocolName == "modbusTCP" ||
        protocolName == "rainbowC02" || protocolName == "santak") {
      newObj.Set(XwebLabel::BUILTIN, 1);
    } else {
      newObj.Set(XwebLabel::BUILTIN, 0);
    }
    //查找更新位置
    int index = -1;
    for (int i = 0, n = proObj[XwebLabel::PROTOCOLS].GetArraySize(); i < n;
         i++) {
      string pro_name;
      proObj[XwebLabel::PROTOCOLS][i].Get(XwebLabel::NAME, pro_name);
      if (pro_name.compare(protocolName) == 0) {
        index = i;
        break;
      }
    }
    if (index != -1) {
      proObj[XwebLabel::PROTOCOLS].Replace(index, newObj);
    } else {
      proObj[XwebLabel::PROTOCOLS].Add(newObj);
    }

    proObj.SaveFile(globalCfg["file_protocols"]);
    OpLog::Instance()->WriteOpLog("admin", "工程配置->协议描述文件管理", "新增",
                                  getClientIp(con), "add " + fileName, "成功");
  }

  // system("killall xboard");
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}

//删除协议文件
void protocolDeleteHandler(const HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();
  CJsonObject respObj;
  string protoName = req.args[XwebLabel::NAME];
  if (protoName.size() == 0) {
    Errorf("protocolDeleteHandler param error");
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    return;
  }
  string oplog = "delete";

  // 先删除protocols.json索引文件 的选定的数组元素 要判断下builtin
  // 是否内置，0:否,1:是  内置协议不可删除
  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  CmdbManager *cmdb = CmdbManager::Instance();
  if (!cmdb->DelProtocolsJsonFile(globalCfg["file_protocols"], protoName)) {
    Errorf("protocolDeleteHandler Delete fail");
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    return;
  }
  //删除协议目录下的所有文件
  const string protocolDir = globalCfg["dir_protocol"] + "/" + protoName;
  if (File::Exist(protocolDir)) {
    Shell::ExecCmdWithoutResult("rm -r " + protocolDir);
  }
  oplog = oplog + " " + protoName + ".json";
  OpLog::Instance()->WriteOpLog("admin", "工程配置->协议描述文件管理", "删除",
                                getClientIp(con), oplog, "成功");

  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}

//获取采集组件列表
void pluginListHandler(const HttpConnPtr &con) {
  CJsonObject respObj;
  S_Page page;
  string number = con.getRequest().getArg(XwebLabel::NUMBER);
  if (number.size() == 0) {
    page.number = 1;
  } else {
    page.number = String::DecStringToInt(number);
  }
  string size = con.getRequest().getArg(XwebLabel::SIZE);
  if (size.size() == 0) {
    page.size = 10000;
  } else {
    page.size = String::DecStringToInt(size);
  }

  CJsonObject dataObj;
  dataObj.AddEmptySubArray(XwebLabel::AGENTS);
  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);

  CJsonObject obj;
  if (!obj.ParseFile(globalCfg["file_agents"])) {
    Errorf("pluginListHandler ParseFile error");
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }
  int lenArr = obj["agents"].GetArraySize();
  for (int i = 0; i < lenArr; i++) {
    CJsonObject tmpObj;
    obj["agents"].Get(i, tmpObj);
    dataObj[XwebLabel::AGENTS].Add(tmpObj);
  }
  page.total = lenArr;

  CJsonObject pageObj;
  pageObj.Set(XwebLabel::NUMBER, page.number);
  pageObj.Set(XwebLabel::SIZE, page.size);
  pageObj.Set(XwebLabel::TOTAL, page.total);

  dataObj.Set(XwebLabel::PAGE, pageObj);

  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  con.getResponse().body = Slice(respObj.ToString());
}

//导入采集组件
void pluginImportHandler(const HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();

  string oplog = "";
  CJsonObject respObj;
  if (req.method != "POST") {  // 处理文件上传
    Errorf("pluginImportHandler fail method != POST");
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    return;
  }
  auto contentType = req.getHeader("content-type");
  string::size_type idx = contentType.find("boundary=");
  string boundary = contentType.substr((int)idx + strlen("boundary="));

  std::vector<string> files;

  // 0--解析出协议描述文件
  MultiPartParser multiPartParser(boundary);
  multiPartParser.Bind(req.getBody().toString());

  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  for (int i = 0; i < multiPartParser.PartCount(); i++) {
    PartParser *parser = multiPartParser.GetPartParser(i);
    if (parser->FileName() == "") {
      continue;
    }
    string fpath = "/tmp/" + parser->FileName();
    File::Write(fpath, parser->Content());
    oplog = "add " + parser->FileName();
    //解压
    Errorf("fpath:%s", fpath.c_str());
    Shell::ExecCmdWithoutResult("tar xzf " + fpath + " -C /tmp/");
    Shell::ExecCmdWithoutResult("cp /tmp/plugins/*.so " +
                                globalCfg["dir_plugins"]);
    CJsonObject descObj;
    if (!descObj.ParseFile("/tmp/desc.json")) {
      Errorf("jsonfile desc.json miss");
      respObj.SetFail();
      resp.body = Slice(respObj.ToString());
      return;
    }
    if (descObj[XwebLabel::AGENTS].GetArraySize() <= 0) {
      Errorf("desc.json file format error");
      respObj.SetFail();
      resp.body = Slice(respObj.ToString());
      return;
    }

    //根据 dealConfig 开始处理config_ui.json文件
    string dealConfig = "";
    descObj.Get(XwebLabel::CONFIG_UI, dealConfig);
    if (dealConfig.size() != 0) {
      Errorf("DealConfigUiJson start");
      if (!CmdbManager::Instance()->DealConfigUiJson(
              "/tmp/config_ui.json", globalCfg["file_config_ui"], dealConfig)) {
        Errorf("DealConfigUiJson fail");
      }
      Errorf("DealConfigUiJson end");
    }
    //删除desc.json里的config_ui键值
    descObj.Delete(XwebLabel::CONFIG_UI);
    descObj.SaveFile("/tmp/desc.json");
    descObj.ParseFile("/tmp/desc.json");
    string strPlugins = "|plugins:";
    for (int i = 0; i < descObj[XwebLabel::AGENTS].GetArraySize(); i++) {
      string src_md5, name, dest_md5, srcName, version, desc, platForm;
      descObj[XwebLabel::AGENTS][i].Get(XwebLabel::PLUGIN, name);
      strPlugins = strPlugins + name;
      if (i != descObj[XwebLabel::AGENTS].GetArraySize() - 1) {
        strPlugins = strPlugins + ",";
      }
      descObj[XwebLabel::AGENTS][i].Get(XwebLabel::NAME, srcName);
      descObj[XwebLabel::AGENTS][i].Get(XwebLabel::VERSION, version);
      descObj[XwebLabel::AGENTS][i].Get(XwebLabel::DESC, desc);
      descObj[XwebLabel::AGENTS][i].Get(XwebLabel::PLATFORM, platForm);
      if (name == "" || srcName == "" || version == "" || desc == "") {
        Errorf(
            "desc.json file format error, name:%s, srcName:%s, version:%s, "
            "desc:%s",
            name.c_str(), srcName.c_str(), version.c_str(), desc.c_str());
        respObj.SetFail();
        resp.body = Slice(respObj.ToString());
        return;
      }
      if (platForm != "armv5") {
        Errorf("%s import wrong platform file", __FUNCTION__);
        respObj.SetFail(-99, "Wrong platform file");
        resp.body = Slice(respObj.ToString());
        return;
      }
    }

    if (!File::Exist(globalCfg["file_agents"])) {
      Shell::ExecCmdWithoutResult("cp /tmp/desc.json " +
                                  globalCfg["file_agents"]);
    } else {
      CJsonObject agentObj;
      agentObj.ParseFile(globalCfg["file_agents"]);
      for (int i = 0; i < descObj[XwebLabel::AGENTS].GetArraySize(); i++) {
        int index = -1;
        string desc_so_name;
        descObj[XwebLabel::AGENTS][i].Get(XwebLabel::NAME, desc_so_name);
        for (int j = 0; j < agentObj[XwebLabel::AGENTS].GetArraySize(); j++) {
          string so_name;
          agentObj[XwebLabel::AGENTS][j].Get(XwebLabel::NAME, so_name);
          if (so_name.compare(desc_so_name) == 0) {
            index = j;
            CJsonObject tempObj;
            tempObj = descObj[XwebLabel::AGENTS][i];
            tempObj.Set(XwebLabel::UPDATE_AT, Time::GetSystemTimeCount());
            agentObj[XwebLabel::AGENTS].Replace(index, tempObj);
            break;
          }
        }
        if (index == -1) {
          agentObj[XwebLabel::AGENTS].Add(descObj[XwebLabel::AGENTS][i]);
        }
      }
      agentObj.SaveFile(globalCfg["file_agents"]);
      oplog = oplog + strPlugins + "|config_ui:" + dealConfig;
      OpLog::Instance()->WriteOpLog("admin", "工程配置->采集组件管理", "新增",
                                    getClientIp(con), oplog, "成功");
    }
    files.push_back(fpath);
    //删除临时文件
    Shell::ExecCmdWithoutResult("rm -rf /tmp/desc.json");
    Shell::ExecCmdWithoutResult("rm -rf /tmp/plugins/");
    Shell::ExecCmdWithoutResult("rm -rf " + fpath);
    Shell::ExecCmdWithoutResult("rm -rf /tmp/config_ui.json");
  }

  system("killall -9 xboard.v2");
  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}

//删除拓展代理
void pluginDeleteHandler(const HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();
  CJsonObject respObj;
  string pluginName = req.args[XwebLabel::NAME];
  if (pluginName.size() == 0) {
    Errorf("pluginDeleteHandler param error");
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    return;
  }
  string oplog = "delete";

  // 先删除agents.json索引文件 的选定的数组元素 要判断下builtin
  // 是否内置，0:否,1:是  内置协议不可删除
  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  string delName;
  if (!CmdbManager::Instance()->DelAgentsJsonFile(globalCfg["file_agents"],
                                                  pluginName, delName)) {
    Errorf("pluginDeleteHandler Delete fail");
    // respObj.SetFail();
    // resp.body = Slice(respObj.ToString());
    // return;
  }

  // 再删除plugins文件夹下的真正的协议文件
  if (!CmdbManager::Instance()->RemovePluginFile(globalCfg["dir_plugins"],
                                                 delName)) {
    Errorf("pluginDeleteHandler Remove ProtoFile fail");
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    OpLog::Instance()->WriteOpLog("admin", "工程配置->协议描述文件管理", "删除",
                                  getClientIp(con), oplog, "失败");
    return;
  }
  oplog = oplog + " " + delName;
  OpLog::Instance()->WriteOpLog("admin", "工程配置->协议描述文件管理", "删除",
                                getClientIp(con), oplog, "成功");

  respObj.SetSucceed();
  resp.body = Slice(respObj.ToString());
}
