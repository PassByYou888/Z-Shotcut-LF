# Z-Shotcut-LF 便携运行包（Windows x64）

Windows x64 便携运行包把 Shotcut 主程序、`melt.exe`、Qt6 / MLT / FFmpeg 运行库、MLT 插件与数据、LingoFuse 运行库、Pascal 客户端源码和文档打成一个自足目录。解压后不依赖系统安装的 MSYS2、Qt 或 MLT，在纯净 PATH 下即可启动编辑器、发布 LingoFuse 服务、保存 `.mlt` 并导出 `.mp4`。

## 1. 目录布局

```text
Z-Shotcut-LF-Portable/
  app/                    shotcut.exe、melt.exe、运行库 DLL、qt.conf、app/share/shotcut/、app/share/translations/（shotcut_zh_CN.qm 等中文翻译）
  lib/mlt/                默认加载的 MLT 插件（16 个，含 avformat/core/qt6/xml 与预览用 libmltsdl2.dll）
  lib/mlt-optional/       默认不加载的可选插件（9 个）
  share/mlt/              MLT profiles、presets 与各模块元数据
  share/qt6/              Qt6 插件与 QML
  clients/                Pascal 客户端与 LingoFuse Pascal 绑定源码
  docs/                   服务 API、构建、Pascal 客户端、Demo 与本文档
  portable/sdl2-lite/     便携包 SDL2 兼容层源码
  README.md               项目说明（中文）
  README_en.md            项目说明（英文）
  README-PORTABLE.md      便携包快速上手
  LICENSE、COPYING         GPL-3.0-or-later
  THIRD_PARTY_NOTICES.md  第三方组件与许可说明
```

### 为什么分成 `app/` 与包根目录

- Shotcut 在 Windows 部署模式下把资源定位到可执行文件旁的 `share/shotcut`，因此 `shotcut.exe` 放在 `app/`，对应资源放在 `app/share/shotcut/`。
- MSYS2 构建的 MLT 与 `melt.exe` 按可执行文件上两级目录（即包根）查找 `lib/mlt` 与 `share/mlt`，因此插件与 MLT 数据放在包根下。
- `app/qt.conf` 写入 `Prefix = ..`，让 Qt6 从包根的 `share/qt6/` 读取平台插件、QML 与翻译路径。
- 该布局不需要改写 Shotcut/MLT 上游源码，整包可以整体移动到任意目录或带空格的路径。

## 2. 运行前提与限制

- 系统：Windows x64。
- 不需要安装 MSYS2、Qt 或 MLT；启动时只需要包内 `app/` 与系统目录在 PATH 中。
- 仓库本身不存放二进制；便携包作为 Release 附件提供，仓库内保留 `portable/sdl2-lite/` 兼容层源码与全部文档。
- `lib/mlt-optional/` 中的 9 个插件默认不加载：`libmltladspa.dll`、`libmltopenfx.dll`、`libmltplus.dll`、`libmltresample.dll`、`libmltrnnoise.dll`、`libmltrtaudio.dll`、`libmltrubberband.dll`、`libmltsox.dll`、`libmltxine.dll`。它们在生产导出链路上不是必需；`libmltopenfx.dll` 等可能引入额外外部依赖。`libmltsdl2.dll` 已移入 `lib/mlt/` 并随包提供 `SDL2.dll`（sdl2-compat）与 `SDL3.dll`，用于内置编辑器的预览播放。需要其他可选插件时自行移回 `lib/mlt/` 并验证。

## 3. 启动

### 3.1 普通桌面使用

直接运行：

```powershell
<portable-root>\app\shotcut.exe
```

### 3.2 带 LingoFuse 服务启动

```powershell
<portable-root>\app\shotcut.exe --lf-service --lf-endpoint ipc:shotcut --noupgrade
```

无人值守或自动化场景建议同时设置：

- 环境变量 `SHOTCUT_WATCHDOG=1`。
- `--appdata <可写目录>` 指定独立配置目录，避免污染用户配置。
- `--noupgrade` 关闭升级检查。

服务就绪后，外部程序通过 LingoFuse 协议 v1 调用 App 名 `Shotcut`、端点 `ipc:shotcut`。10 个 Call API 与信封格式见 `docs/SERVICE_API.md`：

