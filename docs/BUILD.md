# Z-Shotcut-LF 构建指南

本文说明如何在 Windows x64 上用 MSYS2 UCRT64 工具链构建 Z-Shotcut-LF，以及运行时的目录要求。Linux 与 macOS 沿用 Shotcut 上游 CMake 流程，不在本文实测范围。

## 1. 依赖

- MSYS2 UCRT64 环境（64 位），包含以下包：`mingw-w64-ucrt-x86_64-gcc`、`cmake`、`ninja`、`qt6-base`、`qt6-declarative`、`qt6-multimedia`、`qt6-websockets`、`mlt`、`ffmpeg`、`frei0r-plugins` 等。
- 本仓库自带的 LingoFuse C 绑定（`lf/LingoFuse.h`、`lf/LingoFuse.c`）与服务层（`src/lf/`），无需额外源码依赖。
- 运行期 DLL：`LingoFuse64.dll`、`z_ipc_64.dll`、`mimalloc64.dll`、`mimalloc-redirect.dll`。

## 2. 配置与编译

在 MSYS2 UCRT64 的 bash 中进入仓库根目录后执行（`<build-dir>` 为任意构建目录，`<install-dir>` 为安装目录）：

```bash
cmake -S . -B <build-dir> -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$MSYSTEM_PREFIX" \
  -DCMAKE_INSTALL_PREFIX="<install-dir>" \
  -DBUILD_DOCS=OFF
cmake --build <build-dir> -j
cmake --install <build-dir>
```

说明：

- 顶层 `CMakeLists.txt` 的 `project(... LANGUAGES C CXX)` 允许编译 LingoFuse C 绑定。
- `src/CMakeLists.txt` 将 `src/lf/lfservice.cpp`、`src/lf/lfservice.h` 与 `lf/LingoFuse.c` 编入 `shotcut` 可执行文件，并把仓库根目录加入包含路径。
- 若使用的 Qt 来自其他安装前缀，把 `-DCMAKE_PREFIX_PATH` 指向该前缀即可。

## 3. 安装目录与运行准备

`cmake --install` 之后，安装目录应包含：

- `shotcut.exe`、`share/shotcut/`、`lib/CuteLogger.dll`。
- 中文翻译：Windows 上 CMake 只生成 `.qm` 而不安装，需要手工复制：
  - 构建产物 `<build-dir>/translations/shotcut_zh_CN.qm`（以及按需的 `shotcut_zh_TW.qm`）复制到 `<install-dir>/share/translations/`（便携布局中为 `app/share/translations/`）。
  - Qt 翻译 `qt_zh_CN.qm`、`qtbase_zh_CN.qm` 从 MSYS2 的 `<msystem>/ucrt64/share/qt6/translations/` 复制到同一目录，或随 Qt 的 `QLibraryInfo::TranslationsPath` 一起分发。
  - 缺少这些文件时界面会回退英文；默认语言已设为 `zh_CN`，复制后启动即显示简体中文。
- 从构建出的 MLT 安装中复制或链接同目录可用的 `melt.exe`（导出任务依赖它）。
- 把 LingoFuse 运行库放入 `shotcut.exe` 同目录或 `lib/`（加载器可搜索到的位置）。
- MLT 插件与资源：Windows 上 `libmlt-7.dll` 默认相对可执行文件向上查找 `..\lib\mlt` 与 `..\share\mlt`。常见做法是在安装目录的上一级建立 `lib\mlt` 与 `share\mlt` 指向 MSYS2 UCRT64 对应目录的目录联接；若要以绿色包发布，请把这两个目录放入程序目录上一级并带上所需的 Qt/MLT/FFmpeg 运行库。

启动命令：

```powershell
shotcut.exe --lf-service --lf-endpoint ipc:shotcut --noupgrade
```

- 若缺少 MLT 插件，启动日志会出现 `mlt_repository_init: no plugins found`，随后调用建轨等操作可能崩溃，请先检查 `..\lib\mlt` 是否包含 `libmltcolor.dll`、`libmltcore.dll`、`libmltavformat.dll` 等插件。
- 导出时若报找不到 `melt`，确认 `melt.exe` 与 `shotcut.exe` 在同一目录。
- 无人值守场景建议设置环境变量 `SHOTCUT_WATCHDOG=1` 并传入 `--noupgrade` 与 `--appdata <目录>`，避免弹窗与升级检查影响自动化。本分支中 `noUpgrade()` 恒为 `true`，即使不传 `--noupgrade` 也不会检查更新。
- MSYS2 环境提示（本地构建记录）：若 `pacman` 因内置 gpg 2.4.9 锁文件死循环无法安装，可清理 MSYS2 根目录下 `etc/pacman.d/gnupg` 锁并调整 `etc/pacman.conf` 的 `SigLevel`、`LocalFileSigLevel` 配置绕过，包镜像可使用阿里云 UCRT64 镜像。此改动只影响本地构建机，与源码无关。

## 4. 编译 Pascal 客户端与 Demo

- FPC 3.2.2：见 `docs/PASCAL_CLIENT.md` 与 `demos/cli/build_fpc.ps1`。
- Delphi 10.4（`dcc64`）：见 `demos/cli/build_delphi.ps1`，脚本会自动定位 Embarcadero 安装目录或使用 `-DelphiBin` 指定。
- Lazarus 窗体 Demo：进入 `demos/lazarus_demo/` 执行 `.\build.ps1`，或直接用 `lazbuild --ws=win32 --cpu=x86_64 --os=win64 ZShotcutLFDemo.lpi`。

## 5. 验证清单

1. `shotcut.exe --lf-service --lf-endpoint ipc:shotcut --noupgrade` 启动后，日志出现服务监听记录。
2. 运行 `demos/cli` 编译出的 `ZShotcutLFCLI.exe ipc:shotcut <输出目录>`，看到 `CLI_SMOKE_DONE` 且生成 `.mlt` 与 `.mp4`。
3. 运行 `ZShotcutLFDemo.exe --selftest=<日志> --outdir=<输出目录> --endpoint=ipc:shotcut`，日志末尾为 `SELFTEST_RESULT=PASS`。
4. 用 `ffprobe` 等工具确认导出文件为带视频轨与音频轨的 MP4。
5. 内置编辑器验收：启动服务后运行 `ZShotcutLFCLI.exe ipc:shotcut <输出目录> edit`（或在客户端调用 `Edit`），确认：窗口为简体中文、原菜单/工具条隐藏、自定义顶栏含状态胶囊、绿色「完成并导出并返回 (Ctrl+Enter)」与「取消」、顶栏下方有单行中文操作引导条、预览显示真实画面、时间线已加载输入素材；点击「完成并导出并返回」后先出现全窗口导出遮罩（显示输出文件名、不显示本机路径，Jobs 等面板不弹出），导出完成自动关闭编辑窗口并生成 `pascal_edit.mlt` 与 `pascal_edit_out.mp4`，输出 `CLI_EDIT_DONE`；另跑一次取消流程确认返回 `cancelled`。