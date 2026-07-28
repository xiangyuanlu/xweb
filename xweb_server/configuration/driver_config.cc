#include <time.h>

#include <algorithm>
#include <iostream>

#include "cmdb/cmdb_manager.h"
#include "default_config.h"
#include "server_config.h"
#include "template/loadManage.h"

using namespace xbrother;
using namespace handy;

void driverQueryHandler(const HttpConnPtr &con) {
  CJsonObject respObj;
  string content = con.getRequest().getBody().toString();

  CJsonObject reqParser(content);
  string query;
  reqParser.Get("s_context", query);

  S_Page page;
  if (!reqParser[XwebLabel::PAGE].Get(XwebLabel::NUMBER, page.number)) {
    page.number = 1;
  }
  if (!reqParser[XwebLabel::PAGE].Get(XwebLabel::SIZE, page.size)) {
    page.size = 10000;
  }

  auto cmdb = CmdbManager::Instance();
  std::list<S_Driver> drivers;
  bool err = cmdb->GetDrivers(query, page, drivers);
  if (!err) {
    respObj.SetFail();
    con.getResponse().body = Slice(respObj.ToString());
    return;
  }

  CJsonObject dataObj;
  dataObj.AddEmptySubArray(XwebLabel::DRIVERS);
  for (auto d : drivers) {
    CJsonObject drv;
    drv.Set(XwebLabel::DEVICE_TYPE, d.m_sDeviceType);
    drv.Set(XwebLabel::BOARD_TYPE, d.m_sDeviceType);
    drv.Set(XwebLabel::DEVICE_INFO, d.m_sDeviceInfo);
    drv.Set(XwebLabel::PROTOCOL, d.m_sProtocol);
    drv.Set(XwebLabel::UP_TIME, d.m_iUpTime);
    drv.Set(XwebLabel::FILE_NAME, d.m_sFileName);
    drv.Set(XwebLabel::DEBUG_STATUS, d.m_iStatus);

    dataObj[XwebLabel::DRIVERS].Add(drv);
  }

  CJsonObject pageObj;
  pageObj.Set(XwebLabel::NUMBER, page.number);
  pageObj.Set(XwebLabel::SIZE, page.size);
  pageObj.Set(XwebLabel::TOTAL, page.total);

  dataObj.Set(XwebLabel::PAGE, pageObj);

  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  con.getResponse().body = Slice(respObj.ToString());
}

bool moveToDriversPath(std::vector<string> &files, std::list<S_Driver> &drivers,
                       const string &driverPath) {
  int file_cnt = files.size();
  auto iter = drivers.begin();
  for (int i = 0; i < file_cnt; i++) {
    string tmp1 = String::Replace(files[i], "(", "\\(");
    string tmp2 = String::Replace(tmp1, ")", "\\)");
    auto src = String::Replace(tmp2, " ", "\\ ");
    string drvFile = String::Replace((*iter).m_sDeviceType, ".", "_") + ".xlsx";
    string dst = driverPath + "/" + drvFile;
    string cmd = "mv " + src + " " + dst;
    auto r = system(cmd.c_str());
    if (r != 0) {
      Errorf("move fail, cmd:%s", cmd.c_str());
      return false;
    }
    iter++;
  }
  return true;
}