- `ping`、`info`、`state`、`capabilities`：存活、版本、工程与能力查询。
- `invoke`：调用 `timeline.addTrack`、`timeline.appendClip`、`timeline.splitClip`、`timeline.tracks`、`timeline.clips` 等内置 API。
- `open`、`save`：打开或保存 `.mlt` 工程。
- `export`：导出视频并等待任务结束。
- `edit`：打开内置交互编辑器（默认中文、隐藏原菜单/工具条，只保留简化编辑界面与自定义顶栏），用户点「完成并导出并返回」后自动保存工程并导出视频或 GIF 返回调用方，点「取消」/按 Esc/关闭窗口返回 `cancelled`。
- `shutdown`：优雅退出。

编辑器的默认界面为简体中文，自动更新已关闭。`app\share\translations\` 必须带 `shotcut_zh_CN.qm`、`shotcut_zh_TW.qm`、`qt_zh_CN.qm`、`qtbase_zh_CN.qm`（见 `docs/BUILD.md`）。内置编辑器需要桌面窗口会话供用户操作；编辑完成/取消后窗口隐藏而进程保持存活，由调用方 `shutdown` 退出。

Pascal 客户端源码在 `clients/`，用法见 `docs/PASCAL_CLIENT.md`；其他语言按 `docs/SERVICE_API.md` 发送 JSON 即可。

## 4. 已实测的便携包冒烟结果

在 Windows x64 无显示会话环境中，使用纯净 PATH（仅包内 `app/` 与 Windows 系统目录）完成以下验证：

- 启动：`shotcut.exe --lf-service --lf-endpoint ipc:shotcut --noupgrade --appdata <临时目录>` 约 8 秒内显示主窗口并保持服务在线；加载路径确认来自包内 `app/`、`lib/mlt/` 与 `share/`。
- 查询：`info`、`capabilities`、`state` 返回正常。
- 编辑：`timeline.addTrack` 建立视频轨 `V1` 与音频轨 `A1`；`timeline.appendClip` 追加片段；`timeline.splitClip` 在 45 帧处切分成功。
- 保存：`save` 生成约 18 KB 的 `.mlt` 工程文件。
- 导出：`export` 完成，产出 1920x1080、H.264 + AAC、时长约 5.01 秒的 MP4，文件约 230 KB，导出耗时约 4 秒；检查 MP4 盒结构确认同时含视频轨与音频轨。
- Pascal 客户端：用 FPC 3.2.2 重新编译仓库 `demos/cli/ZShotcutLFCLI.lpr` 并对解压后的便携包实跑，建轨、追加 3 个片段、切分、保存、导出全部通过，输出 `CLI_SMOKE_DONE`，生成的 MP4 同为 1920x1080、约 230 KB。
- 日志：无 MLT 模块元数据缺失告警（`Failed to open file ... /*.yml` 计数为 0）。

内置编辑器在相同便携布局下的补充验证（运行目录来自同一套便携包组成文件，纯净 PATH + 独立 `--appdata`）：

- MP4 编辑全流程：`edit` 加载两段输入素材，预览区显示真实视频画面，时间线出现两段片段，自定义顶栏为中文且原菜单/工具条隐藏；点击「完成并导出并返回 (Ctrl+Enter)」后返回 `status:"completed"`、`size:229994`，工程 `edit_mp4.mlt` 9,918 B，导出耗时约 4 秒。
- 引导界面验收（v0.1.3）：纯净 PATH 下窗口顶栏显示「● Z-Shotcut-LF 视频编辑器」、状态胶囊「正在编辑 · 已加载 2 个素材」与绿色「完成并导出并返回 (Ctrl+Enter)」；顶栏下方单行引导条提示先剪辑素材、完成后点击绿色按钮；UI 自动化点击后约 0.5 秒出现导出遮罩（「正在导出编辑结果…」、输出文件名 `pascal_edit_out.mp4`、进度条），Jobs 等非必要面板不再弹出且不显示本机路径；导出完成自动关闭编辑窗口，返回 `completed`、`size:229994`（1920x1080 25fps 5.0 秒 H.264 MP4）、工程 `pascal_edit.mlt` 10,016 B。
- 取消流程：点击「取消」约 2 秒返回 `status:"cancelled"`、`output:null`，不产生输出文件，服务仍存活。
- GIF 输出：`preset` 留空、输出 `.gif` 自动使用 GIF 预设，产出 GIF89a 1920x1080、5.00 秒、17,247,646 B。
- GIF 输入：1 秒 320x180 GIF 正常载入预览，确认后导出 H.264 MP4 119,747 B。
- Pascal 客户端：FPC 3.2.2 与 Delphi 37.0 编译的 CLI `edit` 模式均返回 229,994 B MP4。

## 5. SDL2 / SDL3 与 Qt Quick 运行库

便携包 `app/` 内提供完整的预览与界面运行库闭包，而不是只满足无头导出：

- `SDL2.dll`：MSYS2 UCRT64 的 sdl2-compat 2.32.x 兼容层，导入实际实现位于 `SDL3.dll`；`app/SDL3.dll` 必须与它放在同一目录。
- `lib/mlt/libmltsdl2.dll`：MLT 的 SDL 预览消费者，供 Shotcut 播放器显示视频画面与播放音频；缺少 SDL2/SDL3 时窗口会停在「新工程/项目」覆盖层且时间线无法刷新画面。
- `Qt6Quick*.dll`、`Qt6Qml*.dll`、Qt6 Quick Controls 样式与 `share/qt6/plugins/multimedia/ffmpegmediaplugin.dll`：Qt Quick 时间线、滤镜面板与预览控件的运行依赖；缺少时 QQuickWidget 会报 `QQuickWidget::Error`，界面显示空白或旧帧。
- 中文翻译：`app/share/translations/` 内的 `shotcut_zh_CN.qm`、`shotcut_zh_TW.qm`、`qt_zh_CN.qm`、`qtbase_zh_CN.qm` 等，保证默认中文生效。

以上组合已在纯净 PATH（仅 `app/` 与 Windows 系统目录）下实测：内置编辑器窗口正确显示简体中文顶栏、真实视频预览画面与两段素材时间线，点「完成并导出并返回」后导出 1920x1080 H.264+AAC MP4（229,994 B），且 `melt.exe` 正常结束无挂起。

仓库中 `portable/sdl2-lite/SDL2stub.lpr` 仍保留为可选的最小 SDL2 兼容层源码（只实现 `melt.exe -version` 等无预览场景所需的 8 个符号）；本便携包为支持内置编辑器预览，不使用该桩，而使用上述完整 SDL2+SDL3。若在极端无显示主机上 `melt.exe` 因完整 SDL2 初始化阻塞，可临时将 `app/SDL2.dll` 换回该桩（仅影响预览，不影响纯导出）。

## 6. 重新构建便携包

1. 按 `docs/BUILD.md` 用 MSYS2 UCRT64 编译并安装 Shotcut 与 MLT。
2. 收集 `shotcut.exe`、`melt.exe` 及 Qt6 / Qt Quick / MLT / FFmpeg 依赖闭包到 `app/`；同时放入 MSYS2 UCRT64 的 `SDL2.dll`、`SDL3.dll` 与 Qt 多媒体插件 `ffmpegmediaplugin.dll`（缺少 Qt Quick 运行库或 SDL 会使预览/时间线无法显示）。
3. 从 MLT 安装中复制 `lib/mlt`（至少包含 `libmltsdl2.dll` 及核心 `avformat/core/qt6/xml` 插件）与 `share/mlt`，从 Qt6 安装中复制 `share/qt6`（plugins 与 qml），并按第 1 节布局放置。
4. 复制中文翻译到 `app/share/translations/`：构建目录的 `shotcut_zh_CN.qm`、`shotcut_zh_TW.qm` 与 Qt 的 `qt_zh_CN.qm`、`qtbase_zh_CN.qm` 等（Windows 上 CMake 不安装 `.qm`）。
5. 在 `app/qt.conf` 写入：

```ini
[Paths]
Prefix = ..
Plugins = share/qt6/plugins
QmlImports = share/qt6/qml
Translations = share/qt6/translations
```

6. 按第 4 节流程做启动、编辑、保存与导出冒烟，并执行一次 `edit` 内置编辑器验收（确认中文界面、自定义顶栏、真实视频预览、完成并导出并返回与取消），再压缩为 ZIP。

## 7. 许可

便携包整体沿用 Shotcut 上游 **GPL-3.0-or-later**；`lf/`、`clients/pascal/lf/` 为 LingoFuse 绑定（MIT）；`SDL2stub.lpr` 为项目自有代码（GPL-3.0-or-later）。Qt、MLT、FFmpeg、SDL2 等第三方组件及义务见 `THIRD_PARTY_NOTICES.md`。二次分发便携包时须一并保留 `LICENSE`、`COPYING` 与 `THIRD_PARTY_NOTICES.md`。