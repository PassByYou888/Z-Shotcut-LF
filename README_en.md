# Z-Shotcut-LF — Shotcut Video Editor Exposed as a LingoFuse Service

**Z-Shotcut-LF** is a fork of the open-source video editor [Shotcut](https://github.com/mltframework/shotcut) (Qt6 / C++, GPL-3.0-or-later). It adds a `--lf-service` command-line switch: when launched with that switch, Shotcut publishes a [LingoFuse](https://github.com/PassByYou888/LingoFuse) service (App name `Shotcut`, default endpoint `ipc:shotcut`) in the same process. Any external program with a LingoFuse client can then drive the editor: add tracks, append clips, split clips, save `.mlt` projects, export `.mp4` files, or call any built-in Shotcut API path through `invoke`. Shotcut remains a complete standalone desktop editor; launched with the switch it also works as a programmable video editing backend.

- Upstream baseline: `mltframework/shotcut` master, commit `3f9128f12a08f4ddb86bc68c8e3fb83743ea5513`
- License: **GPL-3.0-or-later**, inherited from upstream (see `LICENSE` and `COPYING`)
- First client: Pascal (verified with Lazarus / FPC 3.2.2 and Delphi 10.4)
- Portable package: a self-contained Windows x64 archive is attached to Releases; see `docs/PORTABLE.md`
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
- `docs/` — Service API, build guide, portable package, Pascal client guide, demo walkthrough, upstream changes.
- `portable/sdl2-lite/` — Lightweight SDL2 compatibility layer source used by the portable `melt.exe` (GPL-3.0-or-later).
- `translations/`, `icons/`, etc. — Upstream resources, kept unmodified.

## Quick Start

### 1. Build

Follow `docs/BUILD.md` to build and install with CMake and the MSYS2 UCRT64 toolchain (Qt6, MLT 7, FFmpeg). The install directory contains `shotcut.exe`, `melt.exe`, `lib/CuteLogger.dll` and the LingoFuse runtime DLLs.

### 2. Launch Shotcut with the service

```powershell
shotcut.exe --lf-service --lf-endpoint ipc:shotcut --noupgrade
```

### 3. Run the portable package (Windows x64)

The Release assets include a self-contained `Z-Shotcut-LF-Portable` archive with `shotcut.exe`, `melt.exe`, Qt6 / MLT / FFmpeg runtimes, MLT plugins and data, the LingoFuse runtime, Pascal client sources and documentation. After extraction no MSYS2, Qt or MLT installation is required; run `app\shotcut.exe --lf-service --noupgrade` to expose the LingoFuse service. See `docs/PORTABLE.md` for layout, the SDL2 compatibility layer and rebuild steps.

### 4. Call it from Pascal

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
- Portable smoke test: with a clean PATH, startup, tracks, clips, split, `.mlt` save and 1920x1080 H.264+AAC MP4 export all pass; export takes about 4 seconds and produces about 230 KB, with zero missing MLT metadata warnings.

## Known Limitations

- No prebuilt binaries are in the repository itself; the Windows x64 portable package is distributed separately as a Release asset (see `docs/PORTABLE.md`). When building from source, MLT plugins and Qt/MLT/FFmpeg runtimes come from the build environment; on Windows, MLT expects its plugin directory at `..\lib\mlt` relative to the executable directory.
- The portable package loads 15 core MLT plugins by default; 10 optional plugins live in `lib\mlt-optional\` and are not loaded by default, including `libmltsdl2.dll`, which requires the full SDL2 runtime.
- Export requires `melt.exe` beside `shotcut.exe`.
- `export` requires an absolute local `target` filename with an extension; `save` requires an absolute `path`.
- Only the Pascal client and demos are bundled; other languages can speak LingoFuse protocol v1 directly with JSON.

## License and Third Parties

This project inherits **GPL-3.0-or-later** from Shotcut. Files under `lf/` and `clients/pascal/lf/` are the LingoFuse binding (MIT). `portable/sdl2-lite/SDL2stub.lpr` is the project's own SDL2 compatibility layer (GPL-3.0-or-later). See `THIRD_PARTY_NOTICES.md` for other components and obligations. Redistributing binaries must satisfy GPL and all dependency licenses.

## Documentation Index

- `docs/SERVICE_API.md` — Startup switches, envelope, 9 Call APIs and request fields.
- `docs/BUILD.md` — Build steps, dependencies and install layout.
- `docs/PORTABLE.md` — Windows x64 portable package layout, startup, SDL2 compatibility layer and rebuild steps.
- `docs/PASCAL_CLIENT.md` — Pascal client methods, compilation and examples.
- `docs/DEMOS.md` — CLI and Lazarus demo usage and click paths.
- `docs/UPSTREAM_CHANGES.md` — Changes relative to the upstream baseline.
- `THIRD_PARTY_NOTICES.md` — Third-party components and licenses.
- `llms.txt` — Machine-readable map for LLM and automation tools.
## Project Dependencies

- Upstream project: Shotcut (`mltframework/shotcut`, GPL-3.0-or-later); this project adds a LingoFuse service layer on top of an upstream snapshot.
- Build toolchain: CMake, MSYS2 UCRT64 (GCC and Ninja / Make), Qt 6, MLT 7, FFmpeg; see `docs/BUILD.md`.
- Runtime dependencies: `melt.exe` and `lib/CuteLogger.dll` beside `shotcut.exe`; LingoFuse runtime `LingoFuse64.dll`, `z_ipc_64.dll`, `mimalloc64.dll`, `mimalloc-redirect.dll`; on Windows, MLT plugins live at `..\lib\mlt` relative to the executable directory, and Qt / MLT / FFmpeg runtime libraries must be on PATH or beside the executable.
- Pascal side: Lazarus / FPC 3.2.2 or Delphi 10.4+; the client unit depends only on the bundled MIT-licensed LingoFuse Pascal binding, with no other Z-series library dependency.
- Related projects: [Shotcut](https://github.com/mltframework/shotcut), [MLT Framework](https://github.com/mltframework/mlt), [LingoFuse](https://github.com/PassByYou888/LingoFuse).

## Token / Statistics

### Technology Systems

- Service layer: C/C++ (Shotcut built-in API plus the LingoFuse C binding, `src/lf`).
- Editor core: Qt 6 / C++ (upstream Shotcut, not rewritten).
- External access: LingoFuse protocol v1, service switches `--lf-service` / `--lf-endpoint` / `--lf-app`.
- Clients and demos: Pascal (Lazarus / FPC primary path, Delphi-compatible CLI).

### Code Statistics

Only the additions written for this project are counted; upstream Shotcut sources are excluded:

- C++ service layer: 2 files, 731 lines, about 29 KB (`src/lf/lfservice.h`, `src/lf/lfservice.cpp`).
- Pascal client and demos: 6 source files, 1439 lines (489 lines client; 132 lines FPC / Delphi CLI; 818 lines Lazarus form `.pas`, `.lfm`, `.lpr`).
- Portable SDL2 compatibility layer: 1 FPC source file, about 150 lines (`portable/sdl2-lite/SDL2stub.lpr`).
- Bundled LingoFuse Pascal binding: 2 files, 3449 lines (MIT, not counted as project-written code).
- Project documentation: about 900 lines (Chinese and English READMEs, `README-PORTABLE.md`, `docs/`, `demos/` guides and `llms.txt`).
- Total repository files: 3371 (the vast majority are upstream Shotcut snapshot files).

### Hypothetical AI Regeneration Cost Estimate

- Assuming about 8 tokens per code line, roughly 2170 project-written source lines are about 17k tokens, and documentation adds about 7k tokens, for about 25k tokens before troubleshooting, verification and multi-turn context; a rough overall estimate is 40k to 60k tokens.
- At a hypothetical blended API price (2 USD per million input tokens, 8 USD per million output tokens), regenerating the same increment would cost roughly 0.1 to 0.3 USD.
- This is only a hypothetical estimate, not actual spending; the code was not necessarily generated entirely by AI; upstream Shotcut code volume is excluded.

## Demo List and Screenshots

- Lazarus / FPC form demo (primary): `demos/lazarus_demo/` connects to a live Shotcut LF service and runs info, state, add tracks, append clips, split, save and export. It supports GUI clicks and `--selftest`. The screenshot below is a real run after clicking Connect, Info and State, capturing only the demo window client area:

![Z-Shotcut-LF Lazarus form demo screenshot](docs/images/lazarus_demo.png)

- Delphi-compatible demo: `demos/cli/ZShotcutLFCLI.dpr`, same logic as the FPC CLI for smoke testing and compatibility verification; no GUI screenshot.
- FPC command-line smoke demo: `demos/cli/ZShotcutLFCLI.lpr`, add tracks, append 3 clips, split, save and export, printing JSON summaries; no GUI screenshot.

## About the Author

**Lao Zhang (QQ: 600585)**, GitHub: https://github.com/PassByYou888

Author of Pascal / Delphi / Lazarus and cross-language infrastructure, maintaining LingoFuse, Z-series base libraries and multi-language open-source projects. Z-Shotcut-LF brings Shotcut editing and MLT export into the LingoFuse service layer so programs in Pascal and other languages can use the editor as a programmable component, with the service protocol, build steps and verification results published for review and integration.

Issues, PRs and direct integration are welcome; build and verify the target platform, dependency licenses and redistribution obligations yourself before adopting it.

**2026**, maintained as needed; no product-level SLA is promised.