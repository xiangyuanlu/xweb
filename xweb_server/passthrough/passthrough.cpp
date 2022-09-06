#include "passthrough/passthrough.h"

#include "common/file.h"
#include "common/shell.h"
#include "common/string.h"
#include "common/system.h"
#include "common/tty.h"
#include "oplog/op_log_manage.h"
#include "passthrough/com/com.h"
PassThrough *PassThrough::m_inst = nullptr;
mutex PassThrough::m_mutex;
/*typedef enum {
        flowcontrol_none = 0,
        flowcontrol_software,
        flowcontrol_hardware
    } flowcontrol_t;

    typedef enum {
        parity_none = 0,
        parity_odd = 1,
        parity_even = 2,
        parity_mark = 3,
        parity_space = 4
    } parity_t;
    */

map<string, int> map_flowcontrol;
map<string, int> map_parity;

//解析配置文件的内容，到内存中
bool PassThrough::configFileToMemory() {
  Errorf("%s path %s", __FUNCTION__, m_path.c_str());
  if (m_path.size() == 0) {
    Errorf("%s fail: path none", __FUNCTION__);
    return false;
  }
  CJsonObject root_obj;
  root_obj.ParseFile(m_path);
  CJsonObject com_array = root_obj["data"];
  if (com_array.GetArraySize() == 0) {
    Errorf("%s fail: has no com", m_path.c_str());
    return false;
  }
  //清空已有配置，生成新的配置
  m_configs.clear();
  int array_size = com_array.GetArraySize();
  int ttys_count = Tty::GetTtysCount();
  int min_count = (ttys_count < array_size) ? ttys_count : array_size;
  if (min_count == 0) {
    Errorf("%s fail: min_count == 0");
    return false;
  }

  for (int i = 0; i < com_array.GetArraySize(); i++) {
    CJsonObject obj = com_array[i];
    string com = obj("com");
    int index = comIndex(com);
    if (index > min_count) {
      Infof("%s not add com:%s", __FUNCTION__, com.c_str());
      continue;
    }
    shared_ptr<ThroughConfig> p = make_shared<ThroughConfig>();
    p->com = com;
    bool ret = obj.Get("port", p->port);
    if (!ret) Errorf("port error");
    ret &= obj.Get("count", p->count);
    if (!ret) Errorf("count error");
    ret &= obj.Get("baudrate", p->baudrate);
    if (!ret) Errorf("baudrate error");
    ret &= obj.Get("stopbits", p->stopbits);
    if (!ret) Errorf("stopbits error");
    ret &= obj.Get("databits", p->databits);
    if (!ret) Errorf("databits error");
    ret &= obj.Get("parity", p->parity);
    if (!ret) Errorf("parity error");
    ret &= obj.Get("flow_control", p->flow_control);
    if (!ret) Errorf("flow_control error");
    ret &= obj.Get("timeout", p->timeout);
    p->timeout = (p->timeout > 0) ? p->timeout : 1000;
    if (!ret) Errorf("timeout error");
    ret &= obj.Get("enabled", p->enabled);
    if (!ret) {
      Errorf("%s fail: %s is illegal", __FUNCTION__, m_path.c_str());
      m_configs.clear();
      return false;
    }
    p->enabled = (p->enabled == 1) ? 1 : 0;
    m_configs[p->com] = p;
  }
  return true;
}

bool PassThrough::configMemoryToFile() {
  Infof("%s start", __FUNCTION__);
  if (m_configs.empty()) {
    Errorf("%s fail: configs is empty", __FUNCTION__);
    return false;
  }
  if (m_path.size() == 0) {
    Errorf("%s fail path none", __FUNCTION__);
    return false;
  }
  CJsonObject root_obj;
  root_obj.ParseFile(m_path);
  CJsonObject &com_array = root_obj["data"];
  if (com_array.GetArraySize() == 0) {
    Errorf("%s fail: has no com", m_path.c_str());
    return false;
  }

  //遍历文件中的所有配置，与内存中的配置检查，检查文件中哪个需要更新
  for (int i = 0; i < com_array.GetArraySize(); i++) {
    string com = com_array[i]("com");
    if (m_configs.find(com) != m_configs.end()) {
      CJsonObject &obj = com_array[i];
      obj.Set("port", m_configs[com]->port);
      obj.Set("count", m_configs[com]->count);
      obj.Set("parity", m_configs[com]->parity);
      obj.Set("flow_control", m_configs[com]->flow_control);
      obj.Set("baudrate", m_configs[com]->baudrate);
      obj.Set("databits", m_configs[com]->databits);
      obj.Set("stopbits", m_configs[com]->stopbits);
      obj.Set("timeout", m_configs[com]->timeout);
      m_configs[com]->enabled =
          m_configs[com]->enabled >= 1 ? 1 : 0;  //确保enable只有0 和 1两种情况
      obj.Set("enabled", m_configs[com]->enabled);
    }
  }
  bool ret = root_obj.SaveFile(m_path);
  Shell::ExecCmdWithoutResult("sync");
  return true;
}

