# xweb 功能与 API 映射

本文从页面、后端 handler、是否转发 xboard.v2 三个角度，梳理 xweb 已实现的主要功能。接口路径来自 `xweb_server/xweb_server.cc` 和 `web_frontend/page` 中的调用。

## 1. 前端页面结构

主菜单位于 `config/menu/navmenu.js`，页面位于 `web_frontend/page`。主要页面如下：

| 菜单 | 页面 | 作用 |
| --- | --- | --- |
| 设备管理 | `engineering/engineering.html` | 设备树、设备入口 |
| 北向连接 | `north_interface/north_interface.html` | 北向实例配置、启停、刷新、点表导入导出 |
| 联动策略 | `linkage_storage/linkage_storage.html` | 策略增删改查、启停、执行 |
| 存储配置 | `storage_setting/storage_setting.html` | xtsdb 存储配置 |
| 端口工作模式 | `hardware_config/hardware_config.html` | COM/AI/IO 模式 |
| 串口工具 | `serial_port_tool/serial_port_tool.html` | 串口收发测试 |
| 设备点表 | `equip_point_table/equip_point_table.html` | 驱动点表管理入口 |
| 协议文件 | `protocol_file/protocol_file.html` | 协议描述文件导入/删除 |
| 采集组件 | `acquisition_component/acquisition_component.html` | 采集组件导入/删除 |
| 系统时间 | `system_time/system_time.html` | 时间、时区、NTP |
| 网络参数 | `network_parameters/network_parameters.html` | 网卡、网关、DNS |
| 系统升级 | `system_upgrade/system_upgrade.html` | 升级包上传和执行 |
| 备份还原 | `backup_restore/backup_restore.html` | 备份导出、上传、还原 |
| 系统授权 | `system_authorization/system_authorization.html` | 授权文件上传 |
| 操作日志 | `operation_record/operation_record.html` | 操作记录查询 |

## 2. 路由类型

| 类型 | 处理位置 | 说明 |
| --- | --- | --- |
| 静态文件 | `serverFile` + `onDefault` | 页面、JS、菜单、系统 JSON、驱动文件、抓包文件 |
| xweb 本地 API | `server.onGet/onPost/...` | 配置校验、DB、文件、系统命令、串口/IO |
| xnorth/xbroker 代理 | `streamRedirect` | `/api/v2/configs/xbroker/` |
| xboard.v2 代理 | `streamRedirectToXboard` | 采集运行时、策略、存储、事件、取代值等 |
| xcmdb 本机接口 | 第二个 `XWebServer` 绑定 `127.0.0.1:6500` | 本地资源查询接口也在同一路由注册逻辑中生效 |

## 3. 认证与系统基础

| 前端/API | 后端 handler | 是否依赖 xboard.v2 | 说明 |
| --- | --- | --- | --- |
| `GET /api/v2/system/authorization` | `snHandler` | 否 | 获取序列号和授权状态 |
| `POST /api/v2/system/authorization` | `licenseUploadHandler` | 否 | 上传授权文件 |
| `POST /api/v2/auth/sso/login` | `loginHandler` | 否 | 登录，session 写 cookie |
| `POST /api/v2/auth/sso/logout` | `logoutHandler` | 否 | 注销 |
| `POST /api/v2/auth/employee/change_password` | `changePasswordHandler` | 否 | 修改密码 |
| `GET /api/v2/system/page_info` | JSON 文件 | 否 | 页面版权/标题信息 |
| `GET /api/v2/system/info/version` | `versionHandler` | 否 | xweb 版本 |
| `GET /api/v2/sys/version/info` | `sysVersionInfoHandler` | 间接 | 返回 xweb/xconfig/xboard/xnorth 版本字段，当前实现中版本函数多为固定值 |

## 4. 设备管理

