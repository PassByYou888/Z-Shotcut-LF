# Z-Shotcut-LF — Shotcut Video Editor Exposed as a LingoFuse Service

**Z-Shotcut-LF** is a fork of the open-source video editor [Shotcut](https://github.com/mltframework/shotcut) (Qt6 / C++, GPL-3.0-or-later). It adds a `--lf-service` command-line switch: when launched with that switch, Shotcut publishes a [LingoFuse](https://github.com/PassByYou888/LingoFuse) service (App name `Shotcut`, default endpoint `ipc:shotcut`) in the same process. Any external program with a LingoFuse client can then drive the editor: add tracks, append clips, split clips, save `.mlt` projects, export `.mp4` files, or call any built-in Shotcut API path through `invoke`. Shotcut remains a complete standalone desktop editor; launched with the switch it also works as a programmable video editing backend.

- Upstream baseline: `mltframework/shotcut` master, commit `3f9128f12a08f4ddb86bc68c8e3fb83743ea5513`
- License: **GPL-3.0-or-later**, inherited from upstream (see `LICENSE` and `COPYING`)
- First client: Pascal (verified with Lazarus / FPC 3.2.2 and Delphi 10.4)
- Chinese documentation: `README.md`; machine-readable index: `llms.txt`

## Capabilities

| Capability | Entry | Notes |
|---|---|---|
| Service startup | `--lf-service` | Publishes LingoFuse service in the GUI process |
| Project inspection | `ping` / `info` / `state` | Liveness, version, project and playback snapshot |
| Timeline editing | `invoke` + Pascal wrapper | Tracks, clips, split and any built-in API |
| Project save | `save` | Saves `.mlt` to an absolute path |
| Video export | `export` | Waits for the job and returns job snapshots |
| Multi-language access | LingoFuse protocol v1 | Pascal client and two demos included |

## Architecture

```mermaid
flowchart LR
  App["External program / Pascal client"] --> LF["LingoFuse runtime"]
  LF -->|"ipc:shotcut"| Svc["Z-Shotcut-LF service layer (src/lf)"]
  Svc --> API["Shotcut built-in API (src/api)"]
  API --> UI["Main window / timeline / project"]
  API --> MLT["MLT render and export"]
```

- Service layer: `src/lf/lfservice.h`, `src/lf/lfservice.cpp`; protocol binding: `lf/LingoFuse.h`, `lf/LingoFuse.c`.
- Startup switches: `--lf-service`, `--lf-endpoint <endpoint>`, `--lf-app <app-name>`; see `docs/SERVICE_API.md`.
- Pascal client: `clients/pascal/Z.Shotcut.LF.Client.pas`, depending only on `lf/lingofuse_import.pas` and `lf/lingofuse_helper.pas`.

## Repository Layout

- `src/` — Shotcut sources (upstream body plus `src/lf/` service layer).
- `lf/` — LingoFuse C binding header and implementation (MIT, bundled).
- `clients/pascal/` — Pascal client unit and a copy of the LingoFuse Pascal binding.
- `demos/cli/` — Command-line smoke tool for both FPC (`.lpr`) and Delphi (`.dpr`).
- `demos/lazarus_demo/` — Lazarus/LCL form demo (paired `.lfm` / `.pas`, supports `--selftest`).
- `docs/` — Service API, build guide, Pascal client guide, demo walkthrough, upstream changes.
- `translations/`, `icons/`, etc. — Upstream resources, kept unmodified.

## Quick Start

### 1. Build

Follow `docs/BUILD.md` to build and install with CMake and the MSYS2 UCRT64 toolchain (Qt6, MLT 7, FFmpeg). The install directory contains `shotcut.exe`, `melt.exe`, `lib/CuteLogger.dll` and the LingoFuse runtime DLLs.

### 2. Launch Shotcut with the service

```powershell
shotcut.exe --lf-service --lf-endpoint ipc:shotcut --noupgrade
```

### 3. Call it from Pascal

```pascal
uses Z.Shotcut.LF.Client;

var
  C: TShotcutLFClient;
  Resp: string;
begin
  C := TShotcutLFClient.Create('ipc:shotcut');
  try
    if not C.Connect then Halt(1);
    if not C.WaitForService(30000) then Halt(1);
    C.AddTrack('video', 'V1', Resp);
    C.AppendClip(0, '<media-dir>\clipA.mp4', Resp);
    C.SplitClip(ShotcutLFJsonString(Resp, 'id'), 45, Resp);
    C.SaveProject('<out-dir>\demo.mlt', Resp);
    C.ExportVideo('<out-dir>\demo.mp4', Resp, 'default', 600);
  finally
    C.Disconnect;
    C.Free;
  end;
end;
```

See `docs/PASCAL_CLIENT.md` for the full method list and FPC/Delphi build commands, and `demos/lazarus_demo/README.md` for the GUI demo walkthrough.

## Verified Results

- Toolchains: Windows x64; FPC 3.2.2 (Lazarus) and Delphi 10.4 (`dcc64`) both compile and pass end-to-end runs against a real Shotcut LF service.
- CLI smoke (FPC and Delphi): add tracks, append 3 clips, split, save, export, shutdown — all pass with exit code 0.
- Lazarus GUI demo selftest: 11 operations all `[OK]`, `SELFTEST_RESULT=PASS`.
- Export output: 1920x1080 H.264 + AAC, 125 frames, about 5.01 seconds, about 230 KB, finished in about 4 seconds.
- Stability: the service starts listening before the main window is ready, becomes usable in about 4 seconds, and survives repeated launches without IPC deadlock.

## Known Limitations

- No prebuilt binaries are shipped; MLT plugins and Qt/MLT/FFmpeg runtime libraries come from the build environment. On Windows, MLT expects its plugin directory at `..\lib\mlt` relative to the executable directory.
- Export requires `melt.exe` beside `shotcut.exe`.
- `export` requires an absolute local `target` filename with an extension; `save` requires an absolute `path`.
- Only the Pascal client and demos are bundled; other languages can speak LingoFuse protocol v1 directly with JSON.

## License and Third Parties

This project inherits **GPL-3.0-or-later** from Shotcut. Files under `lf/` and `clients/pascal/lf/` are the LingoFuse binding (MIT). See `THIRD_PARTY_NOTICES.md` for other components and obligations. Redistributing binaries must satisfy GPL and all dependency licenses.

## Documentation Index

- `docs/SERVICE_API.md` — Startup switches, envelope, 9 Call APIs and request fields.
- `docs/BUILD.md` — Build steps, dependencies and install layout.
- `docs/PASCAL_CLIENT.md` — Pascal client methods, compilation and examples.
- `docs/DEMOS.md` — CLI and Lazarus demo usage and click paths.
- `docs/UPSTREAM_CHANGES.md` — Changes relative to the upstream baseline.
- `THIRD_PARTY_NOTICES.md` — Third-party components and licenses.
- `llms.txt` — Machine-readable map for LLM and automation tools.