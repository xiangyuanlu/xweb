#include "cmdb_manager.h"

#include <fstream>

#include "Poco/Data/SQLChannel.h"
#include "Poco/Data/SQLite/Connector.h"
#include "Poco/Data/Statement.h"
#include "Poco/Net/HTTPClientSession.h"
#include "Poco/Net/HTTPRequest.h"
#include "Poco/Net/HTTPResponse.h"
#include "template/loadManage.h"

using namespace xbrother;
using namespace Poco::Data::Keywords;
using Poco::Data::Session;

using namespace std;
using namespace Poco;
using Poco::Net::HTTPClientSession;
using Poco::Net::HTTPRequest;
using Poco::Net::HTTPResponse;

CmdbManager *CmdbManager::m_pCmdb = nullptr;

CmdbManager::CmdbManager() {
  Poco::Data::SQLite::Connector::registerConnector();
  m_pShm = nullptr;
  initXnorthShm();
}

CmdbManager::~CmdbManager() {
  Poco::Data::SQLite::Connector::unregisterConnector();
}

bool CmdbManager::InitDb(const string &dbDir) {
  m_dbFile = dbDir + "/" + "cmdb.db";
  SetCmdbDir(dbDir);

  auto err = initDB();
  if (!err) {
    return err;
  }
  return initDrivers();
}

bool CmdbManager::initDB() {
  try {
    Poco::Data::SQLite::Connector::registerConnector();
    Session tmp(Poco::Data::SQLite::Connector::KEY, m_dbFile);
    if (tmp.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
      Errorf("CmdbManager::Init connect timeout");
      return false;
    }
    tmp.setConnectionTimeout(5);
    if (!tmp.isConnected()) {
      Errorf("CmdbManager::Init is not connect");
      return false;
    }

    // 设备表
    tmp << "CREATE TABLE IF NOT EXISTS versions ("
           "category varchar(32) PRIMARY KEY,"
           "version smallint(6) NOT NULL DEFAULT 0"
           ")",
        now;

    // 设备表
    tmp << "CREATE TABLE IF NOT EXISTS devices ("
           "id INTEGER PRIMARY KEY AUTOINCREMENT ,"
           "resource_id varchar(32) NOT NULL DEFAULT '',"
           "name varchar(128) NOT NULL DEFAULT '',"
           "device_type varchar(48) NOT NULL DEFAULT '',"
           "is_collect smallint(2) NOT NULL DEFAULT 0,"
           "protocol varchar(128) NOT NULL DEFAULT '',"
           "transfer varchar(128) NOT NULL DEFAULT '',"
           "attributes text NOT NULL DEFAULT '{}' ,"
           "version int(11) NOT NULL DEFAULT 0,"
           "deleted smallint(6) NOT NULL DEFAULT 1"
           ")",
        now;
    tmp << "CREATE INDEX IF NOT EXISTS device_index ON devices(resource_id)",
        now;

    // 驱动信息缓存
    tmp << "CREATE TABLE IF NOT EXISTS drivers ("
           "device_type varchar(32) PRIMARY KEY,"
           "device_info varchar(128) NOT NULL DEFAULT '',"
           "protocol varchar(64) NOT NULL DEFAULT '',"
           "up_time int(11) NOT NULL DEFAULT 0,"
           "file_name varchar(64) NOT NULL DEFAULT '',"
           "status int(11) NOT NULL DEFAULT 0,"
           "attributes text NOT NULL DEFAULT '{}',"
           "deleted smallint(6) NOT NULL DEFAULT 1"
           ")",
        now;
    tmp << "CREATE INDEX IF NOT EXISTS driver_index ON drivers(device_type)",
        now;
  } catch (const std::exception &e) {
    Errorf("CmdbManager::Init %s", e.what());
    return false;
  }

  return true;
}

void CmdbManager::SetCmdbDir(const string &dir) {
  m_sCmdbDir = dir;
  m_sDriverJsonDir = m_sCmdbDir + "/json_drivers/";
  if (!Dir::Exist(m_sDriverJsonDir)) {
    Dir::Create(m_sDriverJsonDir);
  }
}

string CmdbManager::GetCmdbJsonDriverPath(const string &device_type) {
  return m_sDriverJsonDir + device_type + ".json";
}

