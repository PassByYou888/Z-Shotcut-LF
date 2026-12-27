# Demo 运行与点击路径

本仓库提供两组 Pascal Demo：命令行冒烟 `demos/cli/` 与 Lazarus 窗体演示 `demos/lazarus_demo/`。两者都通过 `clients/pascal/Z.Shotcut.LF.Client.pas` 调用 Shotcut LF 服务。

## 1. 准备

1. 按 `docs/BUILD.md` 编译并安装 Shotcut，确保运行目录有 `shotcut.exe`、`melt.exe`、LingoFuse 运行库与 MLT 插件。
2. 准备两段素材 `clipA.mp4` 与 `clipB.mp4`（例如用 FFmpeg 生成 3 秒与 2 秒的测试片段），放在 Demo 能访问的目录。
3. 启动服务：

```powershell
shotcut.exe --lf-service --lf-endpoint ipc:shotcut --noupgrade
```

4. 把 `LingoFuse64.dll`、`z_ipc_64.dll`、`mimalloc64.dll`、`mimalloc-redirect.dll` 放到 Demo 可执行文件同目录。

## 2. 命令行 Demo（demos/cli）

运行：

```powershell
ZShotcutLFCLI.exe ipc:shotcut <输出目录>
```

`<输出目录>` 中需预先放好 `clipA.mp4` 与 `clipB.mp4`。程序依次执行：

1. `info` 查询服务信息。
2. `state` 查询播放与工程状态。
3. `addTrack video V1` 建视频轨。
4. `addTrack audio A1` 建音频轨。
5. `appendClip` 向视频轨追加 `clipA.mp4`、`clipB.mp4`、`clipA.mp4`。
6. `splitClip` 在播放头切分最近添加的片段。
7. `save` 保存为 `<输出目录>\pascal_smoke.mlt`。
8. `export` 导出为 `<输出目录>\pascal_smoke.mp4`。
9. `shutdown` 关闭服务。

全部成功后打印 `CLI_SMOKE_DONE` 并以 0 退出；任一步失败打印 `[FAIL]` 并以非 0 退出。

内置编辑器验证模式：

```powershell
ZShotcutLFCLI.exe ipc:shotcut <输出目录> edit
```

程序调用 `Edit` 加载 `clipA.mp4` 与 `clipB.mp4`，Shotcut 弹出简体中文的内置编辑器窗口；用户在窗口点「完成并导出并返回 (Ctrl+Enter)」后自动保存 `pascal_edit.mlt` 并导出 `pascal_edit_out.mp4`，程序打印 `CLI_EDIT_DONE` 并关闭服务。使用 UI 自动化测试时，按钮名为 `完成并导出并返回 (Ctrl+Enter)` 或 `取消`。

编译：FPC 用 `build_fpc.ps1`，Delphi 用 `build_delphi.ps1`；也可按 `demos/cli/README.md` 中的命令行手动编译。

## 3. Lazarus 窗体 Demo（demos/lazarus_demo）

### 3.1 用途

Lazarus/LCL 桌面窗口，用来演示并自检 Pascal 通过 LingoFuse 操控 Shotcut：连接服务、建轨、加片段、切分、保存工程、导出 MP4。界面使用成对 `.lfm` 窗体与 `.pas` 代码，正文 12pt。

### 3.2 编译

进入 `demos/lazarus_demo/` 后执行：

```powershell
.\build.ps1
```

或：

```powershell
lazbuild --ws=win32 --cpu=x86_64 --os=win64 ZShotcutLFDemo.lpi
```

产物为 `bin\ZShotcutLFDemo.exe`。详细文件说明见 `demos/lazarus_demo/README.md`。

### 3.3 点击路径

顶部栏：

- **LingoFuse 端点** 输入框：默认 `ipc:shotcut_demo`，改成与服务启动参数一致的端点。
- **连接服务**：点击后状态标签显示「状态：已连接（等待服务）」，服务就绪后显示「状态：已连接，服务在线」，中间操作按钮变可用。
- **断开连接**：断开当前连接，状态回到「状态：未连接」。
- **关闭服务**：请求远端 Shotcut 退出。

中间操作区（连接成功后可用）：

- **一键演示**：自动执行查询信息 → 查询状态 → 加视频轨 V1 → 加音频轨 A1 → 添加片段 A → 添加片段 B → 添加片段 A → 切分片段 → 保存工程 → 导出 MP4，结束后自动关闭服务。
- **查询信息**：调用 `info`。
- **查询状态**：调用 `state`。
- **加视频轨 V1**：追加视频轨 V1。
- **加音频轨 A1**：追加音频轨 A1。
- **添加片段 A**：把 `bin\clipA.mp4` 追加到当前轨道。
- **添加片段 B**：把 `bin\clipB.mp4` 追加到当前轨道。
- **切分片段**：在播放头切分最近添加的片段。
- **保存工程**：保存到 `bin\demo_out.mlt`。
- **导出 MP4**：导出到 `bin\demo_out.mp4`。

底部只读日志框显示每个操作的 `[OK]` / `[FAIL]` 与服务返回的 JSON 摘要。

典型路径：启动 Shotcut LF 服务 → 运行 `bin\ZShotcutLFDemo.exe` → 点「连接服务」→ 等「服务在线」→ 点「一键演示」→ 在 `bin\` 得到 `demo_out.mlt` 与 `demo_out.mp4`。

### 3.4 自检模式

```powershell
bin\ZShotcutLFDemo.exe --selftest=bin\selftest.log --outdir=bin --endpoint=ipc:shotcut
```

执行同样 11 步操作，日志末尾输出 `SELFTEST_RESULT=PASS` 并以退出码 0 结束。

## 4. 实测结果

- CLI（FPC 3.2.2 与 Delphi 10.4）：全部步骤通过，退出码 0，产出约 230 KB 的 MP4。
- Lazarus 窗体 Demo：11 个操作全部 `[OK]`，`SELFTEST_RESULT=PASS`。
- 导出视频：1920x1080 H.264 + AAC，125 帧，约 5.01 秒。