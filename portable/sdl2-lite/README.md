# SDL2-lite：便携包 `melt.exe` 的 SDL2 兼容层

本目录的 `SDL2stub.lpr` 是 Z-Shotcut-LF 自有的极简 SDL2 ABI 兼容层（GPL-3.0-or-later），编译产物在便携包中命名为 `app/SDL2.dll`。

## 用途

Windows 版 `melt.exe` 导入 8 个 SDL2 符号：`SDL_PollEvent`、`SDL_SetMainReady`、`SDL_ShowSimpleMessageBox`、`SDL_free`、`SDL_iconv_string`、`SDL_memcpy`、`SDL_strlen`、`SDL_wcslen`。其中 `SDL_wcslen` 与 `SDL_iconv_string` 用于把 Windows 的 UTF-16 命令行转成 UTF-8；其余为命令行/消息框辅助。

部分无显示/服务器 Windows 主机加载完整 SDL2 运行库时会在 DLL 附加阶段阻塞；`SDL2stub.lpr` 只实现 `melt.exe` 实际用到的这 8 个函数，不初始化 SDL 设备，因此导出任务在纯净 PATH 下也能稳定启动。

Shotcut 主程序本身不导入 SDL2；需要 SDL2 预览消费者的 `libmltsdl2.dll` 已移到便携包的 `lib/mlt-optional/`，默认不加载。

## 编译

需要 FPC 3.2.2 或兼容版本（64 位 Windows 目标）：

```powershell
fpc -Mobjfpc -O2 -Xs -oSDL2.dll portable/sdl2-lite/SDL2stub.lpr
```

把生成的 `SDL2.dll` 放到便携包 `app/` 目录即可。`SDL_iconv_string` 必须真实完成 UTF-16LE 与 UTF-8 之间的转换；如果返回空指针，`melt.exe` 会报 `Out of memory - aborting` 并退出。

## 许可

`SDL2stub.lpr` 采用 GPL-3.0-or-later，与 Z-Shotcut-LF 项目整体许可一致。完整 SDL2 运行库属于 SDL 项目（zlib 许可），便携包默认不附带。