void driverImportHandler(const HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();

  string oplog = "";
  CJsonObject respObj;
  if (req.method != "POST") {  // 处理文件上传
    Errorf("driverImportHandler fail method != POST");
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    return;
  }

  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);

  auto contentType = req.getHeader("content-type");
  string::size_type idx = contentType.find("boundary=");
  string boundary = contentType.substr((int)idx + strlen("boundary="));

  auto cmdb = CmdbManager::Instance();

  std::vector<string> files;
  std::list<S_Driver> drivers;

  //解析出驱动文件
  MultiPartParser multiPartParser(boundary);
  multiPartParser.Bind(req.getBody().toString());
  string fpath = globalCfg.at("dir_driver_upload") + "/";
  for (int i = 0; i < multiPartParser.PartCount(); i++) {
    PartParser *parser = multiPartParser.GetPartParser(i);
    if (parser->FileName() == "") {
      continue;
    }
    fpath += parser->FileName();
    File::Write(fpath, parser->Content());
    break;
  }

  auto x = loadManage::loadFile(fpath);
  if (!x) {
    Errorf("driverImportHandler loadManage load fail: %s", fpath.c_str());
    return;
  }
  baseInfo info = x->getBaseInfo();

  int readSpotCnt = 0;
  if (!cmdb->UpdateDriverSpotsToJsonFile(info[XwebLabel::BOARD_TYPE], x,
                                         readSpotCnt)) {
    Errorf("driverImportHandler UpdateDriverSpots fail");
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    OpLog::Instance()->WriteOpLog("admin", "工程配置->驱动管理", "新增",
                                  getClientIp(con), oplog, "失败");
    return;
  }

  CJsonObject attrObj;
  string name = info["company"] + "/" + info["type"] + "/" + info["model"];
  attrObj.Set(XwebLabel::READ_SPOT_CNT, readSpotCnt);
  attrObj.Set(XwebLabel::NAME, name);

  S_Driver drv;
  drv.m_sDeviceType = info[XwebLabel::BOARD_TYPE];

  drv.m_sDeviceInfo = name;
  if (info["group"] != "") {
    drv.m_sDeviceInfo = info["group"];
  }
  drv.m_sFileName = String::Replace(drv.m_sDeviceType, ".", "_") + ".xlsx";
  drv.m_iUpTime = int(time(NULL));
  drv.m_sProtocol = info[XwebLabel::PROTOCOL];
  drv.m_iStatus = 0;

  drv.m_sAttributes = attrObj.ToString();

  files.push_back(fpath);
  drivers.push_back(drv);
  oplog += drv.m_sDeviceType + " ";

  //将驱动文件拷贝到dir_drivers下
  if (!moveToDriversPath(files, drivers, globalCfg.at("dir_drivers"))) {
    Errorf("driverImportHandler moveToDriversPath fail");
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    OpLog::Instance()->WriteOpLog("admin", "工程配置->驱动管理", "新增",
                                  getClientIp(con), oplog, "失败");
    return;
  }

  //将驱动更新到数据库里
  if (!cmdb->UpdateDriversToDb(drivers)) {
    Errorf("driverImportHandler UpdateDriversToDb fail");
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    OpLog::Instance()->WriteOpLog("admin", "工程配置->驱动管理", "新增",
                                  getClientIp(con), oplog, "失败");
    return;
  }

  CJsonObject dataObj;
  dataObj.Set(XwebLabel::TASK_ID, "");

  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  resp.body = Slice(respObj.ToString());
  OpLog::Instance()->WriteOpLog("admin", "工程配置->驱动管理", "新增",
                                getClientIp(con), oplog, "成功");
}

