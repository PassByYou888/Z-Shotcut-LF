# Z-Shotcut-LF Pascal Demo（Lazarus / FPC）

## 用途

本 Demo 是一个 Lazarus/LCL 桌面窗口程序，用来演示并自检 **Pascal 通过 LingoFuse 操控 Shotcut 视频编辑器** 的完整链路：连接正在运行的 Shotcut LF 服务，建立视频轨与音频轨，追加片段，切分片段，保存 Shotcut 工程 `.mlt`，并导出 `.mp4`。

程序源码与仓库 `demos\lazarus_demo\` 同源，界面使用成对 `.lfm` 窗体与 `.pas` 代码，正文 12pt。

## 文件说明

- `ZShotcutLFDemo.lpi`：Lazarus 工程文件，目标是 `bin\ZShotcutLFDemo.exe`。
- `src\zshotcut_lf_demo.lpr`：程序入口。
- `src\mainform.pas`、`src\mainform.lfm`：主窗体与后台工作线程 `TShotcutWorker`。
- `lib\Z.Shotcut.LF.Client.pas`：Shotcut LF Pascal 客户端单元（仓库 `clients\pascal\` 的副本）。
- `lib\lf\lingofuse_import.pas`、`lib\lf\lingofuse_helper.pas`：LingoFuse Pascal 绑定（MIT）。
- `bin\`：编译产物与运行所需 LingoFuse 运行库、示例素材 `clipA.mp4`、`clipB.mp4`。
- `build.ps1`：本机重新编译脚本（需已安装 Lazarus）。

## 运行前准备

1. 先启动带 LF 服务的 Shotcut，例如：

```powershell
shotcut.exe --lf-service --lf-endpoint ipc:shotcut_demo --noupgrade
```

2. 确认 `bin\` 目录下存在 LingoFuse 运行库（`LingoFuse64.dll`、`z_ipc_64.dll`、`mimalloc64.dll`、`mimalloc-redirect.dll`）、`clipA.mp4` 与 `clipB.mp4`。

## 界面与点击路径

顶部栏（从左到右）：

- **LingoFuse 端点** 输入框：默认 `ipc:shotcut_demo`，改成与服务启动参数一致的端点名。
- **连接服务**：点击后连接 Shotcut LF 服务；端点输入框旁的状态标签显示「状态：已连接（等待服务）」，服务就绪后变为「状态：已连接，服务在线」，下方操作按钮随之可用。
- **断开连接**：断开当前连接，状态回到「状态：未连接」。
- **关闭服务**：请求远端 Shotcut 服务退出（约 0.6 秒后进程结束）。

中间操作区（点击「连接服务」成功后可用）：

- **一键演示**：自动依次执行 查询信息 → 查询状态 → 加视频轨 V1 → 加音频轨 A1 → 添加片段 A → 添加片段 B → 添加片段 A → 切分片段 → 保存工程 → 导出 MP4，结束后自动关闭服务。
- **查询信息**：调用 `info`，在底部日志框显示 Shotcut 版本、PID、工程名、视频规格等。
- **查询状态**：调用 `state`，显示播放头、播放列表、标记、任务等状态。
- **加视频轨 V1**：在当前工程追加一条名为 V1 的视频轨。
- **加音频轨 A1**：在当前工程追加一条名为 A1 的音频轨。
- **添加片段 A**：把 `bin\clipA.mp4` 追加到当前选中的轨道末尾。
- **添加片段 B**：把 `bin\clipB.mp4` 追加到当前选中的轨道末尾。
- **切分片段**：在当前播放头位置切分最近添加的片段。
- **保存工程**：把工程保存到 `bin\demo_out.mlt`。
- **导出 MP4**：把当前时间线导出为 `bin\demo_out.mp4`（默认预设，1920x1080 H.264 + AAC）。

底部为提示条与只读日志框，每个操作都会打印 `[OK]` 或 `[FAIL]` 及服务返回的 JSON 摘要。

典型点击路径：启动 Shotcut LF 服务 → 双击 `bin\ZShotcutLFDemo.exe` → 点「连接服务」→ 等状态显示「服务在线」→ 点「一键演示」→ 在日志框看到全部 `[OK]` 后，在 `bin\` 下得到 `demo_out.mlt` 与 `demo_out.mp4`。

## 运行截图

点击「连接服务」「查询信息」「查询状态」后，窗口显示服务在线与返回的 JSON 摘要（仅截取该 Demo 窗口客户区）：

![Z-Shotcut-LF Pascal Demo 运行截图](../../docs/images/lazarus_demo.png)

## 命令行自检模式

不点界面也可以自检：

```powershell
bin\ZShotcutLFDemo.exe --selftest=bin\selftest.log --outdir=bin --endpoint=ipc:shotcut_demo
```

执行同样的 11 步操作，把每步结果写入 `--selftest` 指定的日志文件，全部成功时日志末尾为 `SELFTEST_RESULT=PASS` 并以退出码 0 结束。

## 重新编译

在 PowerShell 中进入本目录后执行：

```powershell
.\build.ps1
```

脚本会调用 `lazbuild`（默认取环境变量 `LAZBUILD` 或 PATH 中的 `lazbuild`）编译工程，产物为 `bin\ZShotcutLFDemo.exe`。若修改了仓库的 `clients\pascal\Z.Shotcut.LF.Client.pas`，请先把它复制覆盖到本目录 `lib\Z.Shotcut.LF.Client.pas` 再编译。

## 实测结果

- 工具链：Lazarus + FPC 3.2.2，Windows x64。
- 自检：11 个操作全部 `[OK]`，`SELFTEST_RESULT=PASS`。
- 产出：`demo_out.mlt` 与 `demo_out.mp4`，导出约 4 秒完成。