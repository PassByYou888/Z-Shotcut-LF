# Z-Shotcut-LF 服务 API

本文说明 Z-Shotcut-LF 通过 LingoFuse 对外暴露的服务：启动开关、协议信封、9 个 Call API 与错误码。

## 1. 启动开关

```powershell
shotcut.exe --lf-service --lf-endpoint ipc:shotcut --lf-app Shotcut --noupgrade
```

- `--lf-service`：启用 LingoFuse 服务发布；不传该参数时 Shotcut 行为与上游一致。
- `--lf-endpoint <端点>`：LingoFuse 端点名，默认 `ipc:shotcut`。并行运行多个实例时请改用不同端点。
- `--lf-app <App 名>`：LingoFuse App 名，默认 `Shotcut`。
- `--noupgrade`：上游开关，跳过更新检查，无人值守场景建议加上。

运行目录要求：

- 可执行文件旁需有 `LingoFuse64.dll`、`z_ipc_64.dll`、`mimalloc64.dll`、`mimalloc-redirect.dll`。
- 导出需要与 `shotcut.exe` 同目录的 `melt.exe`。
- MLT 插件目录在 Windows 上需位于程序目录的 `..\lib\mlt`，资源位于 `..\share\mlt`。

## 2. 启动与就绪时序

```mermaid
sequenceDiagram
  participant P as 外部程序
  participant S as Shotcut 进程
  participant L as LingoFuse 服务
  P->>S: 启动 shotcut.exe --lf-service
  S->>L: 后台线程创建服务并注册 9 个 Call
  L-->>P: 可连接，UI 未就绪时返回 unavailable
  S->>S: 主窗口、翻译、媒体与 MLT 初始化完成
  S->>L: 标记 lfUiReady
  P->>L: 调用 info / state / invoke / save / export
  L-->>P: 返回统一 JSON 信封
```

- 服务层在 Shotcut 媒体与主窗口初始化之前启动，后台线程对 `PrepareService` / `CreateApp` / `PrepareClient` / `RegisterCall` / `PrepareDone` 自动重试。
- 主窗口未完成初始化时，业务调用返回错误码 `unavailable`，提示稍后重试；客户端 `Connect` 与 `WaitForService` 会在超时窗口内重试。
- 所有业务调用被转发到 Qt 主线程执行，响应在调用线程返回。

## 3. 协议信封

所有 Call 的请求与响应都是 UTF-8 JSON 文本。响应统一为：

```json
{
  "ok": true,
  "v": 1,
  "api": "info",
  "data": {},
  "meta": { "api": "info", "elapsed_ms": 1, "ts": 0 }
}
```

失败时为：

```json
{
  "ok": false,
  "v": 1,
  "api": "export",
  "error": { "code": "invalid_argument", "message": "Give an absolute local output filename with extension." },
  "meta": { "api": "export", "elapsed_ms": 1, "ts": 0 }
}
```

- `ok`：业务是否成功；`v`：协议版本，当前为 1；`api`：被调用的 API 名。
- `data`：成功时的结果对象；`error.code` 与 `error.message`：失败时的错误码与说明。
- 常见错误码：`invalid_request`（缺少必填字段）、`invalid_argument`（参数非法）、`not_found`（路径或 API 不存在）、`unavailable`（界面尚未就绪或服务暂不可用）、`save_failed`、`unexpected_response`。

## 4. Call API 列表

- `ping`：无请求字段；返回 `{"pong":true}`。
- `info`：无请求字段；返回应用、端点、PID、工程与视频规格。
- `state`：无请求字段；返回播放头、播放列表、标记、任务快照。
- `capabilities`：`path` 可选；返回全部或单个 API 路径的元数据。
- `invoke`：`path` 必填，`args` 可选；返回内置 API 的调用结果。
- `open`：`path` 必填；返回 `fileName`、`revision`。
- `save`：`path` 必填，`withRelativePaths` 可选；返回 `saved`、`file`、`revision`。
- `export`：`target` 必填，`preset`、`overwrite`、`wait`、`timeout_s` 可选；返回任务快照与总体状态。
- `shutdown`：无请求字段；返回 `{"stopping":true}`，约 0.6 秒后进程退出。
### 4.1 ping

