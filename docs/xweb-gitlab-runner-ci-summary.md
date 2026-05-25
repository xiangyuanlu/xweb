# xweb GitLab Runner 与 CI 构建工作总结

## 背景

本次工作目标是在远程机器 `192.168.1.13` 上为 `xweb` 项目创建并调通专用 GitLab Runner，使当前测试分支 `feature/V3R4/workflow_test` 能够完成 CI 构建、前端打包并生成交付产物。

最终结果：CI 已跑通，并已生成构建/打包产物。

## 已完成

### 1. 创建专用 GitLab Runner

已在远程机器 `192.168.1.13` 上创建 `xweb` 专用 Runner。

Runner 关键信息：

- Runner 容器名：`xweb-gitlab-runner`
- Runner tag：`xweb`
- Executor：`shell`
- Runner 配置目录：`/opt/gitlab-runner/xweb/config`
- 构建目录：`/opt/gitlab-runner/xweb/builds`
- 缓存目录：`/opt/gitlab-runner/xweb/cache`
- Runner 配置文件：`/opt/gitlab-runner/xweb/config/config.toml`

### 2. 调整 CI 使用专用 Runner

已修改 `.gitlab-ci.yml`，在默认任务配置中增加 `xweb` tag，使 CI job 只由该专用 Runner 执行。

```yaml
.default_job:
  tags:
    - xweb
```

同时修正了环境校验阶段的目录检查，避免检查未纳入 Git 的 `build/third_party` 目录，改为检查真实存在的源码依赖目录：

```yaml
- test -d third_party/include
- test -d third_party/libs/arm32
```

### 3. 补齐 Runner 构建工具链

Runner 容器中已补齐 `xweb` CI 所需的主要工具。

已配置的工具包括：

- `git`
- `cmake`
- `make`
- `arm-linux-gcc`
- `arm-linux-g++`
- `arm-linux-strip`
- `arm-linux-gnueabihf-gcc`
- `arm-linux-gnueabihf-g++`
- `arm-linux-gnueabihf-strip`
- `arm-linux-ar`
- `arm-linux-ranlib`
- `arm-linux-gnueabihf-ar`
- `arm-linux-gnueabihf-ranlib`
- `node`
- `npm`
- `uglifyjs`

Node.js 安装位置：

```text
/opt/xweb-tools/node
```

ARM Buildroot SDK 位置：

```text
/opt/xweb-tools/arm-buildroot-linux-gnueabihf_sdk-buildroot
```

工具命令统一通过 `/usr/local/bin` 暴露给 CI 使用。

### 4. 修复 Buildroot SDK 路径问题

Buildroot SDK 解压后内部路径仍指向原始构建位置，导致交叉编译器无法找到 `crt1.o`、`crti.o` 等 sysroot 文件。

已在 SDK 目录执行：

```bash
./relocate-sdk.sh
```

并将 `/usr/local/bin` 中的交叉编译器入口改为 wrapper 脚本，确保真实执行 SDK `bin` 目录下的工具，避免 Buildroot wrapper 因调用路径变化找不到 `.br_real` 文件。

### 5. 修复 OpenSSL 静态库构建失败

CI 在构建 OpenSSL `libcrypto.a` 时曾失败：

```text
Error running link command: No such file or directory
```

根因是 CMake 没找到交叉归档工具，生成的 `link.txt` 中出现：

```text
CMAKE_AR-NOTFOUND qc libcrypto.a
```

已补齐并验证：

- `arm-linux-ar`
- `arm-linux-ranlib`
- `arm-linux-gnueabihf-ar`
- `arm-linux-gnueabihf-ranlib`

修复后 OpenSSL `crypto` 目标可正常构建。

### 6. 修复缺少 `uuid` 目标库和头文件

CI 在编译 `xweb_server/auth/auth_manager.cc` 时曾失败：

```text
fatal error: uuid/uuid.h: No such file or directory
```

根因是交叉 SDK sysroot 中缺少目标架构的 `libuuid` 头文件和库。

已从仓库内源码交叉编译并安装到 SDK sysroot：

```text
third_party/src/libuuid-1.0.3
```

安装内容包括：

- `uuid/uuid.h`
- `libuuid.a`

### 7. 修复缺少 `zlib` 目标库

CI 在最终链接 `dist/xweb` 时曾失败：

```text
ld: cannot find -lz
```

根因是交叉 SDK sysroot 中缺少 ARM 目标架构的 `libz.a`。

已从仓库内源码交叉编译并安装到 SDK sysroot：

```text
third_party/src/zlib
```

安装内容包括：

