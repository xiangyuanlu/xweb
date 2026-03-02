#pragma once

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <chrono>

#include "io_to_net.h"

// Forward declaration
namespace handy {
struct HttpConnPtr;
}

namespace xbrother {
namespace xboard {

// IO透传配置
struct IOPassthroughConfig {
  std::string name;        // IO名称标识
  uint16_t modbus_address; // Modbus寄存器地址（0-65535），用于通过Modbus地址访问IO
  IOMapping io_mapping;    // IO映射配置
  int enabled;             // 启用状态 (0/1)
};

// IO透传管理类（类似PassThrough）
class IOPassthrough {
 public:
  static IOPassthrough* Inst() {
    if (m_inst == nullptr) {
      m_mutex.lock();
      if (m_inst == nullptr) {
        m_inst = new IOPassthrough();
      }
      m_mutex.unlock();
    }
    return m_inst;
  }

  // 设置配置路径
  void SetConfigPath(const std::string& path) { config_path_ = path; }

  // 初始化
  void Init();

  // 更新IO配置
  bool UpdateConfig(const IOPassthroughConfig& config, std::string& err_msg,
                    const handy::HttpConnPtr* con = nullptr);
  
  // 更新全局配置（port、client_count、enabled）
  bool UpdateGlobalConfig(int port, int client_count, int enabled, std::string& err_msg);

  // 获取配置
  std::string GetConfig();

  // 获取当前已连接的客户端IP列表
  std::vector<std::string> GetConnectedIPs();

  // 检查IO透传是否已启用
  bool IsEnabled() const { return enabled_ == 1; }

 private:
  static IOPassthrough* m_inst;
  static std::mutex m_mutex;

  IOPassthrough() {
    port_ = 0;
    client_count_ = 100;
    enabled_ = 0;
    configs_.clear();
    port_servers_.clear();
    name_to_port_.clear();
  }

  ~IOPassthrough() {
    // 异步停止所有服务器，避免析构时长时间等待join
    std::vector<std::thread> stop_threads;
    for (auto& iter : port_servers_) {
      if (iter.second) {
        // 在独立线程中停止，避免阻塞析构
        auto server = iter.second;
        stop_threads.emplace_back([server]() {
          try {
            server->Stop();
          } catch (...) {
            // 析构函数中静默处理异常，避免日志系统已关闭的问题
          }
        });
      }
    }
    
    // 使用detach让线程在后台完成，避免阻塞析构
    for (auto& t : stop_threads) {
      if (t.joinable()) {
        t.detach();
      }
    }
    
    // 给一个短暂延迟，让停止操作开始
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    
    configs_.clear();
    port_servers_.clear();
    name_to_port_.clear();
  }

  // 从文件解析配置到内存
  bool configFileToMemory();

  // 从内存保存配置到文件
  bool configMemoryToFile();

  // 更新IO透传状态
  bool updateIOToNetStatus(const std::string& name, std::string& err_msg);

 private:
  std::string config_path_;
  int port_;                              // TCP监听端口（全局唯一）
  int client_count_;                      // 最大客户端连接数
  int enabled_;                           // 全局启用状态 (0/1)
  std::map<std::string, std::shared_ptr<IOPassthroughConfig>> configs_;  // name to config
  std::map<int, std::shared_ptr<IOToNet>> port_servers_;                 // port to IOToNet (一个端口对应一个实例)
  std::map<std::string, int> name_to_port_;                             // name to port (配置名称到端口的映射)
};

}  // namespace xboard
}  // namespace xbrother

