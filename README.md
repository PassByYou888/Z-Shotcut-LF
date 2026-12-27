# Z-Shotcut-LF — 可被 LingoFuse 服务化操控的 Shotcut 视频编辑器

**Z-Shotcut-LF** 基于开源视频剪辑软件 [Shotcut](https://github.com/mltframework/shotcut)（Qt6 / C++，GPL-3.0-or-later）做二次开发：给 `shotcut.exe` 增加 `--lf-service` 启动参数，进程启动后在后台发布一个 [LingoFuse](https://github.com/PassByYou888/LingoFuse) 服务（App 名 `Shotcut`，默认端点 `ipc:shotcut`），外部任意语言程序通过 LingoFuse 客户端就能向它发指令：建轨、追加片段、切分、保存 `.mlt` 工程、导出 `.mp4`，或经 `invoke` 调用 Shotcut 内置 API 的任意路径。Shotcut 本身仍是一个完整的独立桌面剪辑软件，带参数启动即可被当作可编程的视频编辑后端使用。

- 上游基线：`mltframework/shotcut` master，提交 `3f9128f12a08f4ddb86bc68c8e3fb83743ea5513`
- 仓库协议：沿用上游 **GPL-3.0-or-later**（见 `LICENSE` / `COPYING`）
- 首批客户端：Pascal（Lazarus / FPC 3.2.2 与 Delphi 10.4 均实测通过）
- 英文说明：`README_en.md`；机器可读索引：`llms.txt`

## 能力一览

| 能力 | 入口 | 说明 |
|---|---|---|
| 服务化启动 | `--lf-service` | 与 GUI 同进程发布 LingoFuse 服务 |
| 工程查询 | `ping` / `info` / `state` | 存活、版本与工程、播放状态快照 |
| 时间线编辑 | `invoke` + Pascal 封装 | 建轨、追加片段、切分及任意内置 API |
| 工程保存 | `save` | 保存 `.mlt` 到指定绝对路径 |
| 视频导出 | `export` | 阻塞等待任务结束，返回任务快照 |
| 多语言接入 | LingoFuse 协议 v1 | 当前提供 Pascal 客户端与两组 Demo |

## 架构

```mermaid
flowchart LR
  App["外部语言程序 / Pascal 客户端"] --> LF["LingoFuse 运行时"]
  LF -->|"ipc:shotcut"| Svc["Z-Shotcut-LF 服务层 (src/lf)"]
  Svc --> API["Shotcut 内置 API (src/api)"]
  API --> UI["Shotcut 主窗口 / 时间线 / 工程"]
  API --> MLT["MLT 渲染与导出"]
```

- 服务层代码：`src/lf/lfservice.h`、`src/lf/lfservice.cpp`；协议绑定：`lf/LingoFuse.h`、`lf/LingoFuse.c`。
- 启动参数：`--lf-service`、`--lf-endpoint <端点>`、`--lf-app <App 名>`，详见 `docs/SERVICE_API.md`。
- Pascal 客户端：`clients/pascal/Z.Shotcut.LF.Client.pas`，仅依赖 `lf/lingofuse_import.pas` 与 `lf/lingofuse_helper.pas`。

## 目录导览

- `src/` — Shotcut 源码（上游主体 + `src/lf/` 服务层）。
- `lf/` — LingoFuse C 绑定头与实现（MIT，随包内置）。
- `clients/pascal/` — Pascal 客户端单元与 LingoFuse Pascal 绑定副本。
- `demos/cli/` — 命令行冒烟程序，FPC（`.lpr`）与 Delphi（`.dpr`）双入口。
- `demos/lazarus_demo/` — Lazarus/LCL 窗体 Demo（`.lfm` + `.pas` 成对，支持 `--selftest`）。
- `docs/` — 服务 API、构建、Pascal 客户端、Demo 点击路径、相对上游的改动说明。
- `translations/`、`icons/`、`share` 等 — 上游原有资源，保持原样。

## 快速开始

### 1. 构建

按 `docs/BUILD.md` 用 CMake + MSYS2 UCRT64 工具链（Qt6、MLT 7、FFmpeg）编译并安装，产物目录包含 `shotcut.exe`、`melt.exe`、`lib/CuteLogger.dll` 与 LingoFuse 运行库。

### 2. 启动带服务的 Shotcut

```powershell
shotcut.exe --lf-service --lf-endpoint ipc:shotcut --noupgrade
```

### 3. 用 Pascal 客户端调用

```pascal
uses Z.Shotcut.LF.Client;

var
  C: TShotcutLFClient;
  Resp: string;
begin
  C := TShotcutLFClient.Create('ipc:shotcut');
  try
    if not C.Connect then Halt(1);
    if not C.WaitForService(30000) then Halt(1);
    C.AddTrack('video', 'V1', Resp);
    C.AppendClip(0, '<media-dir>\clipA.mp4', Resp);
    C.SplitClip(ShotcutLFJsonString(Resp, 'id'), 45, Resp);
    C.SaveProject('<out-dir>\demo.mlt', Resp);
    C.ExportVideo('<out-dir>\demo.mp4', Resp, 'default', 600);
  finally
    C.Disconnect;
    C.Free;
  end;
end.
```

完整方法说明与 FPC/Delphi 编译命令见 `docs/PASCAL_CLIENT.md`，窗体 Demo 的点击路径见 `demos/lazarus_demo/README.md`。

## 已验证结果

- 工具链：Windows x64；FPC 3.2.2（Lazarus）与 Delphi 10.4（`dcc64`）均编译并通过真实 Shotcut LF 服务实跑。
- 命令行冒烟（FPC 与 Delphi）：建轨 → 追加 3 个片段 → 切分 → 保存 → 导出 → 退出，全部通过，退出码 0。
- Lazarus 窗体 Demo 自检：11 个操作全部 `[OK]`，`SELFTEST_RESULT=PASS`。
- 导出结果：1920x1080 H.264 + AAC，125 帧，时长约 5.01 秒，约 230 KB（约 4 秒完成）。
- 稳定性：服务在 Shotcut 主窗口就绪前开始监听，约 4 秒可用，连续多轮启动无 IPC 死锁。

## 已知限制

- 仓库不包含预编译二进制；MLT 插件与 Qt/MLT/FFmpeg 运行库需由构建环境提供，MLT 在 Windows 上要求插件目录位于程序目录的 `..\lib\mlt`。
- 导出依赖与 `shotcut.exe` 同目录的 `melt.exe`。
- `export` 的 `target` 必须是带扩展名的绝对本地路径；`save` 的 `path` 同理。
- 当前仅内置 Pascal 客户端与 Demo；其他语言可直接按 LingoFuse 协议 v1 发 JSON 调用。

## 许可与第三方

本项目沿用 Shotcut 上游 **GPL-3.0-or-later**。仓库内 `lf/` 与 `clients/pascal/lf/` 为 LingoFuse 绑定（MIT）。其余第三方组件与义务见 `THIRD_PARTY_NOTICES.md`。二次分发二进制时须同时满足 GPL 与各依赖库的许可要求。

## 文档索引

- `docs/SERVICE_API.md` — 启动参数、协议信封、9 个 Call API 与请求字段。
- `docs/BUILD.md` — 构建步骤、依赖与安装布局。
- `docs/PASCAL_CLIENT.md` — Pascal 客户端接口、编译与示例。
- `docs/DEMOS.md` — CLI 与 Lazarus Demo 的运行与点击路径。
- `docs/UPSTREAM_CHANGES.md` — 相对上游基线的改动清单。
- `THIRD_PARTY_NOTICES.md` — 第三方组件与许可说明。
- `llms.txt` — 供大模型与自动化工具快速定位文档。