# SDL2-lite：可选的最小 SDL2 兼容层

本目录的 `SDL2stub.lpr` 是 Z-Shotcut-LF 自有的极简 SDL2 ABI 兼容层（GPL-3.0-or-later），可作为无显示/纯命令行导出场景的可选替代 `app/SDL2.dll`。

## 与便携包当前默认配置的关系

- 当前便携包为支持内置编辑器 `edit` 的真实视频预览，在 `app/` 中提供完整 `SDL2.dll`（MSYS2 sdl2-compat 2.32.x）+ `SDL3.dll`，并默认加载 `lib/mlt/libmltsdl2.dll`；在该组合下预览、时间线与导出均已在纯净 PATH 实测通过。
- 若在极端无显示服务器上 `melt.exe` 因完整 SDL2 初始化阻塞，可把 `SDL2stub.lpr` 编译为 `SDL2.dll` 替换 `app/SDL2.dll`。该桩只满足纯命令行导出，不提供视频预览。

## 用途

Windows 版 `melt.exe` 导入 8 个 SDL2 符号：`SDL_PollEvent`、`SDL_SetMainReady`、`SDL_ShowSimpleMessageBox`、`SDL_free`、`SDL_iconv_string`、`SDL_memcpy`、`SDL_strlen`、`SDL_wcslen`。其中 `SDL_wcslen` 与 `SDL_iconv_string` 用于把 Windows 的 UTF-16 命令行转成 UTF-8；其余为命令行/消息框辅助。

## 编译

需要 FPC 3.2.2 或兼容版本（64 位 Windows 目标）：

```powershell
fpc -Mobjfpc -O2 -Xs -oSDL2.dll portable/sdl2-lite/SDL2stub.lpr
```

把生成的 `SDL2.dll` 放到便携包 `app/` 目录即可。`SDL_iconv_string` 必须真实完成 UTF-16LE 与 UTF-8 之间的转换；如果返回空指针，`melt.exe` 会报 `Out of memory - aborting` 并退出。

## 许可

`SDL2stub.lpr` 采用 GPL-3.0-or-later，与 Z-Shotcut-LF 项目整体许可一致。完整 SDL2/SDL3 运行库属于 SDL 项目（zlib 许可），详见 `THIRD_PARTY_NOTICES.md`。