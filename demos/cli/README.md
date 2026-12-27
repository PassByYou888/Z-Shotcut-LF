# Z-Shotcut-LF CLI Demo

`ZShotcutLFCLI` 通过 `Z.Shotcut.LF.Client` 连接 Shotcut LF 服务。默认模式依次执行：查询信息、查询状态、加视频轨 V1、加音频轨 A1、追加两段 clipA 与一段 clipB、切分片段、保存工程 `pascal_smoke.mlt`、导出 `pascal_smoke.mp4`、关闭服务。全部成功后打印 `CLI_SMOKE_DONE` 并以 0 退出。

第三参数传入 `edit` 时进入内置编辑器验证模式：把输出目录下的 `clipA.mp4` 与 `clipB.mp4` 传给 `Edit`，Shotcut 窗口加载素材并显示中文简化编辑界面；用户在窗口点「完成并导出并返回 (Ctrl+Enter)」后自动保存 `pascal_edit.mlt` 并导出 `pascal_edit_out.mp4`，客户端打印 `CLI_EDIT_DONE` 并关闭服务。

## 运行

```powershell
ZShotcutLFCLI.exe ipc:shotcut_demo <输出目录>
ZShotcutLFCLI.exe ipc:shotcut_demo <输出目录> edit
```

`<输出目录>` 需预先放入 `clipA.mp4` 与 `clipB.mp4`，同时程序目录需有 LingoFuse 运行库。

## FPC 编译

```powershell
fpc -Mdelphi -O1 -Fu clients\pascal -Fu clients\pascal\lf -FE out -FU out\units demos\cli\ZShotcutLFCLI.lpr
```

## Delphi 编译

先把 `demos\cli\ZShotcutLFCLI.dpr` 交给 `dcc64`，命名空间与库路径需包含 `System;System.Win;Winapi;Data;Xml;Vcl` 以及 Delphi 的 `win64\release`、`win64\release\psdk` 目录，并加 `-Uclients\pascal -Uclients\pascal\lf`。完整模板见 `build_delphi.ps1`。

## 验证结果

- FPC 3.2.2，Windows x64：对真实 Shotcut LF 服务实跑通过，产出 `.mlt` 与约 230 KB 的 1920x1080 H.264 + AAC `.mp4`。
- Delphi 10.4（dcc64），Windows x64：编译与实跑均通过，产出同样通过验证。
- `edit` 模式：FPC 3.2.2 与 Delphi 37.0 编译的 CLI 均在真实 Shotcut 窗口中点击「完成并导出并返回」后返回 229,994 B MP4，并输出 `CLI_EDIT_DONE`。