bool CmdbManager::SetXboardAddr(const string &param) {
  parseAddr(param, m_sXboardIp, m_iXboardPort);
  return true;
}

bool CmdbManager::SetXbrokerAddr(const string &param) {
  parseAddr(param, m_sXbrokerIp, m_iXbrokerPort);
  return true;
}

bool CmdbManager::SetXnorthAddr(const string &param) {
  parseAddr(param, m_sXnorthIp, m_iXnorthPort);
  return true;
}

void CmdbManager::notifyToXboard(HTTP_METHOD method, const string &uri,
                                 const string &data) {
  auto fn = [=]() {
    string mtd = "POST";
    switch (method) {
      case HTTP_GET:
        mtd = "GET";
        break;
      case HTTP_POST:
        mtd = "POST";
        break;
      case HTTP_PUT:
        mtd = "PUT";
        break;
      case HTTP_DELETE:
        mtd = "DELETE";
        break;
    }
    HTTPClientSession s(m_sXboardIp, m_iXboardPort);

    HTTPRequest request(mtd, uri);
    request.setContentLength((int)data.length());
    s.sendRequest(request) << data;

    HTTPResponse response;
    std::istream &rs = s.receiveResponse(response);
    if (response.getStatus() != 200) {
      Errorf("notifyToXboard delete fail");
    }
  };
  thread t1(fn);
  t1.detach();
}

void CmdbManager::notifyToXbroker(HTTP_METHOD method, const string &uri,
                                  const string &data) {
  auto fn = [=]() {
    httpClient client(m_sXbrokerIp, m_iXbrokerPort, 3000);
    HttpRequest &req = client.GetRequest();
    if (data.size() == 0) {
      CJsonObject obj;
      req.body = obj.ToString();
    } else {
      req.body = data;
    }
    if (method == HTTP_POST) {
      client.POST(uri, req);
      auto &resp = client.POST(uri, req);
      if (resp.status != 200) {
        Errorf("notifyToXbroker post fail:%d", resp.status);
      }
      return;
    } else if (method == HTTP_DELETE) {
      client.DELETE(uri, req);
      auto &resp = client.DELETE(uri, req);
      if (resp.status != 200) {
        Errorf("notifyToXbroker delete fail");
      }
      return;
    }
  };
  thread t(fn);
  t.detach();
}

void CmdbManager::notifyToXnorth(HTTP_METHOD method, const string &uri,
                                 const string &data) {
  auto fn = [=]() {
    string mtd = "POST";
    switch (method) {
      case HTTP_GET:
        mtd = "GET";
        break;
      case HTTP_POST:
        mtd = "POST";
        break;
      case HTTP_PUT:
        mtd = "PUT";
        break;
      case HTTP_DELETE:
        mtd = "DELETE";
        break;
    }
    HTTPClientSession s(m_sXnorthIp, m_iXnorthPort);

    HTTPRequest request(mtd, uri);
    request.setContentLength((int)data.length());
    s.sendRequest(request) << data;

    HTTPResponse response;
    std::istream &rs = s.receiveResponse(response);
    if (response.getStatus() != 200) {
      Errorf("notifyToXnorth delete fail");
    }
  };
  thread t(fn);
  t.detach();
}

void CmdbManager::initXnorthShm() {
  m_sShmNameXnorth = "xnorth";
  m_pShm = GetShm(m_sShmNameXnorth);
  if (m_pShm == nullptr) {
    Errorf("GetShm fail");
    return;
  }

  m_pShm->SetOption("/dev/shm/", 1, SHM_BUF_DEFAULT_SIZE);
  if (m_pShm->Open() < 0) {
    Errorf("shm open fail");
    return;
  }
  m_pShm->AddRemotePort(101);
  m_pShm->Clear();
  m_pShm->SetThreshold(100, 5 * 1000);
}

void CmdbManager::writeXnorthShm(const string &data, string token) {
  token += "\r\n" + data;
  if (m_pShm == nullptr) {
    return;
  }
  m_pShm->Push(token.c_str(), token.size());
}

