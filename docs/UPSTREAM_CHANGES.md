# 相对上游的改动说明

Z-Shotcut-LF 基于 Shotcut 上游 `master` 提交 `3f9128f12a08f4ddb86bc68c8e3fb83743ea5513`。上游原有文件保持原样，仅以下文件做了修改或新增。

## 1. 修改的上游文件

- `CMakeLists.txt`：`project(...)` 的 `LANGUAGES` 由仅 `CXX` 改为 `C CXX`，以便编译 LingoFuse C 绑定。
- `src/CMakeLists.txt`：把 `lf/lfservice.cpp`、`lf/lfservice.h` 加入目标源列表，把 `lf/LingoFuse.c`、`lf/LingoFuse.h` 编入可执行文件，并把仓库根目录加入包含路径。
- `src/main.cpp`：新增命令行选项 `--lf-service`、`--lf-endpoint`、`--lf-app`；在应用对象创建后、主窗口与媒体初始化之前创建并启动 `Shotcut::Lf::LfService`；主事件循环启动前把应用属性 `lfUiReady` 置为 `true`，退出时停止服务。
- `src/api/apitimeline.cpp`：`addTrack` 在空工程、无当前时间线时自动创建所需轨道，而不是报错返回；供服务端无人值守建轨使用。
- `src/settings.cpp`：`ShotcutSettings::language()` 在用户未保存语言设置时默认返回 `zh_CN`（简体中文）；`noUpgrade()` 恒返回 `true`，关闭自动更新检查与升级提示。
- `src/mainwindow.h`、`src/mainwindow.cpp`：新增内置交互编辑器（内嵌编辑模式）：`setupEmbeddedBar()` 创建中文自定义顶栏（品牌「● Z-Shotcut-LF 视频编辑器」、状态胶囊、播放/暂停、切分、删除片段、撤销、重做、添加素材、滤镜、取消、绿色高亮主按钮「完成并导出并返回 (Ctrl+Enter)」）；`setupEmbeddedGuide()` 在顶栏下方创建固定高度的单行中文操作引导条（提示先剪辑素材、完成后点击绿色按钮自动保存导出并返回程序，右侧标注 `Ctrl + Enter`）；`setupEmbeddedOverlay()`/`showEmbeddedExportOverlay()`/`hideEmbeddedExportOverlay()`/`updateEmbeddedOverlayGeometry()` 在确认后显示覆盖中央区域的全窗口导出遮罩（620px 圆角卡片，显示「正在导出编辑结果…」、说明文案、绿色输出文件名与不确定进度条，不显示本机路径），并在 `resizeEvent()` 同步几何；`applyEmbeddedLayout()`/`restoreNormalLayout()` 在编辑模式隐藏原菜单栏、主工具条、状态栏与非必要停靠面板，仅保留预览播放器、时间线和可开关的滤镜面板，并对所有非时间线/滤镜 Dock 安装 `visibilityChanged` 守卫阻止 Jobs 等面板在导出时弹出；`beginEmbeddedEdit()` 加载输入素材（单个 `.mlt`/`.xml` 直接打开，否则新建工程并依次追加到第一视频轨）并强制时间线 tractor 作为播放器 producer 以显示真实预览；`onEmbeddedConfirmClicked()` 保存工程、切换顶栏/引导条为导出中文案、隐藏非必要 Dock 并显示导出遮罩后进入导出阶段，导出期间主按钮文字变为「正在导出…」；`cancelEmbeddedEdit()` 更新引导条为已取消文案；`finishEmbeddedEdit()` 隐藏遮罩并恢复布局/隐藏窗口；`pollEmbeddedEdit()` 负责状态轮询；`showEvent`/`closeEvent` 在嵌入模式下调整布局并把关闭窗口视为取消。

## 2. 新增的源码