void driverInfoHandler(const HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();
  CJsonObject respObj;

  string &deviceType = req.args[XwebLabel::DEVICE_TYPE];
  auto cmdb = CmdbManager::Instance();

  std::list<S_Driver> drivers;
  cmdb->GetDriversByDeviceType(deviceType, drivers);
  if (drivers.size() != 1) {
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    return;
  }
  S_Driver &drv = drivers.front();
  CJsonObject dataObj;
  CJsonObject attrObj(drv.m_sAttributes);

  dataObj.Set(XwebLabel::DEVICE_TYPE, drv.m_sDeviceType);

  string name;
  attrObj.Get(XwebLabel::NAME, name);

  name = String::Strip(name, "/");
  dataObj.Set(XwebLabel::NAME, name);

  dataObj.Set(XwebLabel::DESC, drv.m_sDeviceInfo);
  dataObj.Set(XwebLabel::LIMIT_INTERVAL, 1000);
  // dataObj.Set(XwebLabel::PROTOCOL, drv.m_sProtocol);

  unordered_map<string, string> globalCfg;
  JsonConfig::Inst()->GetModule("global", globalCfg);

  //构造前端渲染用的schema
  // transfer与schema的字段映射
  std::unordered_map<std::string, std::string> transferMap = {
      {"TcpTransfer", "tcp_schema"},
      {"TcpServerTransfer", "tcp_server_schema"},
      {"ComTransfer", "com_schema"},
      {"DefaultTransfer", "default_schema"},
      {"DoubleTcpTransfer", "double_tcp_schema"},
      {"VirtualTransfer", "virtual_schema"},
      {"UdpTransfer", "udp_schema"},
      {"UdpServerTransfer", "udp_server_schema"},
      {"LuaUdpServerTransfer", "lua_udp_server_schema"},
      {"IEC104Transfer", "iec104_tcp_schema"}};

  std::string pPath =
      globalCfg["dir_protocol"] + "/" + drv.m_sProtocol + "/alp-driver.json";
  std::string schemaPath = globalCfg["dir_xtemplate"] + "/schema.json";

  CJsonObject alpJson, schemaJson, transferSchemaJson;
  alpJson.ParseFile(pPath);
  //文件不存在或受损 加载默认配置
  if (!schemaJson.ParseFile(schemaPath)) schemaJson.Parse(schemaDefault);

  std::string agent;
  alpJson.Get("tlp_driver_name", agent);

  dataObj.AddEmptySubArray("schema");
  //基本信息
  //绑定点表中的protocol字段
  schemaJson["base_info_schema"]["schema"]["properties"]["protocol"]["enum"]
      .Add(drv.m_sProtocol);
  schemaJson["base_info_schema"]["schema"]["properties"]["protocol"]
            ["enumNames"]
                .Add(drv.m_sProtocol);
  schemaJson["base_info_schema"]["schema"]["properties"]["protocol"].Set(
      "default", drv.m_sProtocol);
  dataObj["schema"].Add(schemaJson["base_info_schema"]);

  //协议参数 从协议文件中提取schema
  if (!alpJson["ui_schema"]["schema"].IsEmpty()) {
    CJsonObject protocolJS;
    protocolJS.Set("schema", alpJson["ui_schema"]["schema"]);
    protocolJS["schema"].Set("title", "协议参数");
    dataObj["schema"].Add(protocolJS);
  }
  //通信参数
  transferSchemaJson = schemaJson["transfer_schema"];
  for (int i = 0; i < alpJson["validate_tlp_names"].GetArraySize(); i++) {
    //从协议文件中获取协议所用到的transfer，加到transfer的schema中
    std::string key;
    alpJson["validate_tlp_names"].Get(i, key);
    auto transferIt = transferMap.find(key);
    if (transferIt == transferMap.end()) {
      Errorf("unsupported transfer schema: %s", key.c_str());
      continue;
    }
    const auto &keyInMap = transferIt->second;
    const bool legacyLuaUdp =
        agent == "UniverseAgent" && key == "UdpServerTransfer";
    if (key == "ComTransfer") {
      //动态获取comlist，插入com的schema中
      std::string res;
      Shell::ExecCmdWithResultOriginal(
          "ls /dev/ttyS* | awk -F 'ttyS' '{print $2}'", res);
      vector<string> vRes = String::Split(res, "\n");

      //对向量进行排序，使前端下拉框列表按递增书序排列
      map<int, string> mRes;
      for (int i = 1; i < vRes.size(); i++) {
        mRes[stoi(vRes[i])] = vRes[i];
      }

      for (auto iter = mRes.begin(); iter != mRes.end(); iter++) {
        if (iter == mRes.begin())
          schemaJson["transfers"][keyInMap]["properties"]["com"].Set(
              "default", "/dev/ttyS" + iter->second);

        Infof("%s", iter->second.c_str());
        schemaJson["transfers"][keyInMap]["properties"]["com"]["enum"].Add(
            "/dev/ttyS" + iter->second);
        schemaJson["transfers"][keyInMap]["properties"]["com"]["enumNames"].Add(
            "COM" + iter->second);
      }
    }

    if (legacyLuaUdp) {
      // 旧Lua协议仍声明为UdpServerTransfer。保留原transfer值以匹配已有设备，
      // 仅替换为Lua UDP表单，保存source_ip后由Universe驱动升级到专用通信器。
      CJsonObject legacyLuaUdpSchema =
          schemaJson["transfers"]["lua_udp_server_schema"];
      legacyLuaUdpSchema["properties"]["transfer"].Set(
          "const", "UdpServerTransfer");
      legacyLuaUdpSchema["properties"]["transfer"].Set(
          "default", "UdpServerTransfer");
      transferSchemaJson["schema"]["properties"]["transfer_items"]["anyOf"].Add(
          legacyLuaUdpSchema);
    } else {
      transferSchemaJson["schema"]["properties"]["transfer_items"]["anyOf"].Add(
          schemaJson["transfers"][keyInMap]);
    }
  }
  if (transferSchemaJson["schema"]["properties"]["transfer_items"]["anyOf"]
          .GetArraySize() == 0) {
    respObj.SetFail();
    resp.body = Slice(respObj.ToString());
    Errorf("transfer schema empty");
    return;
  }

  dataObj["schema"].Add(transferSchemaJson);
  //通信中断逻辑
  dataObj["schema"].Add(schemaJson["statu_rules_schema"]);

  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  con.getResponse().body = Slice(respObj.ToString());
}