- `zlib.h`
- `zconf.h`
- `libz.a`

### 8. 修复前端压缩失败

打包阶段执行 `uglifyjs` 时曾失败：

```text
ERROR: Strict mode may not include a with statement
```

失败文件：

```text
web_frontend/js/plugin/light.dialog.js
```

根因是旧代码中使用了 `with (...)` 语句，当前 `uglify-js` 无法在 strict 解析下处理。

已将该逻辑改为等价的显式样式赋值，并提交推送到当前测试分支。

提交信息：

```text
fix: 修复前端压缩脚本解析失败
```

提交 ID：

```text
7f4ae0444570699b705092e376a012a695f1436d
```

### 9. 保存 Runner 基础镜像

每次关键修复后，已将当前 Runner 容器状态保存为镜像：

```text
xweb-runner-base:latest
```

该镜像包含当前已补齐的工具链、Node.js、uglify-js、交叉编译 wrapper、SDK sysroot 修复内容等。

## 当前 CI 使用方式

### 1. 推送代码触发流水线

当前 `.gitlab-ci.yml` 只允许 push 触发：

```yaml
workflow:
  rules:
    - if: '$CI_PIPELINE_SOURCE == "push"'
```

因此正常使用方式是推送到 GitLab 分支：

```bash
git push origin HEAD
```

当前测试分支为：

```text
feature/V3R4/workflow_test
```

### 2. Runner tag 要求

CI job 已配置：

```yaml
tags:
  - xweb
```

因此 GitLab 中需要存在可用且在线的 `xweb` tag Runner。

### 3. 构建产物

CI 构建阶段会生成：

```text
artifacts/armv7l/xweb
artifacts/armv7l/xweb.md5
```

打包阶段会生成：

```text
artifacts/packages/xweb-${CI_VERSION}-AU02-arm32.tar.gz
artifacts/packages/xweb-${CI_VERSION}-AU02-arm32.tar.gz.md5
```

其中 `CI_VERSION` 取值逻辑为：

```bash
CI_VERSION="${CI_COMMIT_TAG:-$(git describe --tags --abbrev=0 2>/dev/null || echo "$CI_COMMIT_SHORT_SHA")}"
```

当前成功流水线中版本示例：

```text
AU02_V300R004C101B005
```

### 4. 本地常用检查命令

查看当前分支和工作区：

```bash
git status --short --branch
```

查看最近提交：

```bash
git log -5 --oneline
```

推送当前分支：

```bash
git push origin HEAD
```

如果本机 DNS 无法解析 GitLab 域名，可临时指定 GitLab IP：

```bash
GIT_SSH_COMMAND='ssh -o HostName=192.168.1.71 -o StrictHostKeyChecking=accept-new' git push origin HEAD
```

## Runner 维护方法

### 1. 查看 Runner 容器

在远程机器 `192.168.1.13` 上执行：

```bash
docker ps | grep xweb-gitlab-runner
```

### 2. 进入 Runner 容器

```bash
docker exec -it xweb-gitlab-runner bash
```

### 3. 检查关键工具

```bash
command -v arm-linux-gcc
command -v arm-linux-gnueabihf-gcc
command -v arm-linux-gnueabihf-ar
command -v node
command -v npm
command -v uglifyjs
```

### 4. 检查 SDK sysroot

```bash
arm-linux-gnueabihf-gcc -print-sysroot
```

当前应指向：

```text
/opt/xweb-tools/arm-buildroot-linux-gnueabihf_sdk-buildroot/arm-buildroot-linux-gnueabihf/sysroot
```

### 5. 保存 Runner 容器状态

如果后续又在容器中补充工具或修复 sysroot，完成验证后需要保存镜像：

```bash
docker commit xweb-gitlab-runner xweb-runner-base:latest
```

## 未完成事项

### 1. Runner 环境脚本仍需实际重建验证

当前 Runner 已可用，并已补充 `ci/runner/Dockerfile` 和 `ci/runner/scripts/` 运维脚本，用于固化工具链、SDK 修复、`libuuid`/`zlib` 安装、Runner 注册/启动和镜像导出流程。

但这些脚本是基于已跑通环境反向整理，还需要在干净机器或干净 Docker 环境中执行一次完整重建验证，确认可完全替代当前手工修复后的容器。

### 2. `libuuid` 和 `zlib` 更适合纳入可重复构建流程

当前 `libuuid.a` 和 `libz.a` 已安装到 SDK sysroot，CI 可以正常链接。

但从长期维护看，更建议二选一：

- 将 `libuuid`、`zlib` 加入 CMake 构建依赖，由项目构建系统统一生成和链接。
- 或者制作正式的 `xweb` 交叉编译 SDK 镜像，预置这些目标库。

