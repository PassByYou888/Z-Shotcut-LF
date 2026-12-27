# Z-Shotcut-LF 服务 API

本文说明 Z-Shotcut-LF 通过 LingoFuse 对外暴露的服务：启动开关、协议信封、10 个 Call API（含内置交互编辑器 `edit`）与错误码。

## 1. 启动开关

```powershell
shotcut.exe --lf-service --lf-endpoint ipc:shotcut --lf-app Shotcut --noupgrade
```

- `--lf-service`：启用 LingoFuse 服务发布；不传该参数时 Shotcut 行为与上游一致。
- `--lf-endpoint <端点>`：LingoFuse 端点名，默认 `ipc:shotcut`。并行运行多个实例时请改用不同端点。
- `--lf-app <App 名>`：LingoFuse App 名，默认 `Shotcut`。
- `--noupgrade`：上游开关，跳过更新检查。本分支默认已关闭自动更新/升级提示（`noUpgrade()` 恒为 `true`），保留该参数用于兼容旧启动脚本。

本分支的默认行为调整：

- 界面语言默认固定为简体中文（`zh_CN`）；用户曾在设置中显式选择过其他语言时仍以用户保存的语言为准。
- 自动更新检查与升级提示已关闭。
- 不带 `--lf-service` 启动时仍是完整的独立 Shotcut 桌面编辑器，只是语言与更新行为按上述默认值生效。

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
  S->>L: 后台线程创建服务并注册 10 个 Call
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
- `edit`：`inputs`（或 `input`）与 `output` 必填；打开原生 Shotcut 内置编辑窗口，用户点击「完成并导出并返回」（或按 Ctrl+Enter）后自动保存工程并导出，返回编辑结果；取消或按 Esc/关闭窗口返回 `cancelled`。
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

### 4.10 edit（内置交互编辑器）

`edit` 把 Shotcut 原生 GUI 当作一次性的“内置视频编辑器”打开：素材按顺序加载到时间线，界面切换为简化编辑布局，用户直接预览、切分、删除、添加素材或加滤镜，点顶部绿色按钮「完成并导出并返回 (Ctrl+Enter)」（或按 Ctrl+Enter）后自动保存 `.mlt` 并导出，API 随即将输出文件路径返回给调用方。适合宿主程序（例如 GIF/视频素材库）在需要人工微调时弹出编辑器、确认后立即拿回成品。

请求字段：

- `inputs`：字符串数组，按顺序加载到时间线的素材路径（视频、GIF 等）；也兼容单个字符串 `input`。文件必须存在。
- `output`：必填，带扩展名的绝对本地输出路径；所在目录必须已存在，且不能与任一输入文件相同。
- `preset`：可选。省略时按输出扩展名自动选择：`.gif` → `stock:consumer/avformat/GIF`，`.webp` → `stock:consumer/avformat/webp`，`.webm` → `stock:consumer/avformat/webm`，其他 → `default`；也可传字面量 `gif`（不区分大小写）或完整 MLT consumer 名。
- `project`：可选，保存编辑工程的 `.mlt` 绝对路径；省略时保存到配置目录的 `lf-edit-last.mlt`。
- `overwrite`：可选，默认 `true`；输出文件已存在时是否覆盖。
- `timeout_s`：可选，默认 `0`（不限制等待用户操作的时间）；大于 0 时超过该秒数仍未确认则结束编辑并返回 `timeout`。
- `export_timeout_s`：可选，默认 `600`；用户确认后等待后台导出的最长时间。
- `title`：可选，显示在窗口标题中的任务标题。

界面与交互：

- 窗口使用简体中文；隐藏原菜单栏、主工具条、状态栏与非必要停靠面板，只保留预览播放器、时间线（底部）、可开关的滤镜面板，以及自定义顶栏。
- 顶栏显示品牌「● Z-Shotcut-LF 视频编辑器」与状态胶囊（编辑中显示已加载素材数，确认后显示正在导出，取消后显示正在返回）；顶栏下方固定显示单行中文操作引导条，提示「① 在下方时间线剪辑素材（切分 / 删除片段 / 撤销 / 添加素材） ② 完成后点右上角绿色『完成并导出并返回』，自动保存并导出，随后关闭窗口并返回你的程序」。
- 顶栏按钮：`播放 / 暂停`、`切分`、`删除片段`、`撤销`、`重做`、`添加素材`、`滤镜`、`取消`、`完成并导出并返回 (Ctrl+Enter)`；主确认按钮为绿色高亮，悬停提示说明会自动保存工程、导出并关闭窗口返回调用程序。
- 点击确认后先保存工程并显示全窗口导出遮罩「正在导出编辑结果…」，卡片内显示「正在保存工程并导出视频，完成后自动关闭窗口并返回你的程序。」、绿色输出文件名与进度条；遮罩期间自动隐藏 Jobs 等非必要停靠面板，不显示本机路径。导出完成后遮罩关闭、编辑窗口隐藏并通过 API 返回结果。
- `Ctrl+Enter` 等同于点击「完成并导出并返回」；`Esc`、`取消` 按钮、关闭窗口均视为取消，取消时引导条提示「已取消，正在返回…」。
- 输入为单个 `.mlt`/`.xml` 时直接打开该工程；否则新建工程并按顺序把输入素材追加到第一条视频轨。
- 确认后先保存工程，再启动导出任务；导出成功返回 `completed`，导出失败返回 `export_failed`。
- 编辑结束后编辑窗口隐藏，Shotcut 进程与服务保持存活，可继续下一次 `edit` 或其他 API 调用；需要退出时调用 `shutdown`。

成功返回（`ok:true`）的 `data`：

```json
{
  "status": "completed",
  "completed": true,
  "output": "<输出目录>/edited.mp4",
  "project": "<输出目录>/edited.mlt",
  "preset": "default",
  "format": "mp4",
  "size": 229994,
  "jobs": [{ "id": "...", "type": "export", "status": "succeeded", "progress": 100 }]
}
```

用户取消时：

```json
{
  "status": "cancelled",
  "cancelled": true,
  "output": null,
  "project": "<输出目录>/edited.mlt",
  "preset": "default"
}
```

常见错误：`invalid_request`（缺少 `inputs`/`output`、输出或工程不是绝对路径、输出/工程目录不存在、输出与输入相同、`timeout_s`/`export_timeout_s` 为负等）、`not_found`（输入素材不存在）、`busy`（已有一次编辑会话正在进行）、`load_failed`（素材或工程无法加载）、`export_failed`、`timeout`。用户取消属于正常业务结果，返回 `ok:true` 与 `status:"cancelled"`。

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
// 打开内置编辑器，用户在窗口内编辑后点「完成并导出并返回」，函数返回导出结果
C.Edit('["<media-dir>\\clipA.mp4","<media-dir>\\clipB.mp4"]',
  '<out-dir>\edited.mp4', Resp, '', '<out-dir>\edited.mlt', 0);
C.ShutdownService(Resp);
```

内置编辑器也可以输出 GIF：把 `output` 写成 `.gif` 并留空 `preset` 即可自动使用 GIF 导出预设；输入同样支持 GIF 文件。

更多细节见 `docs/PASCAL_CLIENT.md` 与 `docs/DEMOS.md`。
