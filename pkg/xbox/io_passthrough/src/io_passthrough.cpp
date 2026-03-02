#include "common/io_passthrough.h"

#include <fstream>
#include <set>
#include <vector>
#include <thread>
#include <chrono>
#include <nlohmann/json.hpp>

#include "common/log.h"
#include "common/system.h"
#include "common/file.h"

namespace xbrother {
namespace xboard {

IOPassthrough* IOPassthrough::m_inst = nullptr;
std::mutex IOPassthrough::m_mutex;

static IOMapping RBC02_Read_IO_Mapping[] = {
  { IOType::GPIO_FILE,  "/sys/class/xbrother/gpio/di01/value",  "1", "", "DI1" },
  { IOType::GPIO_FILE,  "/sys/class/xbrother/gpio/di02/value",  "2", "", "DI2" },
  { IOType::GPIO_FILE,  "/sys/class/xbrother/gpio/di03/value",  "3", "", "DI3" },
  { IOType::GPIO_FILE,  "/sys/class/xbrother/gpio/di04/value",  "4", "", "DI4" },
  { IOType::GPIO_FILE,  "/sys/class/xbrother/gpio/di05/value",  "5", "", "DI5" },
  { IOType::GPIO_FILE,  "/sys/class/xbrother/gpio/di06/value",  "6", "", "DI6" },
  { IOType::GPIO_FILE,  "/sys/class/xbrother/gpio/di07/value",  "7", "", "DI7" },
  { IOType::GPIO_FILE,  "/sys/class/xbrother/gpio/di08/value",  "8", "", "DI8" },
  { IOType::GPIO_FILE,  "/sys/class/xbrother/gpio/do01/value",  "9", "", "DO1" },
  { IOType::GPIO_FILE,  "/sys/class/xbrother/gpio/do02/value",  "10", "", "DO2" }
};

static IOMapping RBC02_Write_IO_Mapping[] = {
  { IOType::GPIO_FILE,  "/sys/class/xbrother/gpio/dO01/value",  "1", "", "DO1" },
  { IOType::GPIO_FILE,  "/sys/class/xbrother/gpio/dO02/value",  "2", "", "DO2" }
};



std::string GetIOTypeByMachineType(std::string machine_type) {
  
  if (machine_type == "RBC02" || machine_type == "RBC02-PHX" || 
      machine_type == "RBC02-PRO") {
    // 支持RBC02模拟量
    return "rbc02_av";
  } else if (machine_type == "RBA02") {
    // 仅支持GPIO
    return "gpio_file";
  } else if (machine_type == "XBM") {
    // 电池网关
    return "battery";
  }
  
  return "gpio_file";  // 默认
}


uint32_t GetIndexInfoByMachineTypeAndIOName(std::string machine_type, std::string io_name) {
  uint32_t index = 0;
  if (machine_type == "RBC02" || machine_type == "RBC02-PHX" || 
      machine_type == "RBC02-PRO") {
    // 支持RBC02模拟量
    for (int i = 0; i < sizeof(RBC02_Read_IO_Mapping) / sizeof(RBC02_Read_IO_Mapping[0]); i++) {
      if (RBC02_Read_IO_Mapping[i].name == io_name) {
        index = i;
        break;
      }
    }
    return index;
  }
  
  return index;  // 默认
}

bool IOPassthrough::configFileToMemory() {
  if (config_path_.empty()) {
    Errorf("IOPassthrough: config path is empty");
    return false;
  }

  std::ifstream file(config_path_);
  if (!file.is_open()) {
    Errorf("IOPassthrough: Failed to open config file: %s", config_path_.c_str());
    return false;
  }

  try {
    nlohmann::json root;
    file >> root;
    file.close();

    configs_.clear();

    if (!root.contains("data") || !root["data"].is_array()) {
      Errorf("IOPassthrough: Invalid config format");
      return false;
    }

    // 从顶层读取port、client_count、enabled
    port_ = root.value("port", 0);
    client_count_ = root.value("client_count", 100);
    // 从顶层读取enabled，如果不存在则默认为0
    enabled_ = root.value("enabled", 0);
    // 不再读取allowed_ips，改为从实际连接中获取

    // 向后兼容：如果顶层没有enabled，尝试从第一个数组元素中读取
    if (!root.contains("enabled") && root["data"].is_array() && root["data"].size() > 0) {
      const auto& first_item = root["data"][0];
      if (first_item.contains("enabled")) {
        enabled_ = first_item.value("enabled", 0);
      }
    }

    for (const auto& item : root["data"]) {
      auto config = std::make_shared<IOPassthroughConfig>();
      config->name = item.value("name", "");
      // enabled字段已移到顶层，这里不再从数组元素中读取
      // 使用全局enabled
      config->enabled = enabled_;

      // 解析Modbus地址
      config->modbus_address = item.value("modbus_address", 0xFFFF);
      std::string machine_type = System::GetMachineType();
  
      // 解析IO映射
      std::string type_str = GetIOTypeByMachineType(machine_type);
      if (type_str == "gpio_file") {
        config->io_mapping.type = IOType::GPIO_FILE;
      } else if (type_str == "thunder_a") {
        config->io_mapping.type = IOType::THUNDER_A;
      } else {
        config->io_mapping.type = IOType::GPIO_FILE;
      }
      uint32_t index = GetIndexInfoByMachineTypeAndIOName(machine_type, config->name);
      config->io_mapping.path = RBC02_Read_IO_Mapping[index].path;
      config->io_mapping.channel = RBC02_Read_IO_Mapping[index].channel;
      config->io_mapping.mode_path = RBC02_Read_IO_Mapping[index].mode_path;
      config->io_mapping.name = config->name;

      if (!config->name.empty()) {
        std::string config_name = config->name;
        configs_[config_name] = config;
        Infof("IOPassthrough: Loaded config: name=%s, modbus_address=%u", 
             config_name.c_str(), config->modbus_address);
      }
    }

    return true;
  } catch (const std::exception& e) {
    Errorf("IOPassthrough: Failed to parse config: %s", e.what());
    return false;
  }
}

bool IOPassthrough::configMemoryToFile() {
  if (config_path_.empty() || configs_.empty()) {
    Errorf("IOPassthrough: Cannot save config");
    return false;
  }

  try {
    nlohmann::json root;
    root["error_code"] = "00";
    root["error_msg"] = "Succeed";
    
    // 将port、client_count、enabled放在顶层
    root["port"] = port_;
    root["client_count"] = client_count_;
    root["enabled"] = enabled_;

    // 获取当前已连接的IP列表
    std::vector<std::string> connected_ips = GetConnectedIPs();
    root["connected_ips"] = nlohmann::json::array();
    if (!connected_ips.empty()) {
      for (const auto& ip : connected_ips) {
        root["connected_ips"].push_back(ip);
      }
    } else {
      root["connected_ips"].push_back("");
    }
    root["data"] = nlohmann::json::array();

    for (const auto& iter : configs_) {
      const std::string& name = iter.first;
      const auto& config = iter.second;
      nlohmann::json item;
      item["name"] = config->name;
      item["modbus_address"] = config->modbus_address;
      // enabled字段已移到顶层，不再放在数组元素中

      // IO映射
      nlohmann::json io_map;
      std::string type_str = "gpio_file";
      switch (config->io_mapping.type) {
        case IOType::GPIO_FILE:
          type_str = "gpio_file";
          break;
        case IOType::THUNDER_A:
          type_str = "thunder_a";
          break;
        case IOType::RBC02_AV:
          type_str = "rbc02_av";
          break;
        case IOType::RBC_AV:
          type_str = "rbc_av";
          break;
        case IOType::RBB_AV:
          type_str = "rbb_av";
          break;
        case IOType::BATTERY:
          type_str = "battery";
          break;
        default:
          type_str = "gpio_file";
          break;
      }
      io_map["type"] = type_str;
      io_map["path"] = config->io_mapping.path;
      io_map["channel"] = config->io_mapping.channel;
      io_map["mode_path"] = config->io_mapping.mode_path;
      item["io_mapping"] = io_map;

      root["data"].push_back(item);
    }

    std::ofstream file(config_path_.c_str());
    file << root.dump(2);
    file.close();

    Errorf("IOPassthrough: Saved config to %s", config_path_.c_str());
    return true;
  } catch (const std::exception& e) {
    Errorf("IOPassthrough: Failed to save config: %s", e.what());
    return false;
  } catch (...) {
    Errorf("IOPassthrough: Failed to save config: unknown error");
    return false;
  }
}

void IOPassthrough::Init() {
  if (configs_.empty()) {
    configFileToMemory();
  }
  try {
  // 如果端口有效且全局enabled为1，创建一个IOToNet实例
  if (port_ > 0 && enabled_ == 1) {
    // 收集所有配置的Modbus地址映射（当全局enabled为1时，所有配置都启用）
    std::map<uint16_t, std::vector<IOMapping>> modbus_io_map;
    std::vector<std::pair<std::string, std::shared_ptr<IOPassthroughConfig>>> enabled_configs;
    for (const auto& iter : configs_) {
      const std::string& name = iter.first;
      const auto& config = iter.second;
      // 全局enabled为1时，所有配置都启用
      if (enabled_ == 1) {
        Errorf("IOPassthrough: Created IOToNet step4 modbus_address in %u", config->modbus_address);
        enabled_configs.push_back({name, config});
        if (config->modbus_address != 0xFFFF) {
          modbus_io_map[config->modbus_address].push_back(config->io_mapping);
        }
        // 记录配置名称到端口的映射
        name_to_port_[name] = port_;
      }
    }

    // 如果该端口还没有服务器实例，创建一个
    if (port_servers_.find(port_) == port_servers_.end()) {
      // 创建IOToNet实例
      auto server = std::make_shared<IOToNet>();
      server->SetTcpServerParam(port_, client_count_);

      // 设置IO映射（通过Modbus地址）
      if (!modbus_io_map.empty()) {
        server->SetIOMappingsByModbus(modbus_io_map);
        Infof("IOPassthrough: Created IOToNet for port %d with %zu Modbus mappings, max_clients=%d", 
              port_, modbus_io_map.size(), client_count_);
      } else {
        // 如果没有Modbus地址，使用IO名称映射
        std::map<std::string, IOMapping> io_mappings;
        for (const auto& name_config : enabled_configs) {
          io_mappings[name_config.second->name] = name_config.second->io_mapping;
        }
        server->SetIOMappings(io_mappings);
        Infof("IOPassthrough: Created IOToNet for port %d with %zu IO mappings, max_clients=%d", 
              port_, io_mappings.size(), client_count_);
      }

      port_servers_[port_] = server;

      // 启动服务器
      std::string err_msg;
      bool ret = server->Start(err_msg);
      if (!ret) {
        Errorf("IOPassthrough: Failed to start server on port %d: %s", port_, err_msg.c_str());
        // 标记全局enabled为未启用
        enabled_ = 0;
      } else {
        Infof("IOPassthrough: Started server on port %d, supporting multiple client connections", port_);
      }
    } else {
      // 端口已存在，更新映射关系
      // 这里可以重新设置映射，但为了简化，暂时不处理
      Infof("IOPassthrough: Port %d server already exists", port_);
    }
  }
  } catch (const std::exception& e) {
    Errorf("IOPassthrough::Init %s", e.what());
  }
  configMemoryToFile();
}

bool IOPassthrough::UpdateConfig(const IOPassthroughConfig& config, std::string& err_msg,
                                 const handy::HttpConnPtr* con) {
  if (config_path_.empty()) {
    err_msg = "IO透传配置文件不存在";
    return false;
  }

  if (config.name.empty()) {
    err_msg = "IO透传，IO名称不能为空";
    return false;
  }

  // 记录旧状态用于操作日志（在HTTP处理函数中使用）
  (void)con;  // 暂时不使用，日志在HTTP处理函数中记录

  // 如果配置不存在，创建新配置
  if (configs_.find(config.name) == configs_.end()) {
    // 新配置时，如果io_mapping为空，根据设备类型设置默认值
    IOPassthroughConfig new_config_with_default = config;
    if (new_config_with_default.io_mapping.path.empty()) {
      std::string machine_type = System::GetMachineType();
      std::string type_str = GetIOTypeByMachineType(machine_type);
      if (type_str == "gpio_file") {
        new_config_with_default.io_mapping.type = IOType::GPIO_FILE;
      } else if (type_str == "thunder_a") {
        new_config_with_default.io_mapping.type = IOType::THUNDER_A;
      } else if (type_str == "rbc02_av") {
        new_config_with_default.io_mapping.type = IOType::RBC02_AV;
      } else if (type_str == "rbc_av") {
        new_config_with_default.io_mapping.type = IOType::RBC_AV;
      } else if (type_str == "rbb_av") {
        new_config_with_default.io_mapping.type = IOType::RBB_AV;
      } else if (type_str == "battery") {
        new_config_with_default.io_mapping.type = IOType::BATTERY;
      } else {
        new_config_with_default.io_mapping.type = IOType::GPIO_FILE;
      }
      new_config_with_default.io_mapping.name = config.name;
      // path、channel、mode_path保持为空，后续可以通过其他方式设置
    }
    configs_[config.name] = std::make_shared<IOPassthroughConfig>(new_config_with_default);
  } else {
    // 更新配置，但保留原有的io_mapping（如果新配置的io_mapping为空或未设置）
    auto old_config = configs_[config.name];
    IOPassthroughConfig updated_config = config;
    // 如果新配置的io_mapping.path为空，保留原有的io_mapping
    if (updated_config.io_mapping.path.empty() && !old_config->io_mapping.path.empty()) {
      updated_config.io_mapping = old_config->io_mapping;
    }
    *configs_[config.name] = updated_config;
  }

  // 保存配置
  configMemoryToFile();

  // 重新初始化所有服务（因为映射关系可能改变）
  try {
    Init();
  } catch (const std::exception& e) {
    err_msg = std::string("初始化失败: ") + e.what();
    return false;
  }

  return true;
}

bool IOPassthrough::UpdateGlobalConfig(int port, int client_count, 
                                       int enabled, std::string& err_msg) {
  if (config_path_.empty()) {
    err_msg = "IO透传配置文件不存在";
    return false;
  }

  if (port > 65535 || port <= 0) {
    err_msg = "IO透传，端口异常: " + std::to_string(port);
    return false;
  }

  if (client_count <= 0 || client_count > 100) {
    err_msg = "IO透传，客户端数量异常: " + std::to_string(client_count);
    return false;
  }

  int old_port = port_;
  int old_enabled = enabled_;
  port_ = port;
  client_count_ = client_count;
  enabled_ = (enabled >= 1) ? 1 : 0;  // 确保只有0和1两种值
  Errorf("UpdateGlobalConfig enabled_ %d", enabled);
  // 保存配置
  configMemoryToFile();
  // 如果端口改变或enabled状态改变，需要重新初始化服务
  if (old_port != port_ || old_enabled != enabled_) {
    // 停止旧端口的服务器（异步停止，避免长时间等待）
    if (port_servers_.find(old_port) != port_servers_.end()) {
      auto old_server = port_servers_[old_port];
      port_servers_[old_port]->Stop();
      port_servers_.erase(old_port);
    }

    // 重新初始化所有服务
    try {
      Init();
    } catch (const std::exception& e) {
      err_msg = std::string("初始化失败: ") + e.what();
      return false;
    }
  } else {
    // 端口未改变，只需要更新现有服务器的参数
    if (port_servers_.find(port_) != port_servers_.end()) {
      auto server = port_servers_[port_];
      server->Stop();
      server->SetTcpServerParam(port_, client_count_);
      std::string start_err_msg;
      if (!server->Start(start_err_msg)) {
        err_msg = std::string("重启服务器失败: ") + start_err_msg;
        return false;
      }
    }
  }
  Errorf("UpdateGlobalConfig step 3");
  return true;
}

bool IOPassthrough::updateIOToNetStatus(const std::string& name, std::string& err_msg) {
  // 此函数已不再需要，因为Init()会重新初始化所有服务
  // 保留函数签名以保持接口兼容性
  return true;
}

std::string IOPassthrough::GetConfig() {
  if (configs_.empty()) {
    Errorf("GetConfig empty %d", configs_.empty());
    configFileToMemory();
  }

  nlohmann::json root;
  root["error_code"] = "00";
  root["error_msg"] = "Succeed";
  
  // 将port、client_count、allowed_ips、enabled放在顶层
  root["port"] = port_;
  root["client_count"] = client_count_;
  root["enabled"] = enabled_;
  Errorf("GetConfig enabled %d", enabled_);
  // 不再保存allowed_ips，改为从实际连接中获取connected_ips
  root["data"] = nlohmann::json::array();

  std::vector<std::string> connected_ips = GetConnectedIPs();
  root["connected_ips"] = nlohmann::json::array();
  Errorf("IOPassthrough::GetConfig connected_ips size %d", connected_ips.size());
  if (!connected_ips.empty()) {
    for (const auto& ip : connected_ips) {
      root["connected_ips"].push_back(ip);
    }
  } else {
    root["connected_ips"].push_back("");
  }

  for (const auto& iter : configs_) {
    const std::string& name = iter.first;
    const auto& config = iter.second;
    nlohmann::json item;
    item["name"] = config->name;
    item["modbus_address"] = config->modbus_address;
    // enabled字段已移到顶层，不再放在数组元素中

    // 前端接口不返回io_mapping字段
    root["data"].push_back(item);
  }

  return root.dump();
}

std::vector<std::string> IOPassthrough::GetConnectedIPs() {
  std::vector<std::string> all_connected_ips;
  std::set<std::string> unique_ips;
  try {
    // 从所有端口的服务器中收集已连接的IP
    for (const auto& pair : port_servers_) {
      if (pair.second) {
        std::vector<std::string> ips = pair.second->GetConnectedIPs();
        for (const auto& ip : ips) {
          if (unique_ips.find(ip) == unique_ips.end()) {
            unique_ips.insert(ip);
            all_connected_ips.push_back(ip);
          }
        }
      }
    }
  } catch (const std::exception& e) {
    Errorf("IOPassthrough::GetConnectedIPs: %s", e.what());
  } catch (...) {
    Errorf("IOPassthrough::GetConnectedIPs: unknown error");
  }
  
  return all_connected_ips;
}

}  // namespace xboard
}  // namespace xbrother