| 前端/API | 后端 handler | xboard.v2 交互 | 说明 |
| --- | --- | --- | --- |
| `POST /api/v3/project/device/new` | `newDeviceHandler` | `POST /update`、`POST /resource` | 新增设备，写 CMDB，通知采集 |
| `DELETE /api/v3/project/device/delete` | `deleteDeviceHandler` | `POST /status`、`DELETE /delete` | 删除设备前先停采集 |
| `POST /api/v3/project/device/update` | `updateDeviceHandler` | `POST /update`、`POST /resource` | 修改设备参数 |
| `POST /api/v3/project/device/apply` | `applyDeviceHandler` | `POST /update` 可选资源推送 | 批量应用通信/采集参数 |
| `GET /api/v3/project/device/list` | `getDeviceListHandler` | 否 | 从 SQLite 查设备 |
| `GET /api/v3/project/device/info` | `getDeviceInfoHandler` | 否 | 从 SQLite 查单设备 |
| `GET /api/v3/project/device/device_id` | `defaultDeviceIDHandler` | 否 | 生成默认设备编码 |
| `PUT /api/v3/project/device/status/control` | `updateDevicesStatusHandler` | `POST /status` | 启停采集 |
| `GET /api/v3/project/device/children` | `getDeviceSpotListInfoHandler` | 否 | 根据驱动测点 JSON 返回测点列表 |
| `GET /api/v3/project/device/children/status` | `getDeviceSpotListStatusHandler` | `GET /value` | 查询设备下测点状态 |
| `POST /api/v3/project/device/spots/value` | `getSpotStatusValuesHandler` | `POST /value` | 查询指定测点值 |
| `POST /api/v3/project/device/spot/control` | `spotCtrlHandler` | `POST /control` | 写测点/控制命令 |
| `GET /api/v3/project/device/test` | `deviceConnectionTestHandler` | `GET /test` | 设备连接测试 |
| `GET /api/v3/project/device/count` | `deviceCountHandler` | 否 | 设备数量 |
| `GET /api/v3/project/spots/count` | `spotCountHandler` | 否 | 测点数量 |

相关前端：

- `equip_add/equip_add.js`：新增设备。
- `link_basic_AU/link_basic.js`、`link_basic_AU/link_basic_schema.js`：设备基本信息编辑。
- `link_root_info/link_root_info.js`：设备列表、状态、启停。
- `link_spot_AU/link_spot.js`：测点列表、测点控制、测点状态。
- `link_edit_AU/link_edit.js`：设备详情、删除、抓包/通信质量入口。

## 5. 设备运行时能力代理

这些接口前端看起来属于 xweb，但实际通过 `streamRedirectToXboard` 转发到 xboard.v2：

| 前端/API | xboard.v2 目标 | 前端页面 | 说明 |
| --- | --- | --- | --- |
| `/api/v3/project/device/debug` | `/debug` | 设备调试相关页面 | 设备调试 |
| `/api/v3/project/device/status` | `/status` | `link_root_info`、`link_edit_AU` | 运行状态 |
| `/api/v3/project/device/communication` | `/communication` | `link_communicate_quality_AU` | 通信质量 |
| `/api/v3/project/device/task` | `/task` | `link_capture_AU` | 抓包任务 |
| `/api/v3/project/device/task/command` | `/task/command` | `link_capture_AU` | 抓包命令树 |
| `/api/v3/project/device/local_storage` | `/local_storage` | `link_capture_AU` | 本地存储/TF 卡能力 |
| `/api/v2/driver/task/export` | `/driver/task/export` 或 `/task/export` | `link_capture_AU`、`link_edit_AU` | 抓包导出 |
| `/api/v3/project/device/communication/export` | `/communication/export` | `link_edit_AU` | 通信质量导出 |

## 6. 驱动、协议、采集组件

### 6.1 驱动点表

| 前端/API | 后端 handler | xboard.v2 交互 | 说明 |
| --- | --- | --- | --- |
| `POST /api/v2/driver/query` | `driverQueryHandler` | 否 | 查询驱动列表 |
| `POST /api/v2/driver/import` | `driverImportHandler` | 间接 `POST /updateTemplate` | 上传 `.xlsx`，解析点表，更新 DB |
| `DELETE /api/v2/driver/del` | `driverDeleteHandler` | 可能影响设备和资源 | 删除驱动 |
| `GET /api/v3/driver/info` | `driverInfoHandler` | 否 | 组装设备表单 schema |
| `GET /api/v3/driver/groups` | `groupHandler` | 否 | 驱动分组 |
| `/api/v2/driver/setting` | 代理 | xboard.v2 | 驱动参数设置 |
| `/api/v2/driver/debug` | 代理 | xboard.v2 | 驱动调试 |

### 6.2 协议文件

| 前端/API | 后端 handler | 说明 |
| --- | --- | --- |
| `GET /api/v3/protocol/list` | `protocolListHandler` | 读取 `protocols.json` |
| `POST /api/v3/protocol/import` | `protocolImportHandler` | 支持 tar 或 JSON，生成 `alp-driver.json` |
| `DELETE /api/v3/protocol/delete` | `protocolDeleteHandler` | 删除协议索引和目录，内置协议不可删 |

