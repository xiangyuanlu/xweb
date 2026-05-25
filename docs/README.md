# xweb 源码梳理文档

本目录是对 xweb 当前源码的结构化梳理，重点说明 xweb 作为 xboard.v2 采集软件的 Web 配置与维护端时，承担的职责、已经实现的能力、实现路径，以及与 xboard.v2/xnorth 的交互方式。

建议阅读顺序：

1. [xweb 项目总览](./xweb-overview.md)
2. [xweb 与 xboard.v2 交互机制](./xweb-xboard-interaction.md)
3. [xweb 功能与 API 映射](./xweb-feature-api-map.md)

范围说明：

- 结论主要依据 `main.cc`、`config/global/config.json`、`xweb_server`、`web_frontend/page`、`config/menu/navmenu.js`。
- 文档中的 xboard.v2 目标接口是根据 xweb 转发和通知逻辑反推的接口契约；未直接阅读 xboard.v2 仓库源码。
- `addr_xboard` 与 `addr_xnorth` 在当前默认配置中均为 `127.0.0.1:6100`，实际部署是否同进程监听需要结合目标设备运行环境确认。

