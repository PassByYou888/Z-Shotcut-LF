# Z-Shotcut-LF Portable 快速上手（Windows x64）

本目录是 Z-Shotcut-LF 的绿色便携包：Shotcut 视频编辑器 + LingoFuse 服务层 + `melt.exe` 导出链 + Qt6 / MLT / FFmpeg 运行库，解压即用，无需安装 MSYS2、Qt 或 MLT。

## 30 秒启动

- 普通桌面使用：双击 `app\shotcut.exe`。
- 供外部程序调用：在 PowerShell 中运行：

```powershell
.\app\shotcut.exe --lf-service --lf-endpoint ipc:shotcut --noupgrade
```

- 需要隔离配置目录时追加 `--appdata <目录>`；自动化场景可设置 `SHOTCUT_WATCHDOG=1`。

## 能做什么

服务就绪后，任意语言的 LingoFuse 客户端（App 名 `Shotcut`，端点 `ipc:shotcut`）可调用：`ping`、`info`、`state`、`capabilities`、`invoke`、`open`、`save`、`export`、`shutdown`。其中 `invoke` 可完成建轨、追加片段、切分等时间线操作；`export` 同步等待导出完成。详见 `docs/SERVICE_API.md`，Pascal 客户端见 `clients/` 与 `docs/PASCAL_CLIENT.md`。

## 目录速览

- `app\`：`shotcut.exe`、`melt.exe`、Qt/MLT/FFmpeg/LingoFuse 运行库、Qt 插件入口 `qt.conf`。
- `lib\mlt\`：默认加载的 15 个 MLT 插件；`lib\mlt-optional\` 为默认不加载的可选插件。
- `share\mlt\`、`share\qt6\`：MLT 数据（profiles / presets / 模块元数据）与 Qt6 插件、QML。
- `clients\`：Pascal 客户端源码；`docs\`：完整文档；`portable\sdl2-lite\`：`app\SDL2.dll` 兼容层源码。

## 说明

- `app\SDL2.dll` 是项目自有的轻量 SDL2 兼容层（源码在 `portable\sdl2-lite\SDL2stub.lpr`），只实现 `melt.exe` 命令行导出所需的 8 个符号，避免完整 SDL2 在部分无显示 Windows 主机上加载阻塞；Shotcut 主程序不依赖 SDL2。
- 本包已在纯净 PATH 下通过启动、LingoFuse 编辑、保存 `.mlt`、导出 1920x1080 H.264+AAC MP4 的完整冒烟；详情、布局原理与重建步骤见 `docs\PORTABLE.md`。
- 许可：整体 GPL-3.0-or-later（沿用 Shotcut 上游）；LingoFuse 绑定 MIT；第三方组件见 `THIRD_PARTY_NOTICES.md`。