协议导入 tar 包预期包含：

- `alp-driver.json`
- `main.gen.lua`
- `main.dsl.json`
- `manifest.json`，当前注释称暂不使用

### 6.3 采集组件

| 前端/API | 后端 handler | xboard.v2 交互 | 说明 |
| --- | --- | --- | --- |
| `GET /api/v3/plugin/list` | `pluginListHandler` | 否 | 读取 `agents.json` |
| `POST /api/v3/plugin/import` | `pluginImportHandler` | `killall -9 xboard.v2` | 解压 tar，复制 `.so`，更新 `agents.json` |
| `DELETE /api/v3/plugin/delete` | `pluginDeleteHandler` | 否 | 删除插件索引和文件 |

采集组件包需要 `desc.json` 和 `plugins/*.so`。当前实现要求 `desc.json` 中 `platform == "armv5"`，这对 x86 调试环境可能只是历史约束。

## 7. 北向连接与北向插件

### 7.1 北向配置 schema 和插件管理

| 前端/API | 后端 handler | xboard.v2 交互 | 说明 |
| --- | --- | --- | --- |
| `GET /api/v2/plugin/north/config` | `northConfigHandler` | 可请求 `advanced?action=dynamicDefault` | 返回北向 UI schema |
| `POST /api/v2/plugin/north/import` | `northConfigImportHandler` | 导入后重启 xboard.v2 | 导入北向插件包 |
| `DELETE /api/v2/plugin/north/delete` | `northConfigDeleteHandler` | 删除后重启 xboard.v2 | 删除北向插件 |

默认北向配置在 `default_config.h` 的 `northConfigDefault`，包含标准 MQTT 北向 `MqttNorth`。

### 7.2 北向实例配置代理

前端 `north_interface/north_interface.js` 使用：

- `GET /api/v2/configs/xbroker/xnorth:list`
- `GET /api/v2/configs/xbroker/xnorth/{id}`
- `POST /api/v2/configs/xbroker/xnorth`
- `PATCH /api/v2/configs/xbroker/xnorth/{id}`
- `DELETE /api/v2/configs/xbroker/xnorth/{id}`
- `POST /api/v2/configs/xbroker/xnorth/status`
- `POST /api/v2/configs/xbroker/xnorth/{id}:refresh`
- `POST /api/v2/configs/xbroker/xnorth/advanced?...`

xweb 的 `redirectRequest` 会把这些请求转成目标服务的 list/info/add/update/delete/status/refresh/advanced 语义，并处理 payload 的字符串/JSON 互转。

### 7.3 北向点表导入导出

前端使用：

- `/api/v3/xboard/export?app=xnorth&protocol=...`
- `/api/v3/xboard/export:progress?app=xnorth&protocol=...`
- `/api/v3/xboard/import?app=xnorth&protocol=...`
- `/api/v3/xboard/keep_alive`

这些接口代理到 xboard.v2。

## 8. 联动、存储、告警、取代值

这些能力主要由 xboard.v2 实现，xweb 提供前端入口和代理。

| 功能 | 前端/API | 说明 |
| --- | --- | --- |
| 联动策略 | `/api/v2/strategy/list|info|add|update|delete|enable|run` | xweb 记录操作日志，执行由 xboard.v2 负责 |
| 存储配置 | `/api/v2/storage/xtsdb/get|set` | xweb 记录“工程配置->存储配置” |
| 私有协议 | `/api/v3/device/private` | 转发 xboard.v2 |
| 事件/告警 | `/api/v3/event/eventInfo`、`UpdateRuleFile`、`GetRuleFile`、`alarmType`、`alarmLevel`、`eventExport`、`alarmRule`、`ruleSchema`、`setSchema` | 转发 xboard.v2 |
| 取代值 | `/api/v3/xboard/substitute/update|enable|disable` | 转发 xboard.v2 |
| 指标 | `/metrics` | 转发 xboard.v2 |

## 9. 系统维护

