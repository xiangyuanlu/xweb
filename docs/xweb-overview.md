# xweb 项目总览

本文基于当前仓库源码梳理 xweb 的定位、已经实现的能力、实现方式和设计动机。结论中的“事实”来自源码、配置和前端页面；“推断”基于命名、调用链和注释，已在文中标明。

## 1. 项目要做什么

xweb 是 xboard.v2 采集软件的 Web 配置与维护端。它面对浏览器提供登录、授权、设备管理、工程配置、系统维护等页面和 HTTP API；同时在本机与 xboard.v2、xnorth/xbroker、系统服务、串口/IO 资源、配置文件和本地数据库交互。

从用户角度，xweb 要解决的问题是：

- 在浏览器里配置采集工程：设备、驱动、协议、通信参数、采集间隔、采集启停、测点控制。
- 管理采集侧能力：抓包、通信质量、驱动调试、联动策略、存储配置、告警规则、取代值、私有协议等。
- 管理北向连接：标准 MQTT 北向和可导入北向插件，配置、刷新、启停、导入/导出点表。
- 维护设备运行环境：授权、登录、时间、网络、静态路由、端口工作模式、串口工具、备份还原、系统升级、操作日志。
- 为 xboard.v2 和 xnorth 提供本地 CMDB/资源描述、协议/驱动/插件文件和配置变更通知。

因此 xweb 不是采集执行程序本身。采集执行、实时值、抓包、驱动调试、联动策略、存储等一部分运行时能力仍由 xboard.v2 提供；xweb 是配置入口、文件管理器、本地 CMDB 管理器和反向代理。

## 2. 项目做了什么

### 2.1 Web 管理门户

前端静态资源位于 `web_frontend`。登录后主菜单来自 `config/menu/navmenu.js`，当前可见功能包括：

- 设备管理：进入 `engineering/engineering.html`，进一步管理设备树、设备基本信息、测点、状态、抓包、通信质量等。
- 工程配置：北向连接、联动策略、存储配置、硬件配置、串口工具、驱动管理、设备点表、协议文件、采集组件。
- 系统管理：系统时间、网络参数、系统升级、备份还原、系统授权、操作日志。

前端主要是传统静态页面加 AMD/RequireJS 风格模块，部分页面使用 React/JSX 打包产物。`web_frontend/package.json` 只声明了 `express` 和 `http-proxy-middleware`，仓库中的前端更像已构建或半构建的静态资源集合，而不是完整现代前端工程。

### 2.2 C++ HTTP 服务

后端入口是 `main.cc`，编译目标是 `xweb`。启动流程包括：

- 读取 `config/global/config.json`。
- 初始化日志、操作日志 SQLite、CMDB SQLite、驱动模板目录。
- 设置 xboard/xnorth 地址。
- 初始化串口透传和 IO 透传。
- 升级/初始化协议文件索引 `protocols.json`、`agents.json`、`schema.json`。
- 初始化认证。
- 绑定两个 HTTP 服务：对外 xweb 端口和本机 xcmdb 端口。

默认配置中：

- xweb 监听 `server.port = 18080`。
- xcmdb 监听 `xcmdb.port = 6500`，绑定 `127.0.0.1`。
- `addr_xboard = 127.0.0.1:6100`。
- `addr_xnorth = 127.0.0.1:6100`。

代码中 xweb 绑定时会读取 `global` 配置，然后注册静态文件、业务 API、到 xnorth 的代理、到 xboard.v2 的代理。

### 2.3 本地 CMDB 与资源管理

`xweb_server/cmdb` 维护本地 SQLite 数据库：

- 数据库路径来自 `dir_cmdb`，实际文件为 `cmdb.db`。
- 设备表 `devices` 存储设备资源 ID、设备编码、名称、设备类型、采集状态、协议、通信参数、属性、版本、删除标记。
- 驱动表 `drivers` 存储设备类型、驱动信息、协议、上传时间、文件名、调试状态、属性、删除标记。
- 驱动测点会生成 JSON 文件，路径在 `dir_cmdb/json_drivers/`。

CMDB 的核心职责不是单纯存储。它还负责把设备和测点组合成 xboard.v2/xnorth 能理解的资源描述，并在设备新增、修改、删除、驱动变更时通知相关进程。