//将config_ui.json和所有协议文件升级成alp-driver.json
void CmdbManager::UpgradeProtocolFiles() {
  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);
  const auto &configUIFile = globalCfg["file_config_ui"];
  CJsonObject configUIObj;
  if (!configUIObj.ParseFile(configUIFile)) {
    Errorf("try to parse %s when upgrade failed", configUIFile.c_str());
    return;
  }
  // config_ui中的协议参数数组
  auto &protocolArrayObj =
      configUIObj[XwebLabel::GROUPS][0][XwebLabel::DIALOGS];
  //需要升级的协议文件
  std::vector<string> fileNames;
  Dir::ScanDir(globalCfg["dir_protocol"], fileNames);
  // std::unordered_map<std::string, std::string> transfersMap = {
  //     {"ComTransfer", "embedded-serial"},
  //     {"TcpTransfer", "embedded-tcp"},
  //     {"UdpTransfer", "embedded-udp"},
  //     {"VirtualTransfer", "unspecified"}};
  for (const auto &fileName : fileNames) {
    auto suffixPos = fileName.find(".json");
    if (suffixPos == string::npos) continue;
    //协议文件json
    CJsonObject protocolFileObj;
    if (!protocolFileObj.ParseFile(fileName)) {
      Errorf("parse protocol file error in: %s", fileName.c_str());
      continue;
    }
    string protocolName, tempName;
    string targetDir = fileName.substr(0, suffixPos);
    //如果有.lua文件,先拷贝再移动防止无法创建文件夹 xxx.lua xxx.lua.json
    if (targetDir.find(".lua") != string::npos && File::Exist(targetDir)) {
      Shell::ExecCmdWithoutResult("mv " + targetDir + " " + targetDir + ".bak");
      Shell::ExecCmdWithoutResult("mkdir " + targetDir);
      Shell::ExecCmdWithoutResult("mv " + targetDir + ".bak" + " " + targetDir +
                                  "/main.gen.lua");
    } else {
      Shell::ExecCmdWithoutResult("mkdir " + targetDir);
    }
    if (!protocolFileObj.Get(XwebLabel::PROTOCOL, protocolName)) return;
    CJsonObject newProtocolFileObj;
    //查找config_ui中是否配置了该协议参数
    bool matchFlag = false;
    try {
      for (int pi = 0, size = protocolArrayObj.GetArraySize(); pi < size;
           ++pi) {
        protocolArrayObj[pi].Get(XwebLabel::ID, tempName);
        //如果config_ui中有该协议参数,一起合并升级
        if (protocolName == tempName) {
          if (!rebuildProtocolJson(protocolFileObj, protocolArrayObj[pi],
                                   newProtocolFileObj))
            Errorf("UpgradeProtocolFiles rebuildProtocolFile failed in :%s",
                   fileName.c_str());
          matchFlag = true;
          break;
        }
      }
      if (!matchFlag &&
          !rebuildProtocolJson(protocolFileObj, newProtocolFileObj)) {
        //单独升级
        Errorf("UpgradeProtocolFiles rebuildProtocolFile failed in :%s",
               fileName.c_str());
      }
      newProtocolFileObj.SaveFile(targetDir + "/alp-driver.json");
      //删除原来的协议文件
      // Shell::ExecCmdWithoutResult("rm " + fileName);
    } catch (const std::exception &e) {
      Errorf("CmdbManager::UpgradeProtocolFiles %s", e.what());
      return;
    }
  }
  //转移config_ui.json标识升级完成
  // Shell::ExecCmdWithoutResult("mv " + configUIFile + " " + configUIFile +
  //                             ".bak");
}

/**
 * @brief 升级协议文件,依据config_ui.json和xxx.json生成协议的alp-driver.json
 *
 * @param protoFileObj 旧版协议文件xxx.json
 * @param protocolParams 旧版config_ui.json中该协议的参数json
 * @return true: 解析成功,将会写文件
 * @return false: 解析失败,放弃转化该协议文件
 */
