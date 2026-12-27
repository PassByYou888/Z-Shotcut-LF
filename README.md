# Z-Shotcut-LF — 可被 LingoFuse 服务化操控的 Shotcut 视频编辑器

**Z-Shotcut-LF** 基于开源视频剪辑软件 [Shotcut](https://github.com/mltframework/shotcut)（Qt6 / C++，GPL-3.0-or-later）做二次开发：给 `shotcut.exe` 增加 `--lf-service` 启动参数，进程启动后在后台发布一个 [LingoFuse](https://github.com/PassByYou888/LingoFuse) 服务（App 名 `Shotcut`，默认端点 `ipc:shotcut`），外部任意语言程序通过 LingoFuse 客户端就能向它发指令：建轨、追加片段、切分、保存 `.mlt` 工程、导出 `.mp4`，或经 `invoke` 调用 Shotcut 内置 API 的任意路径。另提供 `edit` 内置交互编辑器 API：调用后弹出 Shotcut 原生窗口加载素材，用户点顶部「完成并导出并返回」按钮即自动保存工程并导出，调用方直接拿回编辑好的视频或 GIF。Shotcut 默认界面为简体中文并已关闭自动更新；不带参数启动时仍是完整的独立桌面剪辑软件。

- 上游基线：`mltframework/shotcut` master，提交 `3f9128f12a08f4ddb86bc68c8e3fb83743ea5513`
- 仓库协议：沿用上游 **GPL-3.0-or-later**（见 `LICENSE` / `COPYING`）
- 首批客户端：Pascal（Lazarus / FPC 3.2.2 与 Delphi 10.4+ 均实测通过）
- 便携运行包：Release 附件提供 Windows x64 绿色包，解压即可运行，见 `docs/PORTABLE.md`
- 英文说明：`README_en.md`；机器可读索引：`llms.txt`

## 能力一览

| 能力 | 入口 | 说明 |
|---|---|---|
| 服务化启动 | `--lf-service` | 与 GUI 同进程发布 LingoFuse 服务 |
| 工程查询 | `ping` / `info` / `state` | 存活、版本与工程、播放状态快照 |
| 时间线编辑 | `invoke` + Pascal 封装 | 建轨、追加片段、切分及任意内置 API |
| 工程保存 | `save` | 保存 `.mlt` 到指定绝对路径 |
| 视频导出 | `export` | 阻塞等待任务结束，返回任务快照 |
| 内置交互编辑器 | `edit` | 原生窗口编辑，确认后自动导出视频/GIF，取消返回 `cancelled` |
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
- `docs/` — 服务 API、构建、便携包、Pascal 客户端、Demo 点击路径、相对上游的改动说明。
- `portable/sdl2-lite/` — 可选的最小 SDL2 兼容层源码（GPL-3.0-or-later，纯命令行导出无预览场景备用；便携包为支持内置编辑器预览使用完整 SDL2+SDL3）。
- `translations/`、`icons/`、`share` 等 — 上游原有资源，保持原样。

## 快速开始

### 1. 构建

按 `docs/BUILD.md` 用 CMake + MSYS2 UCRT64 工具链（Qt6、MLT 7、FFmpeg）编译并安装，产物目录包含 `shotcut.exe`、`melt.exe`、`lib/CuteLogger.dll` 与 LingoFuse 运行库。

### 2. 启动带服务的 Shotcut

```powershell
shotcut.exe --lf-service --lf-endpoint ipc:shotcut --noupgrade
```

### 3. 直接运行便携包（Windows x64）

Release 附件提供自足的 `Z-Shotcut-LF-Portable` 绿色包，内含 `shotcut.exe`、`melt.exe`、Qt6 / MLT / FFmpeg 运行库、MLT 插件与数据、LingoFuse 运行库、Pascal 客户端源码与文档。解压后无需安装 MSYS2、Qt 或 MLT，直接运行 `app\shotcut.exe --lf-service --noupgrade` 即可对外提供 LingoFuse 服务；目录布局、SDL2 兼容层与重建步骤见 `docs/PORTABLE.md`。

### 4. 用 Pascal 客户端调用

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

### 5. 内置视频编辑器（一次 API 调用完成人工编辑并返回）

宿主程序先启动带 `--lf-service` 的 Shotcut，然后调用 `edit`：素材按顺序载入时间线，Shotcut 窗口以简体中文的简化编辑界面出现（只保留预览区、时间线、可选滤镜面板和自定义顶栏，隐藏原菜单/主工具条/非必要面板）。窗口顶栏显示状态胶囊，其下方固定显示单行操作引导条，提示用户先剪辑素材、完成后点右上角绿色「完成并导出并返回」。用户可以直接预览播放、切分、删除片段、撤销/重做、添加素材或加滤镜，然后点击该按钮（或按 Ctrl+Enter）；服务自动保存 `.mlt` 工程，界面显示「正在导出编辑结果…」遮罩、输出文件名与进度，导出完成后关闭窗口并返回输出文件路径与大小。点「取消」、按 Esc 或关闭窗口则返回 `cancelled`，不产生输出。

![内置编辑器操作引导条与绿色确认按钮](docs/images/embedded_editor_guide.png)

![点击确认后的导出遮罩](docs/images/embedded_editor_exporting.png)

```pascal
// 视频输出：Pascal 客户端示例（FPC / Delphi 通用）
C.Edit('["<media-dir>\\clipA.mp4","<media-dir>\\clipB.mp4"]',
  '<out-dir>\\edited.mp4', Resp, '', '<out-dir>\\edited.mlt', 0);

// GIF 输出：输出写 .gif 且 Preset 留空，自动使用 GIF 导出预设
C.EditFile('<media-dir>\\anim.gif', '<out-dir>\\edited.gif', Resp);
```

请求字段、返回结构、超时与错误码见 `docs/SERVICE_API.md` 第 4.10 节；GIF 输入、GIF 输出与 MP4 全流程均已实测（见下方验证结果）。CLI Demo 加第三参数 `edit` 即可直接体验：`ZShotcutLFCLI.exe ipc:shotcut <输出目录> edit`。

## 已验证结果

- 工具链：Windows x64；FPC 3.2.2（Lazarus）与 Delphi 10.4（`dcc64`）均编译并通过真实 Shotcut LF 服务实跑。
- 命令行冒烟（FPC 与 Delphi）：建轨 → 追加 3 个片段 → 切分 → 保存 → 导出 → 退出，全部通过，退出码 0。
- Lazarus 窗体 Demo 自检：11 个操作全部 `[OK]`，`SELFTEST_RESULT=PASS`。
- 导出结果：1920x1080 H.264 + AAC，125 帧，时长约 5.01 秒，约 230 KB（约 4 秒完成）。
- 稳定性：服务在 Shotcut 主窗口就绪前开始监听，约 4 秒可用，连续多轮启动无 IPC 死锁。
- 便携包冒烟：纯净 PATH 下启动、建轨、追加片段、切分、保存 `.mlt`、导出 1920x1080 H.264+AAC MP4 全部通过，导出耗时约 4 秒、文件约 230 KB；MLT 元数据缺失告警为 0。
- 内置编辑器 `edit` 全流程（MP4，UI 自动化点击「完成并导出并返回」）：两段输入素材加载、预览画面正确、工程保存约 10 KB、导出 1920x1080 H.264+AAC MP4 229,994 B，`status:"completed"`。
- 内置编辑器界面引导验收（v0.1.3）：纯净 PATH 下启动便携包，窗口出现单行中文操作引导条、绿色「完成并导出并返回 (Ctrl+Enter)」按钮与状态胶囊；UI 自动化点击后约 0.5 秒显示导出遮罩（显示输出文件名且不泄露本机路径），Jobs 等停靠面板不再弹出；导出完成自动关闭编辑窗口并返回 `completed`，输出 1920x1080 25fps 5.0 秒 MP4（229,994 B）。
- 内置编辑器取消流程：点击「取消」约 2 秒内返回 `status:"cancelled"`、`output:null`，不产生输出文件，服务保持存活。
- 内置编辑器 GIF 输出：同一组素材导出 GIF89a，1920x1080、5.00 秒、17,247,646 B，`status:"completed"`。
- 内置编辑器 GIF 输入：GIF 素材 1 秒 320x180 载入预览正常，确认后导出 H.264 MP4 119,747 B。
- Pascal 客户端 `Edit`：FPC 3.2.2 与 Delphi 37.0（`dcc64`）编译的 `ZShotcutLFCLI.exe ... edit` 均验证通过，输出 229,994 B MP4。
- 默认中文与关闭更新：全新配置下启动界面为简体中文（项目名显示“未命名”），升级检查不再触发。

## 已知限制

- 仓库本身不含预编译二进制；Windows x64 便携运行包作为 Release 附件单独分发（见 `docs/PORTABLE.md`）。源码构建时，MLT 插件与 Qt/MLT/FFmpeg 运行库需由构建环境提供，MLT 在 Windows 上要求插件目录位于程序目录的 `..\lib\mlt`。
- 便携包默认加载 16 个核心 MLT 插件（含 `libmltsdl2.dll` 预览消费者），另 9 个可选插件放在 `lib\mlt-optional\` 且默认不加载；便携包内同时提供 `SDL2.dll`（sdl2-compat）、`SDL3.dll` 与 Qt Quick 运行库，支持内置编辑器的真实画面预览。
- 导出依赖与 `shotcut.exe` 同目录的 `melt.exe`。
- `export` 的 `target` 必须是带扩展名的绝对本地路径；`save` 的 `path` 同理。
- 当前仅内置 Pascal 客户端与 Demo；其他语言可直接按 LingoFuse 协议 v1 发 JSON 调用。
- `edit` 需要桌面窗口会话供用户操作；编辑完成或取消后窗口隐藏但 Shotcut 服务进程保持存活，需由调用方 `shutdown` 或自行结束进程；同一时刻只允许一个编辑会话（并行调用返回 `busy`）。
- 便携包需包含 `app\share\translations\shotcut_zh_CN.qm` 与 Qt 中文翻译文件，否则界面中文可能回退为英文；`docs/PORTABLE.md` 与 `docs/BUILD.md` 已注明。

## 许可与第三方

本项目沿用 Shotcut 上游 **GPL-3.0-or-later**。仓库内 `lf/` 与 `clients/pascal/lf/` 为 LingoFuse 绑定（MIT）；`portable/sdl2-lite/SDL2stub.lpr` 为项目自有的 SDL2 兼容层（GPL-3.0-or-later）。其余第三方组件与义务见 `THIRD_PARTY_NOTICES.md`。二次分发二进制时须同时满足 GPL 与各依赖库的许可要求。

## 文档索引

- `docs/SERVICE_API.md` — 启动参数、协议信封、10 个 Call API（含 `edit` 内置编辑器）与请求字段。
- `docs/BUILD.md` — 构建步骤、依赖与安装布局。
- `docs/PORTABLE.md` — Windows x64 便携包布局、启动、SDL2 兼容层与重建步骤。
- `docs/PASCAL_CLIENT.md` — Pascal 客户端接口、编译与示例。
- `docs/DEMOS.md` — CLI 与 Lazarus Demo 的运行与点击路径。
- `docs/UPSTREAM_CHANGES.md` — 相对上游基线的改动清单。
- `THIRD_PARTY_NOTICES.md` — 第三方组件与许可说明。
- `llms.txt` — 供大模型与自动化工具快速定位文档。
## 项目依赖关系

- 上游项目：Shotcut（`mltframework/shotcut`，GPL-3.0-or-later）；本项目在其快照上增加 LingoFuse 服务层。
- 构建工具链：CMake、MSYS2 UCRT64（GCC 与 Ninja / Make）、Qt 6、MLT 7、FFmpeg；步骤见 `docs/BUILD.md`。
- 运行时依赖：`shotcut.exe` 同目录的 `melt.exe` 与 `lib/CuteLogger.dll`；LingoFuse 运行库 `LingoFuse64.dll`、`z_ipc_64.dll`、`mimalloc64.dll`、`mimalloc-redirect.dll`；Windows 上 MLT 插件目录位于程序目录上级的 `..\lib\mlt`，并需 Qt / MLT / FFmpeg 运行库位于 PATH 或程序目录中。
- Pascal 端：Lazarus / FPC 3.2.2 或 Delphi 10.4+；客户端单元只依赖随仓库内置的 MIT 许可 LingoFuse Pascal 绑定，不依赖其他 Z 系库。
- 相关项目：[Shotcut](https://github.com/mltframework/shotcut)、[MLT Framework](https://github.com/mltframework/mlt)、[LingoFuse](https://github.com/PassByYou888/LingoFuse)。

## token / 统计

### 技术体系构成

- 服务层：C/C++（Shotcut 内置 API 与 LingoFuse C 绑定，`src/lf`）。
- 编辑器主体：Qt 6 / C++（上游 Shotcut，未重写）。
- 外部接入：LingoFuse 协议 v1，服务化启动参数 `--lf-service` / `--lf-endpoint` / `--lf-app`。
- 客户端与 Demo：Pascal（Lazarus / FPC 主路径，Delphi 兼容 CLI）。

### 代码量统计

以下只统计本项目相对上游新增或自行编写的部分，不含上游 Shotcut 既有源码：

- C++ 服务层：2 个文件，919 行，约 39 KB（`src/lf/lfservice.h`、`src/lf/lfservice.cpp`）。
- 内嵌编辑器与默认设置改动：约 586 行（`src/mainwindow.h/.cpp`、`src/settings.cpp`）。
- Pascal 客户端与 Demo：6 个源文件，1506 行（客户端 532 行；FPC / Delphi CLI 156 行；Lazarus 窗体 `.pas`、`.lfm`、`.lpr` 共 818 行）。
- 便携 SDL2 兼容层：1 个 FPC 源文件，约 150 行（`portable/sdl2-lite/SDL2stub.lpr`）。
- LingoFuse Pascal 绑定副本：2 个文件，3449 行（MIT，随包内置，不计入自写代码）。
- 自有文档与说明：约 1000 行（中英文 README、`README-PORTABLE.md`、`docs/`、`demos/` 说明与 `llms.txt`）。
- 仓库文件总数：3371 个（其中绝大多数为上游 Shotcut 快照文件）。

### AI 重生成成本假设估算

- 假设按每行代码平均 8 token 粗估，自写源码约 3160 行约合 2.5 万 token，文档约 0.8 万 token，合计约 3.3 万 token；加上排障、验证与多轮对话上下文，粗略按 5 万至 7 万 token 估算。
- 若按假设的 API 综合单价（输入 2 美元 / 百万 token、输出 8 美元 / 百万 token）计算，重生成同等规模增量约合 0.2 至 0.4 美元量级。
- 以上仅为假设性估算，不代表实际发生费用，代码不一定全部由 AI 生成；上游 Shotcut 自身代码量未计入。

## Demo 列表与运行截图

- Lazarus / FPC 窗体 Demo（主路径）：`demos/lazarus_demo/`，连接真实 Shotcut LF 服务后依次执行 查询信息 → 查询状态 → 建轨 → 追加片段 → 切分 → 保存 → 导出，支持界面点击与 `--selftest` 自检。下图为点击「连接服务」「查询信息」「查询状态」后的真实运行截图（仅截取该 Demo 窗口客户区）：

![Z-Shotcut-LF Lazarus 窗体 Demo 运行截图](docs/images/lazarus_demo.png)

- Delphi 兼容 Demo：`demos/cli/ZShotcutLFCLI.dpr`，与 FPC 版同逻辑，用于命令行冒烟与兼容性验证，无界面截图。
- FPC 命令行冒烟 Demo：`demos/cli/ZShotcutLFCLI.lpr`，建轨 → 追加 3 个片段 → 切分 → 保存 → 导出，全程输出 JSON 摘要，无界面截图。

## 关于作者

**老张（QQ: 600585）**，GitHub 主页：https://github.com/PassByYou888

Pascal / Delphi / Lazarus 与跨语言基础设施作者，维护 LingoFuse、Z 系基础库与多语言开源项目。做 Z-Shotcut-LF 是为了把 Shotcut 的剪辑与 MLT 导出能力接入 LingoFuse 统一服务出口，让 Pascal 与其他语言的程序可以把视频编辑器当成可编程组件调用，同时把服务协议、构建步骤与实测结果一起公开，方便复核和集成。

欢迎提 Issue、PR 或直接拿去集成；采用前请自行编译并确认目标平台、依赖库许可与分发义务。

**2026**，按个人需要持续维护；不承诺产品级 SLA。