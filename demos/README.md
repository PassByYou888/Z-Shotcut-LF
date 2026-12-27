# Z-Shotcut-LF Demos

本目录包含两组 Pascal 调用 Shotcut LF 服务的示例：

- `cli/`：命令行冒烟程序 `ZShotcutLFCLI`，同一份源码提供 FPC（`.lpr`）与 Delphi（`.dpr`）两个入口。
- `lazarus_demo/`：Lazarus/LCL 桌面窗口演示（成对 `.lfm` / `.pas`，12pt 正文），支持按钮操作与 `--selftest` 自检模式。

两组示例都依赖仓库 `clients\pascal\Z.Shotcut.LF.Client.pas` 与 LingoFuse 运行库（`LingoFuse64.dll`、`z_ipc_64.dll`、`mimalloc64.dll`、`mimalloc-redirect.dll`）。运行前请先用 `--lf-service --lf-endpoint <端点>` 启动 Shotcut，并把 `clipA.mp4`、`clipB.mp4` 放在程序可访问的目录。