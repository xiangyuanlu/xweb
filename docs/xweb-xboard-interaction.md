# xweb 与 xboard.v2 交互机制

本文专门说明 xweb 作为 xboard.v2 采集软件 Web 配置与维护端时，如何与采集进程、北向进程、系统服务和配置文件交互。

## 1. 总体关系

默认部署关系如下：

```text
Browser
  |
  | HTTP, static files, API
  v
xweb :18080
  |
  | local API / SQLite / files / shell / serial / GPIO
  |
  +-- HTTP proxy and notify --> xboard.v2 :6100
  |
  +-- HTTP proxy -----------> xnorth/xbroker :6100
  |
  +-- shared memory --------> xnorth resource channel
```

默认配置来自 `config/global/config.json`：

- `server.port`: `18080`
- `xcmdb.port`: `6500`
- `addr_xboard`: `127.0.0.1:6100`
- `addr_xnorth`: `127.0.0.1:6100`

事实：源码中 `addr_xboard` 和 `addr_xnorth` 默认相同，说明当前部署里 xboard.v2 很可能同时承载或转发一部分 xbroker/xnorth 配置接口。是否总是同一进程，需要结合目标设备运行脚本确认。

## 2. 交互方式一：前端请求由 xweb 代理到 xboard.v2

### 2.1 注册方式

`XWebServer::ServerBind` 使用 `streamRedirectToXboard(path, addr_xboard)` 注册要交给 xboard.v2 的 URL 前缀。匹配发生在 `XWebServer::onDefault`：

1. 遍历 `m_mapStreamRedirectToXboard`。
2. 判断请求 URI 是否以前缀开头。
3. 解析 `addr_xboard` 得到 host/port。
4. 调用 `redirectRequestToXboard`。
5. 将 xboard.v2 响应原样写回浏览器。

### 2.2 URL 改写规则

`redirectRequestToXboard` 不把完整前端 URI 原样转发，而是重新组装目标 URI：

- 默认取原 URI 最后一段，例如 `/api/v3/project/device/task` -> `/task`。
- 对 `task/command`、`driver`、`device/private`、`strategy`、`xtsdb`、`event`、`substitute`、`communication/export` 等保留最后两段，例如 `/api/v2/strategy/add` -> `/strategy/add`。
- 查询参数逐个追加。
- 请求方法沿用 GET/POST/PUT/DELETE/TRACE 映射。
- 请求体按 JSON 内容透传。

这意味着 xweb 对外维护一套较长、面向 Web 和产品模块的 API；对内适配 xboard.v2 较短或历史形成的 API。

### 2.3 代理接口清单

以下接口由 xweb 注册为 xboard.v2 代理：

| 前端/API 前缀 | 转发后的典型路径 | 主要用途 |
| --- | --- | --- |
| `/api/v3/project/device/debug` | `/debug` | 设备调试 |
| `/api/v3/project/device/status` | `/status` | 设备状态查询 |
| `/api/v3/project/device/communication` | `/communication` | 通信质量 |
| `/api/v3/project/device/task` | `/task` | 抓包任务配置/启停 |
| `/api/v3/project/device/task/command` | `/task/command` | 抓包命令树 |
| `/api/v3/project/device/local_storage` | `/local_storage` | 本地/TF 卡存储能力 |
| `/api/v2/driver/setting` | `/driver/setting` | 驱动参数设置 |
| `/api/v2/driver/debug` | `/driver/debug` | 驱动调试 |
| `/api/v2/driver/task/export` | `/task/export` 或 `/driver/task/export` 适配 | 抓包文件导出 |
| `/api/v3/project/device/communication/export` | `/communication/export` | 通信质量导出 |
| `/api/v2/strategy/*` | `/strategy/*` | 联动策略增删改查、启停、执行 |
| `/api/v2/storage/xtsdb/get` | `/xtsdb/get` | 存储配置查询 |
| `/api/v2/storage/xtsdb/set` | `/xtsdb/set` | 存储配置保存 |
| `/api/v3/device/private` | `/device/private` | 私有协议配置 |
| `/api/v3/event/*` | `/event/*` | 事件/告警规则 |
| `/api/v3/xboard/keep_alive` | `/keep_alive` | xboard 探活 |
| `/api/v3/xboard/export` | `/export` | xboard 文件导出 |
| `/api/v3/xboard/export:progress` | `/export:progress` | 导出进度 |
| `/api/v3/xboard/import` | `/import` | xboard 文件导入 |
| `/api/v3/xboard/substitute/*` | `/substitute/*` | 取代值更新/启用/禁用 |
| `/metrics` | `/metrics` | 采集侧指标 |