无参数。返回 `{"pong":true}`，用于存活探测。

### 4.2 info

返回字段包括：`app`、`apiVersion`、`endpoint`、`pid`、`errors`、`jobs`、`project`（`name`、`fileName`、`isModified`、`profile` 中的 `width`、`height`、`frame_rate`、`colorspace` 等）。

### 4.3 state

返回字段包括：`apiVersion`、`player`（`duration`、`inPoint`、`outPoint`、`position`、`playing`、`source`、`tab`）、`playlists`、`markers`、`filters`、`jobs`。

### 4.4 capabilities

- 请求 `{}` 或 `{"path":""}`：返回 `items` 数组，列出 Shotcut 内置 API 目录。
- 请求 `{"path":"timeline.addTrack"}`：返回 `item`，说明该路径的参数与返回。
- 路径不存在时返回 `not_found`。

### 4.5 invoke

请求：

```json
{ "path": "timeline.addTrack", "args": { "type": "video", "name": "V1" } }
```

- `args` 可为对象或数组；省略时按空参数处理。
- 返回 `data.result`（内置 API 的返回值）与 `data.status`（通常为 `"ok"`）、`data.revision`。
- 常用路径：`timeline.addTrack`、`timeline.appendClip`、`timeline.splitClip`，更多路径用 `capabilities` 查询。
- 三条常用封装对应的请求形态（Pascal 客户端已封装）：
  - 建轨：`{"path":"timeline.addTrack","args":{"type":"video","name":"V1"}}`
  - 追加片段：`{"path":"timeline.appendClip","args":[...]}`
  - 切分片段：`{"path":"timeline.splitClip","args":[...]}`

### 4.6 open

请求 `{"path":"<绝对或相对路径>",""}`（只需 `path`）。文件必须存在，否则返回 `not_found`。成功后返回 `fileName` 与 `revision`。

### 4.7 save

请求 `{"path":"<绝对路径>.mlt"}`，可选 `withRelativePaths`（默认 `true`）。

- `path` 省略且当前工程已有文件名时执行普通保存；既无 `path` 又无工程名返回 `invalid_request`。
- 保存失败返回 `save_failed`。
- 成功返回 `saved:true`、`file`（实际保存路径）、`revision`。

### 4.8 export

请求字段：

- `target`：必填，带扩展名的绝对本地输出路径；目录需已存在；不能指向当前工程文件。
- `preset`：可选，默认 `default`。
- `overwrite`：可选，默认 `false`。
- `wait`：可选，默认 `true`；为 `false` 时只启动导出并立刻返回任务 ID。
- `timeout_s`：可选，默认 600 秒；负值返回 `invalid_request`。

`wait=true` 时服务轮询任务直到结束或超时，返回 `data` 中的 `jobIds`、`jobs`（每项含 `id`、`status`、`elapsedMs` 等）、`status`（`succeeded`、`failed`、`timeout` 等）、`revision`、`target`。导出失败或超时以结果状态与 `error` 字段体现，调用方应同时检查 `ok` 与 `status`。

### 4.9 shutdown

无参数。启动 600 毫秒定时器后优雅退出 Shotcut 进程，返回 `{"stopping":true}`。

## 5. 调用示例

使用 Python 直接走 LingoFuse 或任意客户端时，请求体就是上述 JSON 文本；以本仓库 Pascal 客户端为例：

```pascal
C := TShotcutLFClient.Create('ipc:shotcut');
C.Connect;
C.WaitForService(30000);
C.AddTrack('video', 'V1', Resp);
C.AppendClip(0, '<media-dir>\clipA.mp4', Resp);
C.SplitClip(ShotcutLFJsonString(Resp, 'id'), 45, Resp);
C.SaveProject('<out-dir>\demo.mlt', Resp);
C.ExportVideo('<out-dir>\demo.mp4', Resp, 'default', 600);
C.ShutdownService(Resp);
```

更多细节见 `docs/PASCAL_CLIENT.md` 与 `docs/DEMOS.md`。