bool CmdbManager::rebuildProtocolJson(CJsonObject &protoFileObj,
                                      CJsonObject &configParamsObj,
                                      CJsonObject &alpObj) {
  if (!rebuildProtocolJson(protoFileObj, alpObj)) return false;
  // uischema
  CJsonObject ui_schema;
  ui_schema.Add("type", "object");
  ui_schema.Add("title", "协议参数");
  ui_schema.AddEmptySubArray("required");
  ui_schema.AddEmptySubObject("properties");
  auto &paramArrayObj = configParamsObj["params"];
  string temp;
  for (int i = 0, n = paramArrayObj.GetArraySize(); i < n; ++i) {
    // Errorf("CmdbManager::rebuildProtocolJson parse params");
    auto &paramObj = paramArrayObj[i];
    string key;
    paramObj.Get("key", key);
    ui_schema["properties"].AddEmptySubObject(key);
    //基础属性
    paramObj.Get("title", temp);
    ui_schema["properties"][key].Add("title", temp);
    //默认值只有string TODO:识别为其他类型
    ui_schema["properties"][key].Add("type", "string");
    paramObj.Get("default", temp);
    ui_schema["properties"][key].Add("default", temp);
    paramObj.Get("value_type", temp);
    //值列举或校验
    if (temp.find("map") != string::npos) {
      string value;
      paramObj.Get("value", value);
      auto kvs = String::Split(value, ",");
      ui_schema["properties"][key].AddEmptySubArray("enum");
      ui_schema["properties"][key].AddEmptySubArray("enumNames");
      for (const auto &kv : kvs) {
        auto pos = kv.find(':');
        if (pos != string::npos) {
          ui_schema["properties"][key]["enum"].Add(kv.substr(0, pos));
          ui_schema["properties"][key]["enumNames"].Add(kv.substr(pos + 1));
        }
      }
    } else {
      //添加required
      ui_schema["required"].Add(key);
      //字段提示和校验
      paramObj.Get("validate", temp);
      ui_schema["properties"][key].Add("pattern", temp);
      paramObj.Get("tip", temp);
      if (!temp.empty()) ui_schema["properties"][key].Add("description", temp);
      paramObj.Get("validate_info", temp);
      if (!temp.empty()) {
        ui_schema["properties"][key].Add("err:pattern", temp);
      }
      ui_schema["properties"][key].AddEmptySubObject("err:options");
      ui_schema["properties"][key]["err:options"].Add("required", "不能为空");
    }
  }
  alpObj.Set("ui_schema", ui_schema);
  return true;
}

// config_ui.json中缺失,单独升级协议文件
bool CmdbManager::rebuildProtocolJson(CJsonObject &protoFileObj,
                                      CJsonObject &alpObj) {
  //基本信息
  string name, version, tlp_driver_name;
  protoFileObj.Get(XwebLabel::PROTOCOL, name);
  protoFileObj.Get(XwebLabel::VERSION, version);
  protoFileObj.Get(XwebLabel::AGENT, tlp_driver_name);
  alpObj.Add("name", name);
  alpObj.Add("version", version);
  alpObj.Add("tlp_driver_name", tlp_driver_name);
  //通信方式
  CJsonObject transferList;
  if (protoFileObj.Get(XwebLabel::TRANSFER, transferList)) {
    alpObj.Add("validate_tlp_names", transferList);
  }
  alpObj.Add();
  return true;
}

//初始化protocols.json 索引文件
bool CmdbManager::InitProtocolsJsonFile(const string &protoDir,
                                        const string &protoFileName) {
  if (protoDir.size() == 0 || protoFileName.size() == 0) {
    Errorf("protoDir or protoFileName empty.");
    return false;
  }
  // xweb启动时 检查是否有protocols.json的索引文件 没有就创建
  CJsonObject obj;
  std::list<S_Proto> protocols;
  if (!obj.ParseFile(protoFileName)) {
    Errorf("protocol file not exist");
    // 0--遍历目录下所有的json文件
    std::vector<string> files;
    Dir::ScanDir(protoDir.c_str(), files);
    for (auto file : files) {
      ReadProtoFile(file, protoFileName, protocols);
    }
    // 1--将解析出json文件的内容保存到protocols.json索引文件中
    obj.AddEmptySubArray(XwebLabel::PROTOCOLS);
    for (auto &proto : protocols) {
      CJsonObject tmpobj;
      tmpobj.Set(XwebLabel::NAME, proto.m_sName);
      tmpobj.Set(XwebLabel::DESC, proto.m_sDesc);
      tmpobj.Set(XwebLabel::AGENT, proto.m_sAgent);
      tmpobj.Set(XwebLabel::VERSION, proto.m_sVersion);
      tmpobj.Set(XwebLabel::UPDATE_AT, proto.m_iUpdatedAt);
      tmpobj.Set(XwebLabel::BUILTIN, proto.m_iBuiltin);
      obj[XwebLabel::PROTOCOLS].Add(tmpobj);
    }
    if (!obj.SaveFile(protoFileName)) {
      Errorf("SaveFile error,file:%s", protoFileName.c_str());
    }
  }
  malloc_trim(0);
  return true;
}

