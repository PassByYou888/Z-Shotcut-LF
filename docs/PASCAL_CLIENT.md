# Pascal 客户端使用指南

`clients/pascal/Z.Shotcut.LF.Client.pas` 是 Z-Shotcut-LF 的官方 Pascal 客户端，适用于 Lazarus/FPC 3.2.2 与 Delphi 10.4（Windows x64）。它只依赖同目录 `lf/` 下的 `lingofuse_import.pas` 与 `lingofuse_helper.pas`，不依赖 Z.Core、Z.Json 或其他第三方单元。

## 1. 单元与常量

- `SHOTCUT_LF_DEFAULT_ENDPOINT = 'ipc:shotcut'`：默认服务端点。
- `SHOTCUT_LF_SERVICE_APP = 'Shotcut'`：LingoFuse App 名。
- `TShotcutLFClient`：客户端类，构造 `Create(Endpoint, AppName)` 时两个参数都有默认值。

## 2. 连接与生命周期

- `Connect: Boolean`：初始化 LingoFuse 客户端并发布本地调用端；失败时原因见 `LastError`。
- `WaitForService(TimeoutMs = 30000): Boolean`：在超时窗口内等待服务端发布 App 并可取到 API。
- `WaitForApi(ApiName: string; TimeoutMs = 15000): Boolean`：等待指定 Call API 可用。
- `ServicePublished: Boolean`：查询服务端 App 是否已发布。
- `Sync`：泵送 LingoFuse 消息；VCL/LCL 主线程程序中应定时调用，线程内长阻塞调用期间也会内部泵送。
- `Disconnect`：断开连接；不关闭远端 Shotcut 服务。

## 3. 查询与通用调用

- `Ping(out Resp): Boolean`：存活检查。
- `Info(out Resp): Boolean`：查询服务端信息。
- `State(out Resp): Boolean`：查询播放与工程状态。
- `CallApi(const Api: string; const ReqJson: string; out Resp: string; TimeoutMs): Boolean`：调用任意 Call API，传入完整 JSON 请求文本。
- `InvokePath(const Path: string; const ArgsJson: string; out Resp: string; TimeoutMs): Boolean`：调用 `invoke`，`Path` 为内置 API 路径，`ArgsJson` 为参数 JSON 文本。
- `ShutdownService(out Resp): Boolean`：请求远端 Shotcut 优雅退出。

## 4. 编辑与输出封装

- `AddTrack(const TrackType: string; const TrackName: string; out Resp: string): Boolean`：追加轨道，`TrackType` 为 `video` 或 `audio`。
- `AppendClip(TrackIndex: Integer; const Resource: string; out Resp: string): Boolean`：把媒体文件追加到指定轨道的末尾；响应 `data.result.id` 为新片段 ID，`duration` 为帧数。
- `SplitClip(const ClipId: string; Position: Integer; out Resp: string): Boolean`：在帧位置 `Position` 切分片段；响应 `data.result.left`、`right` 为新片段。
- `SaveProject(const Path: string; out Resp: string): Boolean`：保存 `.mlt` 工程；`Path` 必须是绝对路径。
- `ExportVideo(const TargetPath: string; out Resp: string; const Preset: string = 'default'; WaitSec: Integer = 600): Boolean`：导出视频；`TargetPath` 必须是带扩展名的绝对本地路径且目录已存在。

所有方法在传输或超时失败时返回 `False`，原因写入 `LastError`；传输成功但业务失败时返回 `True` 且 `Resp` 中 `"ok":false`，请用 `ShotcutLFReplyOk(Resp)` 判定业务成功，并在导出时同时检查 `"status"` 是否为 `"succeeded"`。

## 5. JSON 辅助函数

- `ShotcutLFJsonEscape(const S: string): string`：转义为 JSON 字符串内容（不含两侧引号）。
- `ShotcutLFJsonString(const Json: string; const Key: string): string`：从响应中提取第一个名为 `Key` 的字符串值，如片段 `id`。
- `ShotcutLFReplyOk(const Json: string): Boolean`：判断响应信封是否 `"ok":true`。
- `ShotcutLFCall(...)`：单次调用并返回 `TShotcutLFReply`（含 `Ok` 与 `Response`）。

## 6. 最小示例

```pascal
uses SysUtils, Z.Shotcut.LF.Client;

var
  C: TShotcutLFClient;
  Resp, ClipId: string;
begin
  C := TShotcutLFClient.Create('ipc:shotcut');
  try
    if not C.Connect then
    begin
      WriteLn('connect failed: ', C.LastError);
      Halt(1);
    end;
    if not C.WaitForService(30000) then
    begin
      WriteLn('service not ready: ', C.LastError);
      Halt(1);
    end;

    if not C.AddTrack('video', 'V1', Resp) then Halt(2);
    if not C.AppendClip(0, '<media-dir>\clipA.mp4', Resp) then Halt(2);
    ClipId := ShotcutLFJsonString(Resp, 'id');
    if not C.SplitClip(ClipId, 45, Resp) then Halt(2);
    if not C.SaveProject('<out-dir>\demo.mlt', Resp) then Halt(3);
    if not C.ExportVideo('<out-dir>\demo.mp4', Resp, 'default', 600) then Halt(4);
  finally
    C.Disconnect;
    C.Free;
  end;
end.
```

## 7. FPC 编译命令

```powershell
fpc -Mdelphi -O1 -Fu clients\pascal -Fu clients\pascal\lf -FE out -FU out\units your_app.lpr
```

- `out\units` 目录需提前创建。
- 客户端使用了 `SyncObjs.TCriticalSection`、`Winapi.Windows` 等单元；按仓库 Demo 写法在 `uses` 中显式限定即可。
- FPC 3.2.2 不允许默认参数之后出现 `out` 参数，`ExportVideo` 的参数顺序已按此规则安排。

## 8. Delphi 编译命令

在 PowerShell 中执行 `demos\cli\build_delphi.ps1` 即可；手工命令行要点：

- 先调用 Embarcadero `bin\rsvars.bat` 设置环境，再运行 `dcc64`。
- 必须显式传入命名空间：`-NS"System;System.Win;Winapi;Data;Xml;Vcl"`。
- 用 `-U` 指向 `clients\pascal`、`clients\pascal\lf`，以及 Delphi 的 `lib\win64\release` 与 `lib\win64\release\psdk`。
- 入口文件是 `demos\cli\ZShotcutLFCLI.dpr`（与 `.lpr` 同源）。

## 9. 实测结果

- FPC 3.2.2 编译的 `ZShotcutLFCLI.exe`：对真实 Shotcut LF 服务完成建轨 → 追加 3 个片段 → 切分 → 保存 → 导出 → 退出，退出码 0。
- Delphi 10.4（`dcc64`）编译的 `ZShotcutLFCLI.exe`：同样流程全部通过，退出码 0。
- Lazarus/LCL 窗体 Demo：连接服务后逐按钮操作与 `--selftest` 全流程均通过，导出文件约 230 KB、1920x1080 H.264 + AAC。