### 2.4 超时策略

普通代理请求超时为 15 秒。特殊场景：

- `/task/export` 超时为 2 小时，因为抓包数据打包可能很慢。
- `/communication/export` 超时为 60 秒。

### 2.5 代理后的操作日志

xweb 不只是转发，还会基于 URI 和响应结果写操作日志：

- `/task` POST：记录“启动数据抓包”或“关闭数据抓包”。
- `/strategy` POST：记录新增、修改、删除、启用、停用、执行策略。
- `/driver/setting` POST：记录驱动调试参数设置。
- `/xtsdb` POST：记录存储配置。

日志结果通过 xboard.v2 返回 JSON 中的 `error_code == "00"` 判断成功/失败。

## 3. 交互方式二：xweb 主动通知 xboard.v2 配置变更

### 3.1 通知实现

`CmdbManager::notifyToXboard(method, uri, data)` 会在独立线程里请求：

```text
http://{addr_xboard}{uri}
```

它用于设备/驱动配置变更后通知采集进程重载或更新内存状态。

### 3.2 设备新增

入口：

- 前端调用 `/api/v3/project/device/new`。
- xweb handler：`newDeviceHandler`。
- 核心逻辑：`CmdbManager::NewDevices`。

流程：

1. 校验设备编码长度、重复、特殊字符。
2. 校验协议与 IO 透传冲突、串口占用情况。
3. 向本地 SQLite 申请或创建设备资源 ID。
4. 写入设备表。
5. 通知 xboard.v2：`POST /update`，请求体包含 `resource_id` 数组。
6. 异步构造资源信息并通知 xboard.v2：`POST /resource`。
7. 异步通过共享内存把资源信息写给 xnorth。

关键点：新建设备默认设置为采集状态，但设备属性里仍会带一些用于前端/模板的状态字段。最终采集侧是否立即采集由 xboard.v2 接收 `/update` 后决定。

### 3.3 设备更新

入口：

- 前端调用 `/api/v3/project/device/update` 或批量应用 `/api/v3/project/device/apply`。
- xweb 核心逻辑：`CmdbManager::UpdateDevices`。

流程：

1. 解析 `devices` 数组中的 `resource_id`、`device_id`、`device_type`、`name`、`protocol`、`transfer`、`status_rule`、`limit_interval`。
2. 校验设备编码唯一性。
3. 如通信参数变更，执行 `UpdateTransfer`，必要时同步同 COM 组设备。
4. 写入 SQLite。
5. 通知 xboard.v2：`POST /update`。
6. 异步通知 xboard.v2：`POST /resource`。
7. 如果允许推送资源，则通过共享内存写给 xnorth。

### 3.4 设备删除

入口：

- 前端调用 `/api/v3/project/device/delete?resource_id=...`。
- xweb 核心逻辑：`CmdbManager::DeleteDevices`。

流程：

1. 在 SQLite 中将设备标记为 deleted。
2. 先通知 xboard.v2：`POST /status`，把 `is_collect` 设为 0，暂停采集。
3. 再通知 xboard.v2：`DELETE /delete?resource_id=...`。
4. 异步把删除后的资源信息写给 xnorth。

设计动机：先停采集再删除，避免北向还在收到已删除资源的数据。

### 3.5 采集启停

入口：

- 前端调用 `/api/v3/project/device/status/control`。
- xweb 核心逻辑：`CmdbManager::UpdateDevicesStatus`。