//删除 protocols.json 索引文件 数组元素的一个元素
bool CmdbManager::DelProtocolsJsonFile(const string &protoFileName,
                                       const string &protoName) {
  CJsonObject obj;
  if (!obj.ParseFile(protoFileName)) {
    Errorf("protocol file is invalid!");
    return false;
  }
  CJsonObject protoObj = obj["protocols"];
  if (!protoObj.IsArray()) {
    return false;
  }

  CJsonObject protos;
  protos.AddEmptySubArray(XwebLabel::PROTOCOLS);
  for (int i = 0; i < protoObj.GetArraySize(); i++) {
    string name;
    int builtin;
    protoObj[i].Get("name", name);
    protoObj[i].Get("builtin", builtin);
    if (name == protoName && builtin == 0) {
      Errorf("protocol delete success");
      continue;
    } else {
      protos[XwebLabel::PROTOCOLS].Add(protoObj[i]);
    }
  }

  if (!protos.SaveFile(protoFileName)) {
    Errorf("SaveFile error");
    return false;
  }
  return true;
}

//删除protocol文件夹下的真正的协议文件
// bool CmdbManager::RemoveProtoFile(const string &protoFilePath,
//                                   string &protoName) {
//   string path = protoFilePath + "/" + protoName + ".json";
//   if (File::Exist(path)) {
//     Shell::ExecCmdWithoutResult("rm " + path);
//   } else {
//     Errorf("File::Exist error,path:%s", path.c_str());
//     return false;
//   }
//   return true;
// }

//读取protocol文件夹下的真正的协议文件 并保存到 fileName 索引的协议文件
bool CmdbManager::ReadProtoFile(const string &protoFilePath,
                                const string &fileName,
                                std::list<S_Proto> &protocols) {
  std::size_t foundJson = protoFilePath.find(".json");
  if (foundJson == string::npos) {
    Errorf("file:%s,is not json file.", protoFilePath.c_str());
    return false;
  }
  CJsonObject proto;
  if (!proto.ParseFile(protoFilePath)) {
    Errorf("protocol file:%s, not exist", protoFilePath.c_str());
    return false;
  }
  S_Proto stProto;
  proto.Get("protocol", stProto.m_sName);
  proto.Get("description", stProto.m_sDesc);
  proto.Get("version", stProto.m_sVersion);
  proto.Get("agent", stProto.m_sAgent);
  stProto.m_iUpdatedAt = Time::GetSystemTimeCount();
  if (stProto.m_sName == "santak" || stProto.m_sName == "lecs" ||
      stProto.m_sName == "modbusASCII" || stProto.m_sName == "modbusRTU" ||
      stProto.m_sName == "modbusTCP" || stProto.m_sName == "rainbowC02") {
    stProto.m_iBuiltin = 1;
  } else {
    stProto.m_iBuiltin = 0;
  }
  protocols.push_back(stProto);

  return true;
}

//删除 agents.json 索引文件 数组元素的一个元素
bool CmdbManager::DelAgentsJsonFile(const string &agentsFileName,
                                    const string &agentName, string &delName) {
  CJsonObject obj;
  if (!obj.ParseFile(agentsFileName)) {
    Errorf("agents file is invalid!");
    return false;
  }
  CJsonObject agentObj = obj["agents"];
  if (!agentObj.IsArray()) {
    return false;
  }

  CJsonObject agents;
  agents.AddEmptySubArray(XwebLabel::AGENTS);
  for (int i = 0; i < agentObj.GetArraySize(); i++) {
    string name;
    int builtin;
    agentObj[i].Get(XwebLabel::NAME, name);
    agentObj[i].Get(XwebLabel::BUILTIN, builtin);
    if (name == agentName && builtin == 0) {
      agentObj[i].Get(XwebLabel::PLUGIN, delName);
      continue;
    } else {
      agents[XwebLabel::AGENTS].Add(agentObj[i]);
    }
  }

  if (!agents.SaveFile(agentsFileName)) {
    Errorf("SaveFile error");
    return false;
  }
  return true;
}

