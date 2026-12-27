# Z-Shotcut-LF 便携运行包（Windows x64）

Windows x64 便携运行包把 Shotcut 主程序、`melt.exe`、Qt6 / MLT / FFmpeg 运行库、MLT 插件与数据、LingoFuse 运行库、Pascal 客户端源码和文档打成一个自足目录。解压后不依赖系统安装的 MSYS2、Qt 或 MLT，在纯净 PATH 下即可启动编辑器、发布 LingoFuse 服务、保存 `.mlt` 并导出 `.mp4`。

## 1. 目录布局

```text
Z-Shotcut-LF-Portable/
  app/                    shotcut.exe、melt.exe、运行库 DLL、qt.conf、app/share/shotcut/
  lib/mlt/                默认加载的 MLT 插件（15 个，含 avformat/core/qt6/xml 等）
  lib/mlt-optional/       默认不加载的可选插件（10 个）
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
- `lib/mlt-optional/` 中的 10 个插件默认不加载：`libmltladspa.dll`、`libmltopenfx.dll`、`libmltplus.dll`、`libmltresample.dll`、`libmltrnnoise.dll`、`libmltrtaudio.dll`、`libmltrubberband.dll`、`libmltsdl2.dll`、`libmltsox.dll`、`libmltxine.dll`。它们在生产导出链路上不是必需；其中 `libmltsdl2.dll` 依赖完整 SDL2，`libmltopenfx.dll` 等可能引入额外外部依赖。需要时自行移回 `lib/mlt/` 并验证。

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

服务就绪后，外部程序通过 LingoFuse 协议 v1 调用 App 名 `Shotcut`、端点 `ipc:shotcut`。9 个 Call API 与信封格式见 `docs/SERVICE_API.md`：

- `ping`、`info`、`state`、`capabilities`：存活、版本、工程与能力查询。
- `invoke`：调用 `timeline.addTrack`、`timeline.appendClip`、`timeline.splitClip`、`timeline.tracks`、`timeline.clips` 等内置 API。
- `open`、`save`：打开或保存 `.mlt` 工程。
- `export`：导出视频并等待任务结束。
- `shutdown`：优雅退出。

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

## 5. SDL2 兼容层

便携包 `app/SDL2.dll` 不是完整 SDL2，而是由 `portable/sdl2-lite/SDL2stub.lpr` 编译的轻量兼容层（GPL-3.0-or-later），实现 `melt.exe` 导入的 8 个符号：

- `SDL_SetMainReady`、`SDL_PollEvent`、`SDL_ShowSimpleMessageBox`：空实现/返回成功，不初始化显示与输入设备。
- `SDL_free`：使用 `HeapFree` 释放本兼容层分配的内存。
- `SDL_iconv_string`：实现 UTF-16LE 与 UTF-8 互转，供 `melt.exe` 解析 Windows 命令行；若返回空指针，`melt.exe` 会报 `Out of memory - aborting` 后退出。
- `SDL_memcpy`、`SDL_strlen`、`SDL_wcslen`：基础内存与字符串函数。

使用该兼容层的原因：在部分无显示/服务器 Windows 主机上，加载完整 SDL2 2.32.x 运行库会在 DLL 附加阶段阻塞，导致 `melt.exe` 挂起、导出超时；Shotcut 主程序本身不导入 SDL2。若需要 SDL2 预览消费者，可在目标主机上换成官方 SDL2 运行库并恢复 `lib/mlt-optional/libmltsdl2.dll`，确认加载不阻塞后再使用。

## 6. 重新构建便携包

1. 按 `docs/BUILD.md` 用 MSYS2 UCRT64 编译并安装 Shotcut 与 MLT。
2. 收集 `shotcut.exe`、`melt.exe` 及依赖闭包到 `app/`。
3. 从 MLT 安装中复制 `lib/mlt`、`share/mlt`，从 Qt6 安装中复制 `share/qt6`，并按第 1 节布局放置。
4. 在 `app/qt.conf` 写入：

```ini
[Paths]
Prefix = ..
Plugins = share/qt6/plugins
QmlImports = share/qt6/qml
Translations = share/qt6/translations
```

5. 用 FPC 编译 `portable/sdl2-lite/SDL2stub.lpr` 为 `app/SDL2.dll`。
6. 按第 4 节流程做启动、编辑、保存与导出冒烟，再压缩为 ZIP。

## 7. 许可

便携包整体沿用 Shotcut 上游 **GPL-3.0-or-later**；`lf/`、`clients/pascal/lf/` 为 LingoFuse 绑定（MIT）；`SDL2stub.lpr` 为项目自有代码（GPL-3.0-or-later）。Qt、MLT、FFmpeg、SDL2 等第三方组件及义务见 `THIRD_PARTY_NOTICES.md`。二次分发便携包时须一并保留 `LICENSE`、`COPYING` 与 `THIRD_PARTY_NOTICES.md`。