行为：

- 更新本地设备状态。
- 通知 xboard.v2：`POST /status`，请求体带 `resource_id` 和 `is_collect`。

### 3.6 驱动模板变更

入口：

- 驱动导入：`/api/v2/driver/import`。
- 启动初始化：`CmdbManager::initDrivers`。
- 写 DB：`CmdbManager::UpdateDriversToDb`。

当驱动表更新且有设备使用相关 `device_type` 时，xweb 通知 xboard.v2：

```text
POST /updateTemplate
```

请求体包含 `device_type` 数组。目的是让采集进程重载对应设备类型的模板/测点定义。

## 4. 交互方式三：xweb 查询 xboard.v2 运行时状态

有些 API 由 xweb 自己处理前端路径，但内部会直接请求 xboard.v2：

### 4.1 测点实时值

- 前端：`/api/v3/project/device/children/status` 或 `/api/v3/project/device/spots/value`。
- xweb：`GetDeviceSpotsStatus`、`GetSpotStatus`。
- xboard.v2：`GET /value?resource_id=...` 或 `POST /value`。

xweb 会把 xboard.v2 返回的测点值补充为前端需要的结构，并结合本地驱动测点文件补 `value_type`、`precision` 等字段。

### 4.2 测点控制

- 前端：`/api/v3/project/device/spot/control`。
- xweb：`ControlSpotStatus`。
- xboard.v2：`POST /control`。

请求体包含：

```json
{
  "resource_id": "...",
  "value": "..."
}
```

### 4.3 设备连接测试

- 前端：`/api/v3/project/device/test?resource_id=...`。
- xweb：`DeviceConnectionTest`。
- xboard.v2：`GET /test?resource_id=...`。

### 4.4 北向动态默认值

`northConfigHandler` 读取北向 UI schema 时，如果某个北向配置 `dynamicDefault=true`，会请求：

```text
POST http://{addr_xboard}/api/v2/configs/xbroker/xnorth/advanced?protocol={northName}&action=dynamicDefault
```

返回值用于填充 schema 中对应字段的默认值。

## 5. 交互方式四：xweb 代理/适配 xnorth 配置接口

北向连接页面调用 `/api/v2/configs/xbroker/xnorth...`。xweb 将其代理到 `addr_xnorth`，并做以下适配：

- `GET /api/v2/configs/xbroker/xnorth:list`：查询北向列表。
- `GET /api/v2/configs/xbroker/xnorth/{id}`：查询单项配置。
- `POST /api/v2/configs/xbroker/xnorth`：新增北向。
- `PATCH /api/v2/configs/xbroker/xnorth/{id}`：更新北向。
- `DELETE /api/v2/configs/xbroker/xnorth/{id}`：删除北向。
- `POST /api/v2/configs/xbroker/xnorth/status`：启停北向。
- `POST /api/v2/configs/xbroker/xnorth/{id}:refresh`：刷新北向。
- `POST /api/v2/configs/xbroker/xnorth/advanced?...`：高级动作。

适配点：

- 前端表单中的 `payload` 是字符串，xweb 转发前解析成 JSON 对象。
- 后端返回的 `payload` 如果是对象，xweb 再转回字符串给前端。
- 标准北向默认补 `protocol = "mqtt"`。
- xweb 会写“工程配置->北向连接”的操作日志。

## 6. 交互方式五：共享内存向 xnorth 推送资源

`CmdbManager` 构造函数调用 `initXnorthShm`：

- 共享内存名：`xnorth`。
- 目录：`/dev/shm/`。
- remote port：`101`。
- 阈值：`100`、`5 * 1000`。

资源写入由 `writeXnorthShm(data, token)` 完成。数据前会拼接 token：

```text
{token}\r\n{data}
```

使用场景：

- 新增设备后，异步写设备与测点资源。
- 更新设备后，异步写资源 bundle。
- 删除设备后，写带 deleted 标记的资源。
- `/xcmdb.Cmdb/ListGetLocalResources` 支持异步获取本地资源，并最终发送 `@EOF{msgSize}`。