bool PassThrough::UpdateConfig(const ThroughConfig &config, string &err_msg,
                               const HttpConnPtr &con) {
  Infof("%s", __FUNCTION__);
  if (m_path.size() == 0) {
    Errorf("%s fail path none", __FUNCTION__);
    err_msg = "端口透传配置文件不存在";
    return false;
  }
  if (config.port > 65535) {
    Errorf("%s fail: config.port:%d > 65535", __FUNCTION__, config.port);
    err_msg = "端口透传，端口异常: " + to_string(config.port);
    return false;
  }

  string com = config.com;
  if (m_configs.find(com) == m_configs.end()) {
    Errorf("%s fail: cannot found com:%s", __FUNCTION__, com.c_str());
    err_msg = "端口透传，端口不存在: " + com;
    return false;
  }

  for (auto &iter : m_configs) {
    if (iter.first == config.com) {
      continue;
    }
    if (iter.second->port == config.port) {
      string s = iter.first.substr(4, string::npos);  // 4: ttyS
      err_msg = "端口与串口 COM" + s + " 重复";
      Errorf("%s fail: port same %d", __FUNCTION__, config.port);
      return false;
    }
  }

  int enabled_old = m_configs[com]->enabled;
  auto op_logging = [&](const string &res) {
    string op_log = "COM" + config.com.substr(4, string::npos);
    Errorf("config.enable:%d, m_config enable:%d", config.enabled,
           m_configs[com]->enabled);
    if (enabled_old == 0 && config.enabled > 0) {
      Errorf("start");
      OpLog::Instance()->WriteOpLog("admin", "工程配置->端口透传", "启用",
                                    getClientIp(con), op_log, res, "");
    } else if (enabled_old > 0 && config.enabled == 0) {
      Errorf("stop");
      OpLog::Instance()->WriteOpLog("admin", "工程配置->端口透传", "停止",
                                    getClientIp(con), op_log, res, "");
    } else {
      Errorf("modify");
      OpLog::Instance()->WriteOpLog("admin", "工程配置->端口透传", "修改",
                                    getClientIp(con), op_log, res, "");
    }
  };
  int change_service = (config.enabled | m_configs[com]->enabled);
  Errorf("change_service:%d", change_service);
  //检查是否需要更新配置文件
  if (m_configs[com]->port == config.port &&
      m_configs[com]->count == config.count &&
      m_configs[com]->timeout == config.timeout &&
      m_configs[com]->parity == config.parity &&
      m_configs[com]->flow_control == config.flow_control &&
      m_configs[com]->baudrate == config.baudrate &&
      m_configs[com]->databits == config.databits &&
      m_configs[com]->stopbits == config.stopbits &&
      m_configs[com]->enabled == config.enabled) {
    Errorf("%s: %s config is same, not need update", __FUNCTION__, com.c_str());
    return true;
  }

  if (m_configs[com]->enabled > 0) {
    Errorf("%s stop first", __FUNCTION__);
    m_servers[com]->Stop();
  }

  //更新配置到内存
  m_configs[com]->port = config.port;
  m_configs[com]->count =
      config.count > 0 ? config.count : 1;  //保证最小接入个数
  m_configs[com]->parity = config.parity;
  m_configs[com]->flow_control = config.flow_control;
  m_configs[com]->baudrate = config.baudrate;
  m_configs[com]->databits = config.databits;
  m_configs[com]->stopbits = config.stopbits;
  m_configs[com]->timeout = config.timeout > 0 ? config.timeout : 1000;
  m_configs[com]->enabled =
      config.enabled >= 1 ? 1 : 0;  //确保写入只有0 和 1两种情况
  Errorf("%s %s enabled:%d", __FUNCTION__, com.c_str(),
         m_configs[com]->enabled);

  //保存配置文件
  configMemoryToFile();

  //根据端口的新配置，更改监听状态
  if (change_service) {
    if (!updateSerialToNetStatus(config.com, err_msg)) {
      op_logging("失败");
      return false;
    }
  } else {
    Errorf("not update service");
  }

  op_logging("成功");
  return true;
}

//从内存取配置
string PassThrough::GetConfig() {
  int ttys_count = Tty::GetTtysCount();
  Infof("%s ttys_count:%d", __FUNCTION__, ttys_count);
  CJsonObject dest_obj;
  dest_obj.AddEmptySubArray("data");
  dest_obj.Set("error_code", "00");
  dest_obj.Set("error_msg", "Succeed");

  if (m_configs.empty()) {
    configFileToMemory();
  }

  for (auto iter = m_configs.begin(); iter != m_configs.end(); iter++) {
    string com = iter->first;
    CJsonObject obj;
    int baud = 0;
    int stopBit = 0;
    int dataBit = 0;
    std::string flowCtl = "";
    std::string parity = "";
    ComInfo cif;
    auto res = cif.GetPortInfo("/dev/" + m_configs[com]->com, baud, stopBit,
                               dataBit, parity, flowCtl);
    Errorf("res:%d", res);
    obj.Set("com", m_configs[com]->com);
    obj.Set("port", m_configs[com]->port);
    obj.Set("count", m_configs[com]->count);
    obj.Set("baudrate", baud);
    obj.Set("databits", dataBit);
    if (stopBit == 1) {
      obj.Set("stopbits", stopBit);
    } else {
      obj.Set("stopbits", m_configs[com]->stopbits);
    }
    obj.Set("parity", parity);
    obj.Set("flow_control", flowCtl);
    obj.Set("timeout", m_configs[com]->timeout);
    obj.Set("enabled", m_configs[com]->enabled);

    dest_obj["data"].Add(obj);
  }
  return dest_obj.ToString();
}

