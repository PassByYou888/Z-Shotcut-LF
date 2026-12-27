# Z-Shotcut-LF Portable 快速上手（Windows x64）

本目录是 Z-Shotcut-LF 的绿色便携包：Shotcut 视频编辑器 + LingoFuse 服务层 + `melt.exe` 导出链 + Qt6 / MLT / FFmpeg 运行库，解压即用，无需安装 MSYS2、Qt 或 MLT。

## 30 秒启动

- 普通桌面使用：双击 `app\shotcut.exe`（默认简体中文，已关闭自动更新）。
- 供外部程序调用：在 PowerShell 中运行：

```powershell
.\app\shotcut.exe --lf-service --lf-endpoint ipc:shotcut --noupgrade
```

- 需要隔离配置目录时追加 `--appdata <目录>`；自动化场景可设置 `SHOTCUT_WATCHDOG=1`。

## 能做什么

服务就绪后，任意语言的 LingoFuse 客户端（App 名 `Shotcut`，端点 `ipc:shotcut`）可调用：`ping`、`info`、`state`、`capabilities`、`invoke`、`open`、`save`、`export`、`edit`、`shutdown`。其中 `invoke` 可完成建轨、追加片段、切分等时间线操作；`export` 同步等待导出完成；`edit` 打开内置交互编辑器（默认中文、简化布局与自定义顶栏），用户点「完成并导出并返回 (Ctrl+Enter)」后自动保存工程并导出视频或 GIF 返回调用方，点「取消」/按 Esc/关闭窗口返回 `cancelled`。详见 `docs/SERVICE_API.md`，Pascal 客户端见 `clients/` 与 `docs/PASCAL_CLIENT.md`。

## 目录速览

- `app\`：`shotcut.exe`、`melt.exe`、Qt6 / Qt Quick / MLT / FFmpeg / LingoFuse 运行库、`SDL2.dll`（sdl2-compat）与 `SDL3.dll`、Qt 插件入口 `qt.conf`、中文翻译 `share\translations\`（`shotcut_zh_CN.qm`、`qt_zh_CN.qm`、`qtbase_zh_CN.qm` 等）。
- `lib\mlt\`：默认加载的 16 个 MLT 插件（含 `libmltsdl2.dll` 预览消费者）；`lib\mlt-optional\` 为默认不加载的可选插件。
- `share\mlt\`、`share\qt6\`：MLT 数据（profiles / presets / 模块元数据）与 Qt6 插件、QML。
- `clients\`：Pascal 客户端源码；`docs\`：完整文档；`portable\sdl2-lite\`：`app\SDL2.dll` 兼容层源码。

## 说明

- `app\SDL2.dll` 为 MSYS2 的 SDL2 兼容层（sdl2-compat 2.32.x），运行时加载同目录 `SDL3.dll`；`lib\mlt\libmltsdl2.dll` 依赖它们完成编辑器预览播放。`portable\sdl2-lite\SDL2stub.lpr` 仍保留为可选的最小 SDL2 兼容层源码（仅适合无预览的纯命令行导出场景），本便携包为支持内置编辑器的真实画面预览，使用完整的 `SDL2.dll` + `SDL3.dll`。Qt Quick 运行库（`Qt6Quick*`、`Qt6Qml*` 等）已随 `app\` 一并提供，确保便携包在纯净 PATH 下能渲染时间线与预览。
- 本包已在纯净 PATH 下通过启动、LingoFuse 编辑、保存 `.mlt`、导出 1920x1080 H.264+AAC MP4 的完整冒烟，并完成内置编辑器 `edit` 的 MP4 完成/取消、GIF 输出与 GIF 输入全流程验证；纯净 PATH 下 `edit` 窗口确认显示中文界面、真实视频预览与两段时间线；详情、布局原理与重建步骤见 `docs\PORTABLE.md`。
- 许可：整体 GPL-3.0-or-later（沿用 Shotcut 上游）；LingoFuse 绑定 MIT；第三方组件见 `THIRD_PARTY_NOTICES.md`。