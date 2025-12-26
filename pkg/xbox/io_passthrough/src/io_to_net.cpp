#include "common/io_to_net.h"

#include <absl/strings/numbers.h>
#include <absl/strings/string_view.h>
#include <chrono>
#include <fcntl.h>
#include <fstream>
#include <linux/ioctl.h>
#include <linux/types.h>
#include <nlohmann/json.hpp>
#include <set>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

#include "common/log.h"
#include "common/tcp_server.h"
#include "pkg/util/checkfunc/check_func.h"

// 参考iio/protocol/io_utils.cpp的实现，支持不同采集器类型
namespace {
using namespace xbrother::xboard;

// IOCTL定义（参考io_utils.h）
#define TAIO_IOCTL_BASE 'A'
#define SET_ALARM_LED_STA _IOWR(TAIO_IOCTL_BASE, 0, int)
#define SET_STATUS_LED_STA _IOWR(TAIO_IOCTL_BASE, 1, int)
#define SET_GPIO_PRSNT_STA _IOWR(TAIO_IOCTL_BASE, 2, int)
#define SET_DO1_STA _IOWR(TAIO_IOCTL_BASE, 3, int)
#define SET_DO2_STA _IOWR(TAIO_IOCTL_BASE, 4, int)
#define GET_ALARM_LED_STA _IOWR(TAIO_IOCTL_BASE, 5, int)
#define GET_STATUS_LED_STA _IOWR(TAIO_IOCTL_BASE, 6, int)
#define GET_GPIO_PRSNT_STA _IOWR(TAIO_IOCTL_BASE, 7, int)
#define GET_DO1_STA _IOR(TAIO_IOCTL_BASE, 8, int)
#define GET_DO2_STA _IOR(TAIO_IOCTL_BASE, 9, int)
#define GET_DI1_STA _IOR(TAIO_IOCTL_BASE, 10, int)
#define GET_DI2_STA _IOR(TAIO_IOCTL_BASE, 11, int)
#define GET_DI3_STA _IOR(TAIO_IOCTL_BASE, 12, int)
#define GET_DI4_STA _IOR(TAIO_IOCTL_BASE, 13, int)
#define GET_DI5_STA _IOR(TAIO_IOCTL_BASE, 14, int)
#define GET_DI6_STA _IOR(TAIO_IOCTL_BASE, 15, int)
#define GET_DI7_STA _IOR(TAIO_IOCTL_BASE, 16, int)
#define GET_DI8_STA _IOR(TAIO_IOCTL_BASE, 17, int)

static IOMapping RBC02_Read_IO_Mapping[] = {
  {
    IOType::GPIO_FILE,  "IOType::GPIO_FILE",  "1",  
    "IOType::GPIO_FILE", "RBC02_AV"
  },
  {
    IOType::GPIO_FILE,  "/sys/class/gpio/gpio43/value",  "2",  
    "/sys/class/gpio/gpio43/value", "RBC02_AV"
  },
  {
    IOType::GPIO_FILE,  "/sys/class/gpio/gpio46/value",  "3",  
    "/sys/class/gpio/gpio46/value", "RBC02_AV"
  },
  {
    IOType::GPIO_FILE,  "/sys/class/gpio/gpio47/value",  "4",  
    "/sys/class/gpio/gpio47/value", "RBC02_AV"
  },
};


// 通用GPIO文件读写
std::pair<int, int> GetIO(const std::string& path) {
  int fd = ::open(path.c_str(), O_RDONLY);
  if (fd < 0) {
    return {-1, 0};
  }
  char buffer[64];
  int size = ::read(fd, buffer, 64);
  ::close(fd);
  if (size <= 0) {
    return {-2, 0};
  }
  int value;
  if (absl::SimpleAtoi(absl::string_view(buffer, size), &value)) {
    return {0, value};
  }
  return {-3, 0};
}

int SetIO(const std::string& path, int value) {
  int fd = ::open(path.c_str(), O_WRONLY);
  if (fd < 0) {
    return -1;
  }
  char buffer[1];
  buffer[0] = (value == 0) ? '0' : '1';
  int size = ::write(fd, buffer, 1);
  ::close(fd);
  if (size <= 0) {
    return -2;
  }
  return 0;
}

// 雷电A IO读取（参考IOUtils::GetThunderAIO）
std::pair<int, int> GetThunderAIO(const std::string& path, const std::string& channelName) {
  int channel = 0;
  absl::SimpleAtoi(channelName, &channel);

  if (path == "/dev/thunderA-gpio") {  // 内置板卡IO
    if (channel <= 0 || channel > 10) {  // channel 从 [1-10]
      return {-1, 0};
    }
    int fd = ::open(path.c_str(), O_RDWR);
    if (fd < 0) {
      return {-2, 0};
    }
    unsigned long IOReq[] = {
        SET_ALARM_LED_STA, GET_DI1_STA, GET_DI2_STA, GET_DI3_STA, GET_DI4_STA,
        GET_DI5_STA, GET_DI6_STA, GET_DI7_STA, GET_DI8_STA, GET_DO1_STA, GET_DO2_STA,
    };
    int value;
    int rc = ::ioctl(fd, IOReq[channel], &value);
    ::close(fd);
    if (rc != 0) {
      return {-3, 0};
    }
    return {0, value};
  } else {  // 外置板卡IO (/dev/iotca64xx)
    if (channel < 0 || channel > 15) {  // channel 从 [0-15]
      return {-1, 0};
    }
    int fd = ::open(path.c_str(), O_RDWR);
    if (fd < 0) {
      return {-2, 0};
    }
    ::lseek(fd, channel, SEEK_SET);
    char value;
    int sz = ::read(fd, &value, 1);
    ::close(fd);
    if (sz <= 0) {
      return {-3, 0};
    }
    return {0, value};
  }
}

// 雷电A IO写入（参考IOUtils::SetThunderAIO）
int SetThunderAIO(const std::string& path, const std::string& channelName, int value) {
  int channel = 0;
  absl::SimpleAtoi(channelName, &channel);

  if (path == "/dev/thunderA-gpio") {  // 内置板卡IO
    if (channel < 9 || channel > 10) {  // channel 从 [9-10] 可写
      return -1;
    }
    int fd = ::open(path.c_str(), O_RDWR);
    if (fd < 0) {
      return -2;
    }
    unsigned long IOReq[] = {
        SET_ALARM_LED_STA, GET_DI1_STA, GET_DI2_STA, GET_DI3_STA, GET_DI4_STA,
        GET_DI5_STA, GET_DI6_STA, GET_DI7_STA, GET_DI8_STA, SET_DO1_STA, SET_DO2_STA,
    };
    int rc = ::ioctl(fd, IOReq[channel], &value);
    ::close(fd);
    if (rc != 0) {
      return -3;
    }
    return 0;
  } else {  // 外置板卡IO
    if (channel < 12 || channel > 15) {  // channel 从 [12-15] 可写
      return -1;
    }
    int fd = ::open(path.c_str(), O_RDWR);
    if (fd < 0) {
      return -2;
    }
    ::lseek(fd, channel, SEEK_SET);
    char valSetting = value;
    int sz = ::write(fd, &valSetting, 1);
    ::close(fd);
    if (sz <= 0) {
      return -3;
    }
    return 0;
  }
}

// RBC02模拟量读取（参考IOUtils::GetRBC02AV）
std::pair<int, float> GetRBC02AV(const std::string& path, const std::string& channelName) {
  auto result = GetIO(path);
  if (result.first == 0) {  // 要自动判断是电压模式还是电流模式
    int channel = 0;
    absl::SimpleAtoi(channelName, &channel);
    int AVMode = 0;  // 0是电压模式，1是电流模式
    switch (channel) {
      case 1: {
        auto rc_result = GetIO("/sys/class/gpio/gpio42/value");
        AVMode = (rc_result.second == 0) ? 0 : 1;
      } break;
      case 2: {
        auto rc_result = GetIO("/sys/class/gpio/gpio43/value");
        AVMode = (rc_result.second == 0) ? 0 : 1;
      } break;
      case 3: {
        auto rc_result = GetIO("/sys/class/gpio/gpio46/value");
        AVMode = (rc_result.second == 0) ? 0 : 1;
      } break;
      case 4: {
        auto rc_result = GetIO("/sys/class/gpio/gpio47/value");
        AVMode = (rc_result.second == 0) ? 0 : 1;
      } break;
      default:
        break;
    }
    float rate = (AVMode == 0) ? (1.0f / (1 << 12) * 3.3f / 0.6173f)
                               : (1.0f / (1 << 12) * 3.3f / (0.6173f * 255) * 1000);
    return {0, rate * result.second};
  }
  return {-1, 0.0f};
}

// RBC模拟量读取（参考IOUtils::GetRBCAV）
std::pair<int, float> GetRBCAV(const std::string& path, const std::string& channelTxt,
                               const std::string& modePath) {
  int channel = 0;
  absl::SimpleAtoi(channelTxt, &channel);
  if (channel < 2 || channel > 9) {
    return {-1, 0.0f};
  }
  std::ifstream adc(path);
  if (!adc) {
    return {-2, 0.0f};  // 打开设备失败
  }
  std::string line;
  for (int i = 1; std::getline(adc, line); i++) {
    if (i == channel) {
      int adVal;
      absl::SimpleAtoi(absl::string_view(line.data() + 2), &adVal);
      auto rc_result = GetIO(modePath);
      int mode = rc_result.second;
      if (mode == 1) {  // 电流模式
        return {0, adVal / 183.0f};
      }
      return {0, adVal / 720.0f};
    }
  }
  return {0, 0.0f};
}

// RBB模拟量读取（参考IOUtils::GetRBBAV）
std::pair<int, float> GetRBBAV(const std::string& path, const std::string& channelTxt,
                               const std::string& modePath) {
  int channel = 0;
  absl::SimpleAtoi(channelTxt, &channel);
  if (channel < 2 || channel > 9) {
    return {-1, 0.0f};
  }
  std::ifstream adc(path);
  if (!adc) {
    return {-2, 0.0f};  // 打开设备失败
  }
  std::string line;
  for (int i = 1; std::getline(adc, line); i++) {
    if (i == channel) {
      int adVal;
      absl::SimpleAtoi(absl::string_view(line.data() + 2), &adVal);
      auto rc_result = GetIO(modePath);
      int mode = rc_result.second;
      if (mode == 1) {  // 电流模式
        return {0, adVal / 185.0f};
      }
      return {0, adVal / 720.0f};
    }
  }
  return {0, 0.0f};
}

// 电池读取（参考IOUtils::GetBattery）
std::pair<int, float> GetBattery(const std::string& path, const std::string& channelTxt,
                                 const std::string& modePath) {
  int channel = 0;
  absl::SimpleAtoi(channelTxt, &channel);
  SetIO(modePath, channel);
  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  std::ifstream adc(path);
  if (!adc) {
    return {-1, 0.0f};  // 打开设备失败
  }
  std::string line;
  for (int i = 1; std::getline(adc, line); i++) {
    if (i == channel + 1) {
      int adVal;
      absl::SimpleAtoi(absl::string_view(line.data() + 2), &adVal);
      return {0, adVal / 33.67f};
    }
  }
  return {-2, 0.0f};
}

// IO读取实现（参考iio实现，支持不同采集器类型）
std::pair<int, int> ReadIOByType(const IOMapping& mapping) {
  switch (mapping.type) {
    case IOType::GPIO_FILE:
      return GetIO(mapping.path);

    case IOType::THUNDER_A:
      return GetThunderAIO(mapping.path, mapping.channel);

    case IOType::RBC02_AV: {
      // RBC02模拟量返回浮点数，这里转换为整数（乘以1000）
      auto result = GetRBC02AV(mapping.path, mapping.channel);
      if (result.first == 0) {
        return {0, static_cast<int>(result.second * 1000)};
      }
      return {result.first, 0};
    }

    case IOType::RBC_AV: {
      auto result = GetRBCAV(mapping.path, mapping.channel, mapping.mode_path);
      if (result.first == 0) {
        return {0, static_cast<int>(result.second * 1000)};
      }
      return {result.first, 0};
    }

    case IOType::RBB_AV: {
      auto result = GetRBBAV(mapping.path, mapping.channel, mapping.mode_path);
      if (result.first == 0) {
        return {0, static_cast<int>(result.second * 1000)};
      }
      return {result.first, 0};
    }

    case IOType::BATTERY: {
      auto result = GetBattery(mapping.path, mapping.channel, mapping.mode_path);
      if (result.first == 0) {
        return {0, static_cast<int>(result.second * 1000)};
      }
      return {result.first, 0};
    }

    default:
      return {-1, 0};  // 不支持的类型
  }
}

// IO写入实现（参考iio实现）
int WriteIOByType(const IOMapping& mapping, int value) {
  switch (mapping.type) {
    case IOType::GPIO_FILE:
      return SetIO(mapping.path, value);

    case IOType::THUNDER_A:
      return SetThunderAIO(mapping.path, mapping.channel, value);

    case IOType::RBC02_AV:
    case IOType::RBC_AV:
    case IOType::RBB_AV:
    case IOType::BATTERY:
      // 模拟量类型通常只读，不支持写入
      return -1;

    default:
      return -1;  // 不支持的类型
  }
}
}  // namespace