//[DELETE]/api/v2/driver/del?device_type=2.5.14.1.1.1.2&confirm=1
void driverDeleteHandler(const HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();
  CJsonObject respObj;
  E_DRIVER_DELETE driverDelete;
  if (req.args["confirm"] == "1") {
    driverDelete = DRIVER_DELETE;
  } else {
    driverDelete = DRIVER_NOT_DELETE;
  }
  string deviceType = req.args[XwebLabel::DEVICE_TYPE];
  if (deviceType.size() == 0) {
    deviceType = req.args[XwebLabel::BOARD_TYPE];
  }
  CmdbManager *cmdb = CmdbManager::Instance();
  std::list<S_Device> devices;
  cmdb->GetDeviceListByDeviceType(deviceType, devices);
  //查不到设备，没关系，可以继续走下去
  CJsonObject dataObj;
  dataObj.AddEmptySubArray(XwebLabel::DEVICES);
  for (auto &device : devices) {
    CJsonObject obj;
    obj.Set(XwebLabel::RESOURCE_ID, device.m_sResourceId);
    obj.Set(XwebLabel::NAME, device.m_sName);
    obj.Set(XwebLabel::DEVICE_TYPE, device.m_sDeviceType);
    dataObj[XwebLabel::DEVICES].Add(obj);
  }

  if (driverDelete == DRIVER_NOT_DELETE) {
    dataObj.Set(XwebLabel::RESULT, 0);
  } else {
    // 先删除设备实例
    std::vector<string> vctResourceId;
    for (auto &device : devices) {
      vctResourceId.push_back(device.m_sResourceId);
    }

    if (!cmdb->DeleteDevices(vctResourceId, true)) {
      Errorf("driverDeleteHandler DeleteDevices fail");
    }

    // 再删除驱动
    if (!cmdb->RemoveDriver(deviceType)) {
      Errorf("driverDeleteHandler RemoveDriver fail");
      respObj.SetFail();
      resp.body = Slice(respObj.ToString());
      OpLog::Instance()->WriteOpLog(
          "admin", "工程配置->驱动管理", "删除", getClientIp(con),
          deviceType + " " + String::VectorToString(vctResourceId), "失败");
      return;
    }
    dataObj.Set(XwebLabel::RESULT, 1);
    OpLog::Instance()->WriteOpLog(
        "admin", "工程配置->驱动管理", "删除", getClientIp(con),
        deviceType + " " + String::VectorToString(vctResourceId), "成功");
  }

  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  resp.body = Slice(respObj.ToString());
}

void groupHandler(const HttpConnPtr &con) {
  HttpRequest &req = con.getRequest();
  HttpResponse &resp = con.getResponse();
  CJsonObject respObj;

  std::list<S_Driver> drivers;
  auto cmdb = CmdbManager::Instance();
  cmdb->GetDrivers(drivers);

  CJsonObject dataObj;
  dataObj.AddEmptySubArray(XwebLabel::GROUPS);
  for (auto &driver : drivers) {
    CJsonObject group;
    group.Set(XwebLabel::DEVICE_TYPE, driver.m_sDeviceType);
    group.Set(XwebLabel::DESC, driver.m_sDeviceInfo);

    dataObj[XwebLabel::GROUPS].Add(group);
  }

  respObj.SetSucceedWithData(XwebLabel::DATA, dataObj);
  con.getResponse().body = respObj.ToString();
}