资源格式有两类：

- JSON 行形式：`GetLocalResourceByDevice`、`GetResourceByDeviceList`。
- Protobuf `bizmod::ResourceBundle`：`GetLocalResourceDataByDevice`、`WriteDeviceAndSpot`。

推断：共享内存用于把大量资源变化高效推给北向进程，避免通过 HTTP 传输大体量设备/测点资源时占用内存或阻塞请求。

## 7. 交互方式六：进程重启和系统命令

xweb 会在若干场景直接重启或杀掉 xboard.v2：

- `RestartXboard()`：先 `killall -9 xboard.v2`，失败后按 `ps|grep` 查 PID 再 kill。
- 北向插件导入/删除后调用 `RestartXboard()`，使动态库/配置生效。
- 采集组件导入后执行 `killall -9 xboard.v2`。
- 通信质量重置执行 `syswatch restart xboard.v2`。
- 备份还原会复制北向插件到 `/xbrother/app/xboard.v2/libs`，随后提示系统重启。

这说明某些能力没有热加载协议，xweb 通过重启采集进程或依赖 syswatch 拉起完成生效。

## 8. 串口/IO 资源冲突处理

xweb 在配置设备、串口工具、端口透传时会检查串口占用：

- 通过 `File::IsUsed("/dev/ttySx")` 判断是否占用。
- 通过 `fuser` 获取占用进程。
- 如果占用者是 `xboard.v2 -f`，设备配置和串口工具在部分场景允许继续，因为采集进程本来可能正在使用该串口。
- 如果占用者不是 xboard.v2，则返回“串口被占用”。

串口透传 `PassThrough` 会启动 `SerialToNet`，把串口映射为 TCP 端口。IO 透传由 `IOPassthrough` 管理。设备新增时还会检查 IO 透传是否占用板载 IO 协议所需资源。

## 9. 文件交互

xweb 通过文件与采集生态交互的场景很多：

- 驱动导入：上传 `.xlsx`，解析点表，移动到 `dir_drivers`，更新驱动 DB 和测点 JSON。
- 协议导入：上传 tar 或 JSON，生成 `protocol/{name}/alp-driver.json`，更新 `protocols.json`。
- 采集组件导入：上传 tar，复制 `.so` 到 `dir_plugins`，更新 `agents.json`，杀掉 xboard.v2。
- 北向插件导入：校验架构、manifest、UI schema、动态库和配置文件，更新 `north_schema.json`，移动动态库到目标 libs，重启 xboard.v2。
- 备份导出：把 `xtemplate`、操作日志、北向插件等打包。
- 备份还原：恢复 `xtemplate`、oplog、北向插件，并处理北向 schema 版本兼容。
- 系统升级：上传 `upgrade.tgz`，校验包中必须包含 xweb、xboard.v2、syswatch 和升级脚本，再执行升级。

## 10. 边界总结

xweb 本地负责：

- Web 页面和认证。
- 用户提交的配置校验。
- 本地 SQLite CMDB。
- 驱动、协议、插件、schema、备份、升级文件管理。
- 设备资源描述生成。
- 操作日志。
- 系统时间、网络、路由、串口透传、IO 透传等维护能力。

xboard.v2 负责或至少被 xweb 委托负责：

- 采集运行时。
- 实时值查询 `/value`。
- 测点控制 `/control`。
- 设备连接测试 `/test`。
- 设备配置热更新 `/update`。
- 采集状态切换 `/status`。
- 删除采集资源 `/delete`。
- 驱动模板更新 `/updateTemplate`。
- 抓包、通信质量、驱动调试、联动策略、存储配置、事件告警、私有协议、取代值、metrics 等运行时接口。

xnorth/xbroker 负责或至少被 xweb 委托负责：

- 北向实例的运行配置。
- 北向启停、刷新、高级动作。
- 接收 xweb 通过共享内存推送的设备/测点资源。

