# 相对上游的改动说明

Z-Shotcut-LF 基于 Shotcut 上游 `master` 提交 `3f9128f12a08f4ddb86bc68c8e3fb83743ea5513`。上游原有文件保持原样，仅以下文件做了修改或新增。

## 1. 修改的上游文件

- `CMakeLists.txt`：`project(...)` 的 `LANGUAGES` 由仅 `CXX` 改为 `C CXX`，以便编译 LingoFuse C 绑定。
- `src/CMakeLists.txt`：把 `lf/lfservice.cpp`、`lf/lfservice.h` 加入目标源列表，把 `lf/LingoFuse.c`、`lf/LingoFuse.h` 编入可执行文件，并把仓库根目录加入包含路径。
- `src/main.cpp`：新增命令行选项 `--lf-service`、`--lf-endpoint`、`--lf-app`；在应用对象创建后、主窗口与媒体初始化之前创建并启动 `Shotcut::Lf::LfService`；主事件循环启动前把应用属性 `lfUiReady` 置为 `true`，退出时停止服务。
- `src/api/apitimeline.cpp`：`addTrack` 在空工程、无当前时间线时自动创建所需轨道，而不是报错返回；供服务端无人值守建轨使用。

## 2. 新增的源码

- `src/lf/lfservice.h`、`src/lf/lfservice.cpp`：LingoFuse 服务层。后台线程启动并重试 `PrepareService`、`CreateApp`、`PrepareClient`、`RegisterCall`、`PrepareDone`；注册 9 个 Call API：`ping`、`info`、`state`、`capabilities`、`invoke`、`open`、`save`、`export`、`shutdown`；所有业务处理经主线程投递调用 Shotcut 内置 API，统一输出 `{ok, v, api, data | error, meta}` 信封；`export` 轮询任务状态直到结束或超时；`shutdown` 延迟 600 毫秒优雅退出。界面未就绪时返回 `unavailable`。
- `lf/LingoFuse.h`、`lf/LingoFuse.c`：LingoFuse C 绑定（MIT）。
- `clients/pascal/Z.Shotcut.LF.Client.pas`：Pascal 客户端单元。
- `clients/pascal/lf/lingofuse_import.pas`、`clients/pascal/lf/lingofuse_helper.pas`：LingoFuse Pascal 绑定副本（MIT）。
- `demos/cli/`：命令行冒烟程序源码、说明与构建脚本。
- `demos/lazarus_demo/`：Lazarus/LCL 窗体 Demo 源码、说明与构建脚本。
- `demos/README.md`：Demo 总览。
- `portable/sdl2-lite/SDL2stub.lpr`、`portable/sdl2-lite/README.md`：便携包 `melt.exe` 使用的轻量 SDL2 兼容层源码与说明（不修改上游源码）。
- `README.md`、`README_en.md`、`README-PORTABLE.md`、`llms.txt`、`LICENSE`、`THIRD_PARTY_NOTICES.md`：项目说明、便携包快速上手、机器可读索引、许可与第三方声明。
- `docs/SERVICE_API.md`、`docs/BUILD.md`、`docs/PORTABLE.md`、`docs/PASCAL_CLIENT.md`、`docs/DEMOS.md`、`docs/UPSTREAM_CHANGES.md`：项目文档。

## 3. 关键实现要点

- 服务层与 GUI 同进程：不改变 Shotcut 原有剪辑功能与界面；不带 `--lf-service` 启动时与上游行为一致。
- 服务启动提前于媒体与主窗口初始化，避免 LingoFuse 本地 IPC 就绪探测与启动期资源加载并发导致超时；启动重试与界面就绪标志共同保证稳定。
- 所有编辑调用经 Qt 主线程执行，保持与界面线程模型一致。
- `export` 使用 Shotcut 既有导出任务系统，调用方只需等待同步结果。
- 导出依赖同目录 `melt.exe`；Windows 上 MLT 插件目录需位于程序目录的 `..\lib\mlt`。
- 便携包通过 `app/` + 包根 `lib/mlt` / `share/mlt` 的目录布局适配上游 WINDOWS_DEPLOY 与 MLT NODEPLOY 路径约定，不改写上游源码；`app/SDL2.dll` 为自有的最小 SDL2 兼容层，仅实现 `melt.exe` 导入的 8 个符号，详细说明见 `docs/PORTABLE.md`。

## 4. 许可义务

- 修改与分发须继续遵守 GPL-3.0-or-later，保留上游版权与许可声明。
- 新增的 LingoFuse 绑定文件保持 MIT 许可，其版权头随文件保留。
- 第三方依赖与义务见 `THIRD_PARTY_NOTICES.md`。