namespace xbrother {
namespace xboard {

// 简单的TCP服务器包装类（使用XTcpServer的接口）
class SimpleTcpServerWrapper : public ITcpServer {
 public:
  SimpleTcpServerWrapper() : server_(nullptr) {}

  bool Start(int port, int max_clients) override {
    if (server_ != nullptr) {
      server_->Stop();
      delete server_;
    }
    server_ = new XTcpServer();
    server_->SetParam(port, max_clients);
    return server_->Start();
  }

  void Stop() override {
    if (server_) {
      server_->Stop();
      delete server_;
      server_ = nullptr;
    }
  }

  void SendToClient(int client_fd, const std::vector<uint8_t>& data) override {
    // XTcpServer没有直接发送到特定客户端的接口
    // 这里使用广播，实际应该维护client_fd映射并单独发送
    if (server_ && server_->IsListen()) {
      std::string msg(data.begin(), data.end());
      server_->BroadcastMsg(msg);
    }
  }

  void Broadcast(const std::vector<uint8_t>& data) override {
    if (server_ && server_->IsListen()) {
      std::string msg(data.begin(), data.end());
      server_->BroadcastMsg(msg);
    }
  }

  void SetRecvCallback(
      std::function<void(int client_fd, const std::vector<uint8_t>& data)> callback) override {
    recv_callback_ = callback;
    if (server_) {
      // 设置XTcpServer的回调，将string转换为vector<uint8_t>
      server_->SetCallback([this](int fd, int port, const std::string& msg) {
        if (recv_callback_) {
          std::vector<uint8_t> data(msg.begin(), msg.end());
          recv_callback_(fd, data);
        }
      });
    }
  }