### 2.4 配置文件与模板管理

默认配置将运行时和模板文件分散在这些位置：

- `config/`：xweb 自身默认配置、系统配置、菜单、协议文件等。
- `build/board/xtemplate`：部署后的模板目录，包含 `schema.json`、`protocols.json`、`agents.json`、透传配置等。
- `/xbrother/app/xtemplate`：目标设备上的运行模板目录，备份还原、北向插件、升级逻辑会大量操作这个目录。
- `/xbrother/app/xboard.v2/libs`：北向插件动态库目标目录之一。
- `/xbrother/data/oplog.db`：操作日志。

配置文件不是静态只读资源。xweb 会在启动时补齐默认配置，导入协议/插件时生成索引，备份还原时迁移配置，运行过程中按页面提交更新文件。

## 3. 如何做的

### 3.1 路由注册模型

`xweb_server/xweb_server.cc` 中的 `XWebServer::ServerBind` 是路由中心。它做四类事情：

1. `serverFile(prefix, root)`：把 URL 前缀映射为本地静态目录或文件服务。
2. `redirect(src, dst)`：例如 `/` 重定向到登录页。
3. `server.onGet/onPost/onPut/onDelete`：xweb 自己处理的 API。
4. `streamRedirect`/`streamRedirectToXboard`：代理到 xnorth 或 xboard.v2。

认证包装器有三类：

- `decorate`：统一 JSON 响应和异常处理，但实际没有阻断未登录请求。源码里会调用 `CheckAuth`，但没有使用结果。
- `authDecorate`：真正做登录态校验，失败返回 401。
- `authEmptyDecorate`：校验成功后不预设 JSON 响应，适合文件下载等接口。

### 3.2 静态资源与 JSON 文件服务

启动时会注册：

- `/` -> `dir_web_root`，默认 `web_frontend`。
- `/device_template/` -> `dir_xtemplate`。
- `/api/v2/system/` -> `dir_sys`。
- `/api/v2/auth/menu/` -> `dir_menu`。
- `/device_template/drivers/` -> `dir_drivers`。
- `/PacketCapture/`、`/xboardError` -> 本机同名目录。

这解释了为什么部分前端“接口”其实是静态 JSON/JS 文件，例如菜单、环境信息、页面信息、设备模板等。

### 3.3 本地业务 API

xweb 自己处理的高频 API 包括：

- 认证授权：`/api/v2/system/authorization`、`/api/v2/auth/sso/login`、`/api/v2/auth/sso/logout`、`/api/v2/auth/employee/change_password`。
- 系统维护：时间、网络、路由、重启、升级、备份还原、操作日志、通信质量页面开关。
- 设备配置：新增、删除、更新、列表、详情、测点列表、测点状态、测点控制、采集状态控制、设备数量。
- 驱动/协议/采集组件：驱动查询/导入/删除、驱动信息 schema、协议文件导入/删除、采集组件导入/删除。
- 北向插件配置：北向 schema 获取、插件导入、插件删除。
- 端口和 IO：串口列表、串口工具、串口透传、IO 透传、硬件模式。

### 3.4 到 xboard.v2 的代理

对采集运行时强相关的能力，xweb 不直接实现，而是通过 `streamRedirectToXboard` 交给 `addr_xboard`。

典型代理接口包括：

- 设备运行时：`/api/v3/project/device/debug`、`/status`、`/communication`、`/task`、`/task/command`、`/local_storage`。
- 驱动运行时：`/api/v2/driver/setting`、`/debug`、`/task/export`。
- 联动策略：`/api/v2/strategy/list|info|add|update|delete|enable|run`。
- 存储配置：`/api/v2/storage/xtsdb/get|set`。
- 私有协议和事件告警：`/api/v3/device/private`、`/api/v3/event/*`。
- xboard 文件服务和取代值：`/api/v3/xboard/export`、`/import`、`/substitute/*`。
- 探活与指标：`/api/v3/xboard/keep_alive`、`/metrics`。

代理实现会把前端 URL 改写成 xboard.v2 的短路径。例如 `/api/v3/project/device/task` 最终可能请求 xboard.v2 的 `/task`。对 `driver`、`strategy`、`xtsdb`、`event`、`substitute` 等路径会保留最后两段，以适配 xboard.v2 的接口命名。