### 3. Runner 基础镜像已导出归档

当前修复后的镜像位于远程机器本地：

```text
xweb-runner-base:latest
```

已按当前要求导出为归档文件，并生成 sha256 校验文件：

```text
/opt/gitlab-runner/xweb/images/xweb-runner-base-latest-20260522-181202.tar.gz
/opt/gitlab-runner/xweb/images/xweb-runner-base-latest-20260522-181202.tar.gz.sha256
```

校验值：

```text
8ab22123c74a112030e017e833e12b3dd7e7cd543aaa906971c27d95591a3b9a
```

如果机器磁盘清理、Docker 镜像删除或迁移 Runner，需要保留并转移该归档文件。

### 4. CI 只验证了当前目标链路

当前已验证 `build_armv7l` 和 AU02 打包链路可生成产物。

如果后续恢复或新增其它架构、其它产品包，需要重新检查对应工具链、sysroot、配置文件和打包逻辑。

## 注意事项

### 1. 不要随意删除 Runner 容器和本地镜像

当前 Runner 环境中包含多项手工修复内容。

需要特别保留：

```text
xweb-gitlab-runner
xweb-runner-base:latest
/opt/xweb-tools
/opt/gitlab-runner/xweb
```

### 2. 不要直接用普通 symlink 替代 Buildroot 工具链 wrapper

Buildroot SDK 的编译器 wrapper 对执行路径敏感。

之前直接将编译器 symlink 到 `/usr/local/bin` 会导致 `.br_real` 或 sysroot 路径异常。

当前做法是 `/usr/local/bin` 中放 wrapper 脚本，并显式执行 SDK `bin` 目录下的真实工具。

### 3. 新增交叉工具时要同时考虑 binutils

C/C++ 编译器之外，CMake 构建静态库还需要：

```text
ar
ranlib
nm
ld
objcopy
objdump
```

如果只补 `gcc/g++`，可能会在第三方库构建阶段失败。

### 4. 前端压缩会处理大量 JS 文件

当前打包脚本会压缩 `web_frontend` 下大部分 `.js` 文件：

```bash
find www -name "*.js" ! -name "*min*" ! -path "*My97DatePicker*" -print0
```

如果后续新增旧式 JS 语法，可能再次触发 `uglify-js` 解析失败。

已知应避免：

- `with (...)`
- 不被当前 `uglify-js` 支持的新语法
- 依赖压缩后变量名不变的代码

### 5. 当前工作区仍有未跟踪文件

本地工作区中存在未跟踪或待提交内容：

```text
docs/
ci/
ARM32-AU02_V300R004C100B015_CP055B001_AU/
```

此前提交 `light.dialog.js` 时没有包含这些目录。本次执行 5 项收敛建议后，`ci/runner/` 和本文档更新也处于待提交状态。

后续提交前需要确认是否确实要纳入版本库，避免误提交大目录或临时产物。

### 6. CentOS 7 yum 源不稳定

Runner 容器基于较旧环境，`yum` 源和 NodeSource 安装曾出现 404 或网络超时。

后续如果需要继续补工具，优先考虑：

- 使用已验证可访问的二进制包。
- 使用内部镜像源。
- 将依赖预置进 Docker 镜像。

## 已执行的收敛事项

已将原 5 项建议落地为以下内容：

1. 已新增 `ci/runner/Dockerfile`，基于当前 `xweb-runner-base:latest` 的手工修复过程反推安装步骤。
2. 已将 Buildroot SDK、Node.js、uglify-js、`libuuid`、`zlib` 等配置固化到镜像构建流程。
3. 已在远程机器导出镜像归档，便于备份和迁移。
4. 已新增 Runner 构建镜像、注册、启动、导出镜像脚本。
5. 已增强 `.gitlab-ci.yml` 环境检查，提前校验 `ar/ranlib`、`uuid/uuid.h`、`libuuid.a`、`zlib.h`、`libz.a`。

新增文件：

```text
ci/runner/Dockerfile
ci/runner/README.md
ci/runner/scripts/build-image.sh
ci/runner/scripts/register-runner.sh
ci/runner/scripts/start-runner.sh
ci/runner/scripts/export-image.sh
```

## 当前状态结论

当前 `xweb` 专用 GitLab Runner 已创建完成，CI 已跑通，且能够生成 AU02 arm32 构建包。

短期内可继续使用当前 Runner 执行测试分支构建；当前已补充镜像化和脚本化资产，后续重点是用这些资产在干净环境中做一次恢复演练。