  XTcpServer* GetServer() { return server_; }

 private:
  XTcpServer* server_;
  std::function<void(int client_fd, const std::vector<uint8_t>& data)> recv_callback_;
};

IOToNet::IOToNet()
    : status_(IOToNetStatus::Stopped),
      server_port_(0),
      max_clients_(5),
      tcp_server_(nullptr) {
}

IOToNet::~IOToNet() {
  Stop();
  if (tcp_server_) {
    delete tcp_server_;
    tcp_server_ = nullptr;
  }
}

bool IOToNet::SetTcpServerParam(int server_port, int client_count) {
  server_port_ = server_port;
  max_clients_ = (client_count > 0 && client_count <= 10) ? client_count : 5;
  return true;
}

bool IOToNet::SetIOMappings(const std::map<std::string, IOMapping>& io_mappings) {
  std::lock_guard<std::mutex> lock(mtx_);
  io_mappings_ = io_mappings;
  Infof("IOToNet: Set %zu IO mappings", io_mappings.size());
  return true;
}

bool IOToNet::SetIOMappingsByModbus(const std::map<uint16_t, IOMapping>& modbus_io_map) {
  std::lock_guard<std::mutex> lock(mtx_);
  
  // 清空现有映射
  io_mappings_.clear();
  modbus_to_name_.clear();
  name_to_modbus_.clear();
  
  // 建立双向映射
  for (const auto& iter : modbus_io_map) {
    uint16_t modbus_addr = iter.first;
    const IOMapping& mapping = iter.second;
    
    // 使用IO名称作为key（如果没有名称，使用Modbus地址作为名称）
    std::string io_name = mapping.name.empty() ? 
                          ("modbus_" + std::to_string(modbus_addr)) : 
                          mapping.name;
    
    io_mappings_[io_name] = mapping;
    modbus_to_name_[modbus_addr] = io_name;
    name_to_modbus_[io_name] = modbus_addr;
  }
  
  Infof("IOToNet: Set %zu Modbus IO mappings", modbus_io_map.size());
  return true;
}

bool IOToNet::Start(std::string& err_msg) {
  if (status_ == IOToNetStatus::Started) {
    Infof("IOToNet: Already started on port %d", server_port_);
    return true;
  }

  if (io_mappings_.empty()) {
    err_msg = "No IO mappings configured";
    Errorf("IOToNet: %s", err_msg.c_str());
    return false;
  }

  // 创建TCP服务器
  if (tcp_server_ == nullptr) {
    tcp_server_ = new XTcpServer();
  }
  
  // 设置TCP服务器参数
  tcp_server_->SetParam(server_port_, max_clients_);
  
  // 设置TCP接收回调
  TcpRecvProcess recv_process = 
      std::bind(&IOToNet::tcpRecvProcess, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
  tcp_server_->SetCallback(recv_process);

  // 启动TCP服务器
  if (!tcp_server_->Start()) {
    err_msg = "Failed to start TCP server on port " + std::to_string(server_port_);
    Errorf("IOToNet: %s", err_msg.c_str());
    return false;
  }

  status_ = IOToNetStatus::Started;

  Infof("IOToNet: Started on port %d, %zu IO mappings", server_port_, io_mappings_.size());
  return true;
}

void IOToNet::Stop() {
  if (status_ == IOToNetStatus::Stopped) {
    return;
  }

  status_ = IOToNetStatus::Stopping;

  // 停止TCP服务器
  if (tcp_server_) {
    tcp_server_->Stop();
  }

  status_ = IOToNetStatus::Stopped;
  Infof("IOToNet: Stopped");
}

bool IOToNet::ChangeStatus(bool status, std::string& err_msg) {
  if (status) {
    return Start(err_msg);
  } else {
    Stop();
    return true;
  }
}

void IOToNet::tcpRecvProcess(int client_fd, int port, const std::string& msg) {
  std::vector<uint8_t> data(msg.begin(), msg.end());
  IOCommand cmd;
  cmd.client_fd = client_fd;
  cmd.modbus_address = 0xFFFF;  // 默认无效地址
  cmd.use_modbus_address = false;
  cmd.function_code = 0x00;
  cmd.slave_addr = 0x01;
  
  if (!parseCommand(data, cmd)) {
    Errorf("IOToNet: Failed to parse command from client %d", client_fd);
    // 构建错误响应（需要知道原始功能码，这里使用默认值）
    sendResponse(client_fd, false, "", 0, "Invalid command format", 0xFFFF, 0x03, 0x01);
    return;
  }

  processIOCommand(cmd);
}

bool IOToNet::parseCommand(const std::vector<uint8_t>& data, IOCommand& cmd) {
  // Modbus RTU格式解析
  // 最小长度：地址(1) + 功能码(1) + 数据(2) + CRC16(2) = 6字节
  if (data.size() < 6) {
    Errorf("IOToNet: Modbus RTU message too short: %zu bytes", data.size());
    return false;
  }

  // 验证CRC16校验
  if (!verifyCRC16(data)) {
    Errorf("IOToNet: Modbus RTU CRC16 check failed");
    return false;
  }

  uint8_t slave_addr = data[0];
  uint8_t function_code = data[1];

  // 保存从机地址和功能码
  cmd.slave_addr = slave_addr;
  cmd.function_code = function_code;
  
  // 功能码03：读保持寄存器
  if (function_code == 0x03) {
    if (data.size() < 8) {  // 地址(1) + 功能码(1) + 起始寄存器(2) + 数量(2) + CRC16(2) = 8
      Errorf("IOToNet: Read command too short");
      return false;
    }
    
    cmd.type = IOCommandType::READ;
    // 读取起始寄存器地址（大端序）
    uint16_t start_register = (data[2] << 8) | data[3];
    cmd.modbus_address = start_register;
    cmd.use_modbus_address = true;
    cmd.io_name = findIONameByModbusAddress(cmd.modbus_address);
    
    if (cmd.io_name.empty()) {
      Errorf("IOToNet: Modbus address %u not found", cmd.modbus_address);
      return false;
    }
    
    return true;
  }
  // 功能码06：写单个寄存器
  else if (function_code == 0x06) {
    if (data.size() < 8) {  // 地址(1) + 功能码(1) + 寄存器地址(2) + 值(2) + CRC16(2) = 8
      Errorf("IOToNet: Write command too short");
      return false;
    }
    
    cmd.type = IOCommandType::WRITE;
    // 读取寄存器地址（大端序）
    uint16_t register_addr = (data[2] << 8) | data[3];
    // 读取寄存器值（大端序）
    uint16_t register_value = (data[4] << 8) | data[5];
    
    cmd.modbus_address = register_addr;
    cmd.use_modbus_address = true;
    cmd.value = register_value;
    cmd.io_name = findIONameByModbusAddress(cmd.modbus_address);
    
    if (cmd.io_name.empty()) {
      Errorf("IOToNet: Modbus address %u not found", cmd.modbus_address);
      return false;
    }
    
    return true;
  }
  // 功能码16：写多个寄存器（可选支持）
  else if (function_code == 0x10) {
    Errorf("IOToNet: Function code 0x10 (Write Multiple Registers) not supported");
    return false;
  }
  else {
    Errorf("IOToNet: Unsupported function code: 0x%02X", function_code);
    return false;
  }
}

void IOToNet::processIOCommand(const IOCommand& cmd) {
  std::lock_guard<std::mutex> lock(mtx_);

  // 如果使用Modbus地址但找不到对应的IO名称，尝试直接查找
  std::string actual_io_name = cmd.io_name;
  if (cmd.use_modbus_address && actual_io_name.empty()) {
    auto it = modbus_to_name_.find(cmd.modbus_address);
    if (it != modbus_to_name_.end()) {
      actual_io_name = it->second;
    } else {
      sendResponse(cmd.client_fd, false, "", 0, 
                   "Modbus address " + std::to_string(cmd.modbus_address) + " not found");
      return;
    }
  }

  if (io_mappings_.find(actual_io_name) == io_mappings_.end()) {
    sendResponse(cmd.client_fd, false, actual_io_name, 0, "IO not found");
    return;
  }

  switch (cmd.type) {
    case IOCommandType::READ: {
      std::pair<int, int> io_result = readIOValue(actual_io_name);
      int err = io_result.first;
      int value = io_result.second;
      if (err == 0) {
        sendResponse(cmd.client_fd, true, actual_io_name, value, "", cmd.modbus_address, 
                     cmd.function_code, cmd.slave_addr);
      } else {
        sendResponse(cmd.client_fd, false, actual_io_name, 0, "Read IO failed", cmd.modbus_address,
                     cmd.function_code, cmd.slave_addr);
      }
      break;
    }

    case IOCommandType::WRITE: {
      int err = writeIOValue(actual_io_name, cmd.value);
      if (err == 0) {
        sendResponse(cmd.client_fd, true, actual_io_name, cmd.value, "", cmd.modbus_address,
                     cmd.function_code, cmd.slave_addr);
      } else {
        sendResponse(cmd.client_fd, false, actual_io_name, cmd.value, "Write IO failed", cmd.modbus_address,
                     cmd.function_code, cmd.slave_addr);
      }
      break;
    }
  }
}

std::string IOToNet::findIONameByModbusAddress(uint16_t modbus_addr) {
  std::lock_guard<std::mutex> lock(mtx_);
  auto it = modbus_to_name_.find(modbus_addr);
  if (it != modbus_to_name_.end()) {
    return it->second;
  }
  return "";
}

uint16_t IOToNet::findModbusAddressByIOName(const std::string& io_name) {
  std::lock_guard<std::mutex> lock(mtx_);
  auto it = name_to_modbus_.find(io_name);
  if (it != name_to_modbus_.end()) {
    return it->second;
  }
  return 0xFFFF;  // 无效地址
}

std::pair<int, int> IOToNet::readIOValue(const std::string& io_name) {
  auto it = io_mappings_.find(io_name);
  if (it == io_mappings_.end()) {
    return {-1, 0};
  }

  return ReadIOByType(it->second);
}

int IOToNet::writeIOValue(const std::string& io_name, int value) {
  auto it = io_mappings_.find(io_name);
  if (it == io_mappings_.end()) {
    return -1;
  }

  return WriteIOByType(it->second, value);
}

void IOToNet::sendResponse(int client_fd, bool success, const std::string& io_name,
                            int value, const std::string& error_msg, uint16_t modbus_address,
                            uint8_t function_code, uint8_t slave_addr) {
  std::vector<uint8_t> response = buildResponse(success, io_name, value, error_msg, modbus_address,
                                                 function_code, slave_addr);
  std::string response_str(response.begin(), response.end());
  // XTcpServer没有SendToClient方法，需要通过其他方式发送
  // 暂时使用BroadcastMsg，实际应该实现SendToClient功能
  // TODO: 实现SendToClient功能或使用其他方式发送到特定客户端
  tcp_server_->BroadcastMsg(response_str);
}

std::vector<uint8_t> IOToNet::buildResponse(bool success, const std::string& io_name,
                                            int value, const std::string& error_msg,
                                            uint16_t modbus_address,
                                            uint8_t function_code,
                                            uint8_t slave_addr) {
  std::vector<uint8_t> response;
  
  // Modbus RTU响应格式
  // 从机地址
  response.push_back(slave_addr);
  
  if (success) {
    if (function_code == 0x03) {
      // 读响应：地址(1) + 功能码03(1) + 数据长度(1) + 数据(2) + CRC16(2) = 7字节
      response.push_back(0x03);  // 功能码：读保持寄存器
      response.push_back(0x02);  // 数据长度：2字节（1个寄存器）
      // 寄存器值（大端序）
      uint16_t reg_value = static_cast<uint16_t>(value & 0xFFFF);
      response.push_back((reg_value >> 8) & 0xFF);  // 高字节
      response.push_back(reg_value & 0xFF);          // 低字节
    } else if (function_code == 0x06) {
      // 写响应：地址(1) + 功能码06(1) + 寄存器地址(2) + 寄存器值(2) + CRC16(2) = 8字节
      response.push_back(0x06);  // 功能码：写单个寄存器
      // 寄存器地址（大端序）
      uint16_t reg_addr = modbus_address;
      response.push_back((reg_addr >> 8) & 0xFF);  // 高字节
      response.push_back(reg_addr & 0xFF);          // 低字节
      // 寄存器值（大端序）
      uint16_t reg_value = static_cast<uint16_t>(value & 0xFFFF);
      response.push_back((reg_value >> 8) & 0xFF);  // 高字节
      response.push_back(reg_value & 0xFF);          // 低字节
    }
  } else {
    // 错误响应：地址(1) + 功能码+0x80(1) + 异常码(1) + CRC16(2) = 5字节
    uint8_t error_function = function_code | 0x80;  // 功能码 + 0x80
    response.push_back(error_function);
    
    // 异常码：01=非法功能码, 02=非法数据地址, 03=非法数据值
    uint8_t exception_code = 0x02;  // 默认：非法数据地址
    if (error_msg.find("not found") != std::string::npos) {
      exception_code = 0x02;  // 非法数据地址
    } else if (error_msg.find("failed") != std::string::npos) {
      exception_code = 0x03;  // 非法数据值
    } else if (error_msg.find("Invalid") != std::string::npos) {
      exception_code = 0x01;  // 非法功能码
    }
    response.push_back(exception_code);
  }
  
  // 计算并添加CRC16校验（小端序）
  uint16_t crc = calculateCRC16(response.data(), response.size());
  response.push_back(crc & 0xFF);        // CRC低字节
  response.push_back((crc >> 8) & 0xFF); // CRC高字节
  
  return response;
}

uint16_t IOToNet::calculateCRC16(const uint8_t* data, size_t length) {
  using namespace xbrother::action;
  std::vector<unsigned char> crc_buf;
  GetCRC16_MODBUS(data, length, "L", crc_buf);
  // "L"表示小端序，返回低字节在前，即crc_buf[0]是低字节，crc_buf[1]是高字节
  return (crc_buf[1] << 8) | crc_buf[0];
}

bool IOToNet::verifyCRC16(const std::vector<uint8_t>& data) {
  if (data.size() < 3) {  // 至少需要地址+功能码+CRC(2字节)
    return false;
  }
  
  // 提取数据和CRC
  size_t data_len = data.size() - 2;
  uint16_t received_crc = (data[data.size() - 1] << 8) | data[data.size() - 2];
  
  // 计算CRC
  uint16_t calculated_crc = calculateCRC16(data.data(), data_len);
  
  return received_crc == calculated_crc;
}


}  // namespace xboard
}  // namespace xbrother

