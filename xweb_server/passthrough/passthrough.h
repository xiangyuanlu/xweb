#pragma once

#include <handy/handy.h>

#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "common/CJsonObject.h"
#include "common/log.h"
#include "passthrough/serial_to_net.h"

using namespace std;

using namespace handy;
struct ThroughConfig {
  string com;
  int port;   // tcp 监听端口
  int count;  // tcp 监听最大个数
  int baudrate;
  int stopbits;
  int databits;
  string parity;
  string flow_control;
  int timeout;
  int enabled;  // 1-enable 0-disable
};

/*PassThrough
 * 功能：接收配置更改、状态更改、
 * 配置文件：
 */
class PassThrough {
 public:
  static PassThrough *Inst() {
    if (m_inst == nullptr) {
      m_mutex.lock();
      if (m_inst == nullptr) {
        m_inst = new PassThrough();
      }
      m_mutex.unlock();
    }
    return m_inst;
  }

  //设置配置路径
  void SetConfigPath(const string &path) { m_path = path; }

  //初始化
  void Init();

  //更改透传配置
  bool UpdateConfig(const ThroughConfig &config, string &err_msg,
                    const HttpConnPtr &con);

  //从全集16个串口中选取硬件平台对应的个数，如A02只需要6个，C02需要10个
  string GetConfig();
  int SetCom(const ThroughConfig &config, string &err_msg);

 private:
  static PassThrough *m_inst;
  static mutex m_mutex;
  PassThrough() {
    m_configs.clear();
    m_servers.clear();
  }
  ~PassThrough() {
    m_configs.clear();
    m_servers.clear();
  }

  //将配置从文件解析到内存中
  bool configFileToMemory();

  //把内存的配置信息保存到文件中
  bool configMemoryToFile();

  //更改透传状态
  bool updateSerialToNetStatus(const string &name, string &err_msg);

  int comIndex(const string &com) {
    int index = stoi(com.substr(4, string::npos));
    return index;
  }

 private:
  string m_path;
  string m_sConfig;
  map<string, shared_ptr<ThroughConfig>>
      m_configs;  // com to config，只保存最小可用的配置
  map<string, shared_ptr<SerialToNet>> m_servers;  // com to SerialToNet
};