//删除plugins文件夹下的真正的协议文件
bool CmdbManager::RemovePluginFile(const string &pluginFilePath,
                                   const string &delName) {
  if (delName.size() == 0) {
    Errorf("delName is empty");
    return false;
  }
  string path = pluginFilePath + "/" + delName;
  if (File::Exist(path)) {
    Shell::ExecCmdWithoutResult("rm " + path);
  } else {
    Errorf("File::Exist error,path:%s", path.c_str());
    return false;
  }
  return true;
}

//处理config_ui.json文件
bool CmdbManager::DealConfigUiJson(const string &tmpConfigUiFileName,
                                   const string &dstConfigUiFileName,
                                   const string &dealName) {
  if (tmpConfigUiFileName.size() == 0 || dealName.size() == 0) {
    Errorf("tmpConfigUiFileName or dealName empty");
    return false;
  }
  string tmpID = "";
  string tmpTitle = "";
  string dstID = "";
  string dstTitle = "";
  string tmpSrcDlgLayerID;
  string tmpDstDlgLayerID;

  if (dealName == "merge") {  //合并
    CJsonObject srcConfObj;
    CJsonObject dstConfObj;
    srcConfObj.ParseFile(tmpConfigUiFileName);
    dstConfObj.ParseFile(dstConfigUiFileName);
    for (int i = 0; i < srcConfObj[XwebLabel::GROUPS].GetArraySize(); i++) {
      int index = -1;
      srcConfObj[XwebLabel::GROUPS][i].Get(XwebLabel::ID, tmpID);
      srcConfObj[XwebLabel::GROUPS][i].Get(XwebLabel::TITLE, tmpTitle);
      // dstConfigUiFileName
      for (int j = 0; j < dstConfObj[XwebLabel::GROUPS].GetArraySize(); j++) {
        dstConfObj[XwebLabel::GROUPS][j].Get(XwebLabel::ID, dstID);
        if (tmpID == dstID) {
          // groups 层的对象
          index = j;  //如果有id相同的 则替换 否则 追加
          CJsonObject tempSrcDlgObj;
          tempSrcDlgObj = srcConfObj[XwebLabel::GROUPS][i];
          CJsonObject tempDstDlgObj;
          tempDstDlgObj = dstConfObj[XwebLabel::GROUPS][j];

          for (int k = 0; k < tempSrcDlgObj[XwebLabel::DIALOGS].GetArraySize();
               k++) {
            // dialogs层对象
            int flag = -1;
            tempSrcDlgObj[XwebLabel::DIALOGS][k].Get(XwebLabel::ID,
                                                     tmpSrcDlgLayerID);
            for (int m = 0;
                 m < tempDstDlgObj[XwebLabel::DIALOGS].GetArraySize(); m++) {
              tempDstDlgObj[XwebLabel::DIALOGS][m].Get(XwebLabel::ID,
                                                       tmpDstDlgLayerID);
              if (tmpSrcDlgLayerID == tmpDstDlgLayerID) {
                flag = m;  //如果有dialogs里的数据元素有相同的 则替换
                CJsonObject tmpObj;
                tmpObj = tempSrcDlgObj[XwebLabel::DIALOGS][k];
                tempDstDlgObj[XwebLabel::DIALOGS].Replace(flag, tmpObj);
                break;
              }
            }
            if (flag == -1) {
              tempDstDlgObj[XwebLabel::DIALOGS].Add(
                  tempSrcDlgObj[XwebLabel::DIALOGS][k]);
            }
          }
          //处理完后 再更新
          dstConfObj[XwebLabel::GROUPS].Replace(j, tempDstDlgObj);
        }
      }
      if (index == -1) {
        //如果没有相同id的 则追加
        dstConfObj[XwebLabel::GROUPS].Add(srcConfObj[XwebLabel::GROUPS][i]);
      }
    }
    dstConfObj.SaveFile(dstConfigUiFileName);
  } else if (dealName == "cover") {
    //覆盖
    Shell::ExecCmdWithoutResult("cp  " + tmpConfigUiFileName + " " +
                                dstConfigUiFileName);
  } else {
    Errorf("dealName:%s, illegal", dealName.c_str());
    return false;
  }

  return true;
}