- `src/lf/lfservice.h`、`src/lf/lfservice.cpp`：LingoFuse 服务层。后台线程启动并重试 `PrepareService`、`CreateApp`、`PrepareClient`、`RegisterCall`、`PrepareDone`；注册 10 个 Call API：`ping`、`info`、`state`、`capabilities`、`invoke`、`open`、`save`、`export`、`shutdown`、`edit`；所有业务处理经主线程投递调用 Shotcut 内置 API，统一输出 `{ok, v, api, data | error, meta}` 信封；`export` 轮询任务状态直到结束或超时；`edit` 启动内置编辑器会话、每 120ms 轮询编辑状态，用户确认后调用 `apiExport` 导出并按扩展名自动选择 GIF/WebP/WebM/默认预设，用户取消返回 `cancelled`；`shutdown` 延迟 600 毫秒优雅退出。界面未就绪时返回 `unavailable`。
- `lf/LingoFuse.h`、`lf/LingoFuse.c`：LingoFuse C 绑定（MIT）。
- `clients/pascal/Z.Shotcut.LF.Client.pas`：Pascal 客户端单元（含 `Edit`/`EditFile` 内置编辑器调用封装）。
- `clients/pascal/lf/lingofuse_import.pas`、`clients/pascal/lf/lingofuse_helper.pas`：LingoFuse Pascal 绑定副本（MIT）。
- `demos/cli/`：命令行冒烟程序源码、说明与构建脚本。
- `demos/lazarus_demo/`：Lazarus/LCL 窗体 Demo 源码、说明与构建脚本。
- `demos/README.md`：Demo 总览。
- `portable/sdl2-lite/SDL2stub.lpr`、`portable/sdl2-lite/README.md`：可选的最小 SDL2 兼容层源码与说明（不修改上游源码；便携包默认使用完整 `SDL2.dll`(sdl2-compat)+`SDL3.dll` 以支持预览，仅在无显示纯导出场景可换回该桩）。
- `README.md`、`README_en.md`、`README-PORTABLE.md`、`llms.txt`、`LICENSE`、`THIRD_PARTY_NOTICES.md`：项目说明、便携包快速上手、机器可读索引、许可与第三方声明。
- `docs/SERVICE_API.md`、`docs/BUILD.md`、`docs/PORTABLE.md`、`docs/PASCAL_CLIENT.md`、`docs/DEMOS.md`、`docs/UPSTREAM_CHANGES.md`：项目文档。

## 3. 关键实现要点

- 服务层与 GUI 同进程：不改变 Shotcut 原有剪辑功能与界面；不带 `--lf-service` 启动时与上游行为一致。
- 服务启动提前于媒体与主窗口初始化，避免 LingoFuse 本地 IPC 就绪探测与启动期资源加载并发导致超时；启动重试与界面就绪标志共同保证稳定。
- 所有编辑调用经 Qt 主线程执行，保持与界面线程模型一致。
- `export` 使用 Shotcut 既有导出任务系统，调用方只需等待同步结果。
- 导出依赖同目录 `melt.exe`；Windows 上 MLT 插件目录需位于程序目录的 `..\lib\mlt`。
- 便携包通过 `app/` + 包根 `lib/mlt` / `share/mlt` 的目录布局适配上游 WINDOWS_DEPLOY 与 MLT NODEPLOY 路径约定，不改写上游源码；`app/SDL2.dll` 为自有的最小 SDL2 兼容层，仅实现 `melt.exe` 导入的 8 个符号，详细说明见 `docs/PORTABLE.md`。
- 默认行为：未保存过语言设置时界面语言固定为简体中文；自动更新/升级提示关闭（`noUpgrade()` 恒为 `true`）。
- 内置编辑器不重写 Shotcut 剪辑能力，而是在原生窗口上切换布局并增加自定义顶栏：保留预览、时间线与可开关滤镜面板，隐藏原菜单/主工具条/状态栏及其他停靠面板；确认后复用既有的工程保存与导出任务链，输出格式由 `preset` 或输出扩展名决定（`.gif` 自动使用 `stock:consumer/avformat/GIF`）。
- 编辑结束后窗口隐藏而进程和服务保持存活，支持一个宿主进程内多轮 `edit` 调用；`edit` 会话期间再次调用返回 `busy`。

## 4. 许可义务

- 修改与分发须继续遵守 GPL-3.0-or-later，保留上游版权与许可声明。
- 新增的 LingoFuse 绑定文件保持 MIT 许可，其版权头随文件保留。
- 第三方依赖与义务见 `THIRD_PARTY_NOTICES.md`。