| 前端/API | 后端 handler | 是否影响 xboard.v2 | 说明 |
| --- | --- | --- | --- |
| `POST /api/v3/system/sysfile_upload` | `recvUpgradeFileHandler` | 间接 | 分包上传升级包 |
| `GET /api/v3/system/upgrade` | `upgradeHandler` | 是 | 校验升级包必须包含 xweb、xboard.v2、syswatch |
| `GET /api/v3/system/backup/export` | `backupExportHandler` | 是 | 导出 xtemplate、oplog、北向插件等 |
| `POST /api/v3/system/backup/import` | `backupImportHandler` | 是 | 恢复配置，复制北向插件到 xboard libs |
| `POST /api/v3/system/backup/restore` | `backupRestoreHandler` | 是 | 备份恢复流程 |
| `POST /api/v3/communication/reset` | `communicationResetHandler` | `syswatch restart xboard.v2` | 重置通信质量指标并重启采集 |
| `GET /api/v3/communication/status` | `communicationStatusHandler` | 否 | 通信质量页面状态 |
| `POST /api/v3/communication/show` | `communicationShowHandler` | 否 | 设置页面开关 |
| `GET /api/v3/system/limitinterval/info` | `GetLimitIntervalHandler` | 否 | 采集间隔下限配置 |
| `POST /api/v3/system/limitinterval/reset` | `ResetLimitIntervalHandler` | 否 | 重置采集间隔下限 |

## 10. 时间、网络、串口、IO

| 前端/API | 后端 handler | 说明 |
| --- | --- | --- |
| `GET /api/v2/system/time_info` | `getSysTimeHandler` | 读系统时间、NTP、时区 |
| `POST /api/v2/system/time_info` | `setSysTimeHandler` | 设置系统时间和时区 |
| `POST /api/v2/system/time_sync` | `systemTimeSyncHandler` | 时间同步 |
| `GET /api/v2/system/network_addr` | `getNetworkInfoHandler` | 读取网卡配置 |
| `POST /api/v2/system/network_addr` | `setNetworkInfoHandler` | 写网络配置 |
| `GET /api/v2/system/network_route` | `getNetworkRouteHandler` | 静态路由查询 |
| `POST /api/v2/system/network_route` | `setNetworkRouteHandler` | 静态路由设置 |
| `GET /api/v2/system/mode` | `getHardwareConfigHandler` | 端口工作模式 |
| `PUT /api/v2/system/mode` | `setHardwareConfigHandler` | 写端口工作模式 |
| `GET /api/v2/system/comlist` | `getComlistHandler` | 串口列表 |
| `POST /api/v2/tools/com/msg` | `comMsgHandler` | 串口工具收发 |
| `GET /api/v2/system/penetrate/serial` | `passThroughGetHandler` | 串口透传配置 |
| `POST /api/v2/system/penetrate/serial` | `passThroughPostHandler` | 更新串口透传 |
| `GET /api/v2/system/penetrate/io` | `ioPassthroughGetHandler` | IO 透传配置 |
| `POST /api/v2/system/penetrate/io` | `ioPassthroughPostHandler` | 更新 IO 透传 |

这些接口主要操作本机系统、GPIO/sysfs、串口设备、配置文件和 `SerialToNet`/`IOPassthrough` 模块，不通过 xboard.v2 代理。

## 11. xcmdb 和北向资源接口

| API | handler | 说明 |
| --- | --- | --- |
| `POST /xcmdb.Cmdb/ListGetLocalResources` | `getLocalResourcesHandler` | 获取本地资源，可异步写共享内存 |
| `GET /xcmdb.Cmdb/resources/all` | `getCMDBResourcesHandler` | 获取所有本地资源 |
| `POST /xagent.XAgent/Control` | `spotCtrlHandler` | 北向特别定制的测点控制 |
| `POST /api/v3/project/xnorth/refresh` | `xnorthRefreshHandler` | 刷新北向资源 |

这组接口体现 xweb 也是 xboard/xnorth 资源模型的适配层。它能把本地设备和测点转换成北向所需资源格式，而不只是服务浏览器。

## 12. 需要注意的实现细节

- `decorate` 不阻断未认证请求；只有 `authDecorate` 会返回 401。
- 部分接口路径在前端仍引用老的 `/api/v2/cmdb/resources/...` 或 `/api/v2/templates/...`，当前路由表未必全部实现，可能是历史页面或兼容入口。
- `addr_xboard` 与 `addr_xnorth` 默认相同，实际部署中需要确认 6100 端口由谁监听。
- 多处使用 `system()` 或 shell 命令操作文件、进程、网络和 tar 包，生产环境依赖目标系统目录和工具存在。
- 北向和采集组件导入后通常需要重启 xboard.v2，说明动态库/插件加载并非完全热更新。
- 驱动、协议、schema、agents、north schema 是 xweb 和 xboard.v2/xnorth 的共享契约，变更这些文件会影响采集运行。

