#pragma once

#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

// 前向声明
class XTcpServer;
typedef std::function<void(int, int, std::string)> TcpRecvProcess;

namespace xbrother {
namespace xboard {

// IO透传状态
enum class IOToNetStatus {
  Stopped,
  Stopping,
  Started
};

// IO类型定义（复用ModbusDownlinkLocalIO的定义）
enum class IOType {
  GPIO_FILE,   // GPIO文件路径
  THUNDER_A,   // 雷电A设备
  RBC02_AV,    // RBC02模拟量
  RBC_AV,      // RBC模拟量
  RBB_AV,      // RBB模拟量
  BATTERY      // 电池
};

// IO映射配置
struct IOMapping {
  IOType type;
  std::string path;        // 设备路径
  std::string channel;     // 通道号
  std::string mode_path;   // 模式路径
  std::string name;        // IO名称（用于标识）
};

// IO命令类型
enum class IOCommandType {
  READ,        // 读取IO
  WRITE        // 写入IO
};

// IO命令结构
struct IOCommand {
  IOCommandType type;
  std::string io_name;     // IO名称（可选，与modbus_address二选一）
  uint16_t modbus_address; // Modbus寄存器地址（可选，与io_name二选一）
  bool use_modbus_address; // 是否使用Modbus地址
  int value;               // 写入值（仅用于WRITE命令）
  int client_fd;           // 客户端文件描述符
  uint8_t function_code;   // Modbus功能码（用于构建响应）
  uint8_t slave_addr;       // Modbus从机地址（用于构建响应）
  uint16_t transaction_id; // ModbusTCP事务ID（用于构建响应）
};

// TCP服务器接口（简化版，实际需要根据项目中的TCP服务器实现）
class ITcpServer {
 public:
  virtual ~ITcpServer() = default;
  virtual bool Start(int port, int max_clients) = 0;
  virtual void Stop() = 0;
  virtual void SendToClient(int client_fd, const std::vector<uint8_t>& data) = 0;
  virtual void Broadcast(const std::vector<uint8_t>& data) = 0;
  virtual void SetRecvCallback(
      std::function<void(int client_fd, const std::vector<uint8_t>& data)> callback) = 0;
};

// IO到网络透传类（类似SerialToNet）
class IOToNet {
 public:
  IOToNet();
  ~IOToNet();

  // 设置TCP服务器参数
  bool SetTcpServerParam(int server_port, int client_count);

  // 设置IO映射配置（通过IO名称）
  bool SetIOMappings(const std::map<std::string, IOMapping>& io_mappings);
  
  // 设置IO映射配置（通过Modbus地址）
  bool SetIOMappingsByModbus(const std::map<uint16_t, std::vector<IOMapping>>& modbus_io_map);

  // 启动服务
  bool Start(std::string& err_msg);

  // 停止服务
  void Stop();

  // 改变状态
  bool ChangeStatus(bool status, std::string& err_msg);

  // 获取当前已连接的客户端IP列表
  std::vector<std::string> GetConnectedIPs();

 private:
  // TCP接收处理
  void tcpRecvProcess(int client_fd, int port, const std::string& msg);

  // 处理IO命令
  void processIOCommand(const IOCommand& cmd);

  // 读取IO值
  std::pair<int, int> readIOValue(const std::string& io_name);

  // 写入IO值
  int writeIOValue(const std::string& io_name, int value);

  // 发送响应
  void sendResponse(int client_fd, bool success, const std::string& io_name,
                    int value, const std::string& error_msg = "", uint16_t modbus_address = 0xFFFF,
                    uint8_t function_code = 0x03, uint8_t slave_addr = 0x01, uint16_t transaction_id = 0x0000);

  // 解析命令（ModbusTCP格式）
  bool parseCommand(const std::vector<uint8_t>& data, IOCommand& cmd);

  // 构造响应（ModbusTCP格式）
  std::vector<uint8_t> buildResponse(bool success, const std::string& io_name,
                                     int value, const std::string& error_msg = "",
                                     uint16_t modbus_address = 0xFFFF,
                                     uint8_t function_code = 0x03,
                                     uint8_t slave_addr = 0x01,
                                     uint16_t transaction_id = 0x0000);

 private:
  // 根据Modbus地址查找IO名称列表（支持多个IO对应同一地址）
  std::vector<std::string> findIONamesByModbusAddress(uint16_t modbus_addr);
  
  // 根据IO名称查找Modbus地址
  uint16_t findModbusAddressByIOName(const std::string& io_name);

  // 从client_fd获取客户端IP地址
  std::string getClientIP(int client_fd);

  // 更新连接的客户端IP列表
  void updateConnectedIPs(int client_fd, bool is_connect);

 private:
  std::mutex mtx_;
  std::mutex ips_mtx;
  class XTcpServer* tcp_server_;
  std::map<std::string, IOMapping> io_mappings_;  // IO名称到映射的配置
  std::map<uint16_t, std::vector<std::string>> modbus_to_names_;  // Modbus地址到IO名称列表的映射（支持多个IO对应同一地址）
  std::map<std::string, uint16_t> name_to_modbus_;  // IO名称到Modbus地址的映射
  std::map<int, std::string> client_fd_to_ip_;  // client_fd到IP地址的映射
  std::set<std::string> connected_ips_;  // 当前已连接的IP地址集合
  std::atomic<IOToNetStatus> status_;
  std::string io_name_;  // 当前实例的IO名称（用于日志）
  int server_port_;
  int max_clients_;
};

}  // namespace xboard
}  // namespace xbrother

