# IO透传功能

## 功能概述

IO透传功能模仿串口透传的实现方式，提供TCP网络到本地IO口的透传服务。客户端通过TCP连接发送IO操作命令，服务器直接执行IO读写操作并返回结果。

## 架构设计

### 核心类结构

```
IOPassthrough (单例模式)
  ├── 管理多个IO透传实例
  ├── 配置文件管理
  └── IO资源管理

IOToNet (每个IO一个实例)
  ├── XTcpServer (TCP服务器)
  └── IO操作接口
```

### 数据流向

```
TCP客户端 <---> XTcpServer <---> IOToNet <---> 本地IO设备
```

## 功能特性

1. **IO读写操作**
   - 支持读取IO值
   - 支持写入IO值
   - 支持订阅IO状态变化

2. **多客户端支持**
   - 每个IO最多支持5个TCP客户端连接
   - IO状态变化可广播到所有订阅的客户端

3. **IO类型支持**
   - GPIO文件（`/sys/class/gpio/gpio42/value`）
   - ThunderA设备（`/dev/thunderA-gpio`）
   - 其他IO类型（可扩展）

4. **状态监控**
   - 可选的状态监控线程
   - 自动检测IO值变化并通知订阅的客户端

## 配置格式

### 配置文件示例

```json
{
  "error_code": "00",
  "error_msg": "Succeed",
  "data": [
    {
      "name": "gpio42",
      "modbus_address": 0,
      "port": 22001,
      "client_count": 5,
      "enabled": 1,
      "io_mapping": {
        "type": "gpio_file",
        "path": "/sys/class/gpio/gpio42/value",
        "channel": "",
        "mode_path": ""
      }
    },
    {
      "name": "thunder_di1",
      "modbus_address": 1,
      "port": 22002,
      "client_count": 5,
      "enabled": 1,
      "io_mapping": {
        "type": "thunder_a",
        "path": "/dev/thunderA-gpio",
        "channel": "1",
        "mode_path": ""
      }
    }
  ]
}
```

## 通信协议

### 命令格式（JSON）

支持两种方式访问IO：
1. **通过IO名称**：使用 `io_name` 字段
2. **通过Modbus地址**：使用 `modbus_address` 字段（推荐）

#### 读取IO（通过Modbus地址）
```json
{
  "command": "read",
  "modbus_address": 0
}
```

#### 读取IO（通过IO名称）
```json
{
  "command": "read",
  "io_name": "gpio42"
}
```

#### 写入IO（通过Modbus地址）
```json
{
  "command": "write",
  "modbus_address": 0,
  "value": 1
}
```

#### 写入IO（通过IO名称）
```json
{
  "command": "write",
  "io_name": "gpio42",
  "value": 1
}
```


### 响应格式（JSON）

#### 成功响应
```json
{
  "success": true,
  "io_name": "gpio42",
  "modbus_address": 0,
  "value": 1,
  "timestamp": 1234567890123
}
```

#### 失败响应
```json
{
  "success": false,
  "io_name": "gpio42",
  "modbus_address": 0,
  "error": "Read IO failed",
  "timestamp": 1234567890123
}
```

## 使用示例

### 1. 读取IO值（通过Modbus地址）

```bash
# 使用telnet或nc连接
echo '{"command":"read","modbus_address":0}' | nc localhost 22001
```

响应：
```json
{"success":true,"io_name":"gpio42","modbus_address":0,"value":1,"timestamp":1234567890123}
```

### 2. 写入IO值（通过Modbus地址）

```bash
echo '{"command":"write","modbus_address":0,"value":1}' | nc localhost 22001
```

### 3. 使用IO名称访问（兼容方式）

```bash
# 仍然支持通过IO名称访问
echo '{"command":"read","io_name":"gpio42"}' | nc localhost 22001
```

## 实现细节

### IOToNet类

- **TCP接收处理**：解析JSON命令，执行IO操作，返回JSON响应
- **IO监控线程**：定期检查订阅的IO值，发现变化时通知客户端
- **多客户端管理**：维护客户端订阅列表

### IOPassthrough类

- **配置管理**：从JSON文件加载配置，支持动态更新
- **服务管理**：管理多个IO透传实例的启动和停止
- **资源管理**：检查端口冲突，管理IO资源

## 与串口透传的对比

| 特性 | 串口透传 | IO透传 |
|------|---------|--------|
| 数据流向 | TCP ↔ 串口 | TCP ↔ IO口 |
| 数据格式 | 原始字节流 | JSON命令/响应 |
| 功能 | 双向透传 | 命令执行+状态推送 |
| 协议 | 无协议 | JSON协议 |
| 应用场景 | 串口设备联网 | IO远程控制 |

## 注意事项

1. **端口冲突**：确保每个IO透传使用不同的TCP端口
2. **IO资源竞争**：IO透传与采集模块可能存在资源竞争
3. **性能考虑**：监控间隔不宜过短，避免CPU占用过高
4. **错误处理**：IO操作失败时会返回错误信息，客户端需要处理

## 扩展性

- 支持添加新的IO类型
- 支持自定义命令格式
- 支持批量IO操作
- 支持IO组管理