//初始化：实例化各个透传端口，根据enabled，开启/停止服务
void PassThrough::Init() {
  //读取配置文件到内存
  if (m_configs.size() == 0) {
    configFileToMemory();
  }
  map_flowcontrol["None"] = 0;
  map_flowcontrol["XON/XOFF"] = 1;
  map_flowcontrol["DTR/DSR"] = 2;
  map_flowcontrol["RTS/CTS"] = 2;
  map_parity["None"] = 0;
  map_parity["Odd"] = 1;
  map_parity["Even"] = 2;
  map_parity["Mark"] = 3;
  map_parity["Space"] = 4;

  for (auto iter = m_configs.begin(); iter != m_configs.end(); iter++) {
    string com = iter->first;
    auto &c = iter->second;
    if (m_servers.find(com) == m_servers.end()) {
      shared_ptr<SerialToNet> p = make_shared<SerialToNet>();
      p->SetTcpServerParam(c->port, c->count);
      //把字符串转化为com模块需要的数字
      int parity = (map_parity.find(c->parity) != map_parity.end()
                        ? map_parity[c->parity]
                        : 0);
      int flow_control =
          (map_flowcontrol.find(c->flow_control) != map_flowcontrol.end()
               ? map_flowcontrol[c->flow_control]
               : 0);
      string com_name = "/dev/" + c->com;
      p->SetComParam(com_name, c->baudrate, parity, c->databits, c->stopbits,
                     flow_control, c->timeout);
      m_servers[com] = p;
      Errorf(
          "com:%s, baudrate:%d, parity%s, databit:%d, stopbit:%d, "
          "flow_control:%s, timeout:%d, enabled:%d, port:%d, count:%d",
          com_name.c_str(), c->baudrate, c->parity.c_str(), c->databits,
          c->stopbits, c->flow_control.c_str(), c->timeout, c->enabled, c->port,
          c->count);

      Infof("%s create %s SerialToNet", __FUNCTION__, com.c_str());
      std::string err = "";
      auto res = SetCom(*(iter->second), err);
      if (res < 0) Errorf("%s open failed: %s", __FUNCTION__, err.c_str());
    }
    if (c->enabled == 1) {  // true
      string msg;
      Errorf("Init goto start");
      bool ret = m_servers[com]->Start(msg);
      if (ret == false) {
        m_configs[com]->enabled = 0;
      }
    }
  }

  configMemoryToFile();
  return;
}

bool PassThrough::updateSerialToNetStatus(const string &com, string &err_msg) {
  if (m_configs[com]->enabled > 0) {
    //先停止服务
    //再设置新的参数
    m_servers[com]->SetTcpServerParam(m_configs[com]->port,
                                      m_configs[com]->count);
    string com_name = "/dev/" + com;

    if (File::IsUsed(com_name)) {
      string res;
      err_msg = "启动失败：串口被占用";
      m_configs[com]->enabled = 0;
      configMemoryToFile();
      return false;
    }

    auto &c = m_configs[com];
    int parity =
        (map_parity.find(c->parity) != map_parity.end() ? map_parity[c->parity]
                                                        : 0);
    int flow_control =
        (map_flowcontrol.find(c->flow_control) != map_flowcontrol.end()
             ? map_flowcontrol[c->flow_control]
             : 0);
    m_servers[com]->SetComParam(com_name, c->baudrate, parity, c->databits,
                                c->stopbits, flow_control, c->timeout);
    //最后启动服务
    Errorf("%s goto start", __FUNCTION__);
    bool ret = m_servers[com]->Start(err_msg);
    Errorf("%s %s start finish, result:%d", __FUNCTION__, com.c_str(), ret);
    if (ret == false) {
      m_configs[com]->enabled = 0;
      configMemoryToFile();
    }
    return ret;
  } else {
    m_servers[com]->Stop();
    Errorf("%s %s stop finish", __FUNCTION__, com.c_str());
  }
  return true;
}

int PassThrough::SetCom(const ThroughConfig &config, string &err_msg) {
  std::string comName = "/dev/" + config.com;
  std::string addr = "1";
  auto port = new Com(comName, config.baudrate, map_parity[config.parity], addr,
                      config.databits, config.stopbits,
                      map_flowcontrol[config.flow_control], config.timeout);
  auto res = port->Connect();
  if (res < 0) {
    Errorf("%s port %s open failed", __FUNCTION__, comName.c_str());
    err_msg = "port " + comName + " pen failed";
    return res;
  }
  return port->Close();
}