### 3.5 到 xnorth/xbroker 的代理

北向连接配置使用 `streamRedirect("/api/v2/configs/xbroker/", addr_xnorth)`，由 `redirectRequest` 做特殊转换：

- `:list` 转成目标服务 list 请求，并把返回中的 `payload` 从对象转为字符串，适配前端 schema 表单。
- `:refresh` 转成 refresh 请求，并把路径中的 id 放进请求体。
- `DELETE` 转成 `/delete?id=...`。
- `PATCH` 转成 `/update`。
- 普通 `POST` 用于新增或状态修改，会解析 `payload`，默认补 `protocol=mqtt`。
- `advanced` 统一通过 POST 透传高级动作。

这说明 xweb 在北向配置上不是简单代理，而是做了 payload 格式适配、默认协议补齐、操作日志记录。

## 4. 为何这么做

### 4.1 xweb 与 xboard.v2 分工明确

从调用链看，xboard.v2 承担采集运行时能力，xweb 承担 Web 表达、配置管理、文件导入、CMDB、授权和系统维护。这样设计的好处是：

- Web 服务可以独立迭代页面和配置逻辑，不把采集主循环耦合进 UI。
- 采集进程保持专注，实时值、控制、抓包、调试等运行时操作由采集端直接处理。
- xweb 可用本地 DB 和文件作为配置源，再通过 HTTP/共享内存通知采集和北向。

### 4.2 用代理隐藏多进程部署细节

浏览器只访问 xweb。xweb 根据路由转发到 xboard.v2 或 xnorth。这样前端无需知道本机有多个进程、多个端口，也便于统一认证、操作日志和路径兼容。

### 4.3 用本地文件承载可导入能力

驱动、协议、采集组件、北向插件都以文件形式导入：

- 驱动点表多为 `.xlsx`。
- 协议描述使用 `alp-driver.json`，也支持协议组态输出的 tar 包。
- 采集组件使用含 `.so` 和 `desc.json` 的 tar 包。
- 北向插件使用含动态库、UI schema、manifest/config 的 tar 包。

这适合边缘采集设备：部署环境通常离线或弱联网，通过 Web 上传包即可扩展能力。

### 4.4 用 CMDB 作为设备资源事实源

xweb 将设备配置写入 SQLite，并生成 xboard.v2 和北向需要的资源数据。新增、更新、删除设备后，再通知 xboard.v2 重载对应资源。这避免前端直接拼接采集端全量配置，也支持设备编码唯一性、串口占用、协议模板、测点资源展开等本地校验。

### 4.5 同时保留 HTTP 与共享内存通道

源码中对 xboard.v2 使用 HTTP 通知和查询；对 xnorth 资源推送使用共享内存 `xnorth`，remote port 为 `101`。这说明项目既要支持请求/响应式的采集控制，也要支持较大或异步的资源同步。

## 5. 关键源码入口

- `main.cc`：进程入口、全局初始化、服务绑定。
- `config/global/config.json`：默认目录、端口、xboard/xnorth 地址。
- `xweb_server/xweb_server.cc`：HTTP 路由、静态文件、代理、操作日志。
- `xweb_server/cmdb/cmdb_manager.*`：SQLite 初始化、xboard 地址、共享内存、资源构造。
- `xweb_server/cmdb/device_manager.cc`：设备新增/删除/更新、采集状态、实时值、控制、资源生成。
- `xweb_server/cmdb/driver_manager.cc`：驱动缓存、测点 JSON、通知 xboard 更新模板。
- `xweb_server/configuration/device_config.cc`：设备相关 HTTP handler。
- `xweb_server/configuration/driver_config.cc`：驱动导入、schema 组装。
- `xweb_server/configuration/protocol_config.cc`：协议文件和采集组件管理。
- `xweb_server/configuration/north_config.cc`：北向插件 schema、导入、删除、动态默认值。
- `xweb_server/configuration/sys_config.cc`：授权、系统信息、升级、备份、时间、网络、通信质量。
- `xweb_server/passthrough/passthrough.cpp`：串口透传。
- `xweb_server/com_io/com_io_manage.cc`：串口工具、COM/IO 模式。
- `web_frontend/page/*`：各功能页面。
- `config/menu/navmenu.js`：主菜单。

