# Third-Party Notices

Z-Shotcut-LF is based on Shotcut and bundles or links the following third-party components. This file summarizes their roles and licenses; the authoritative license texts ship with each component.

## Shotcut

- Project: Shotcut — a free, open source, cross-platform video editor
- Source: https://github.com/mltframework/shotcut
- Baseline commit: `3f9128f12a08f4ddb86bc68c8e3fb83743ea5513`
- License: GPL-3.0-or-later (see `COPYING` and `LICENSE` in this repository)
- Copyright: Meltytech, LLC and Shotcut contributors

Z-Shotcut-LF is a modified version of Shotcut. Modifications are listed in `docs/UPSTREAM_CHANGES.md`. The project as a whole is distributed under GPL-3.0-or-later.

## LingoFuse

- Project: LingoFuse
- Source: https://github.com/PassByYou888/LingoFuse
- Files: `lf/LingoFuse.h`, `lf/LingoFuse.c`, `clients/pascal/lf/lingofuse_import.pas`, `clients/pascal/lf/lingofuse_helper.pas`
- License: MIT

## MLT Framework

- Project: MLT Multimedia Framework
- Source: https://www.mltframework.org/
- Role: media authoring framework used by Shotcut for playback, rendering and export (`melt.exe`)
- License: LGPL-2.1-or-later (some optional modules under other licenses)

## Qt

- Project: Qt
- Source: https://www.qt.io/
- Role: UI framework and multimedia modules linked by Shotcut
- License: LGPL-3.0 / GPL-3.0 depending on modules and build options

## FFmpeg

- Project: FFmpeg
- Source: https://ffmpeg.org/
- Role: codecs and format handling via MLT and audio/video export
- License: LGPL-2.1-or-later or GPL-2.0-or-later depending on build configuration

## CuteLogger

- Project: CuteLogger
- Role: logging library bundled in Shotcut's `src/` tree
- License: LGPL-2.1

## SDL2 / SDL3 (portable package)

- Project: SDL — Simple DirectMedia Layer
- Source: https://www.libsdl.org/
- Role: MLT's `libmltsdl2.dll` preview consumer and `melt.exe` command-line export; the portable package ships the MSYS2 UCRT64 `SDL2.dll` (sdl2-compat 2.32.x) plus the `SDL3.dll` it dispatches to.
- License: zlib (SDL2, SDL2-compat, SDL3)
- Portable package note: `app/SDL2.dll` and `app/SDL3.dll` are the upstream SDL2-compat/SDL3 runtimes required for the built-in editor's real video preview. The repository also contains an optional minimal ABI stub source at `portable/sdl2-lite/SDL2stub.lpr` (GPL-3.0-or-later) for headless export-only scenarios; it is not used in the default preview-capable portable package.
- Qt Quick runtime: the portable package bundles the Qt6 Quick/Qml and Quick Controls runtime DLLs together with `share/qt6/plugins/multimedia/ffmpegmediaplugin.dll` under the same Qt license terms listed above.

## Other dependencies

Shotcut also uses libraries such as frei0r, Rubber Band, zimg, fftw and others at build time. Their license notices are preserved in the upstream source tree and in the build environment. Binary redistributors are responsible for including all notices required by these components and for offering corresponding source where required by GPL/LGPL.

## Binaries and release assets

This repository contains source code and documentation; it does not store prebuilt binaries, Qt/MLT/FFmpeg libraries or codec binaries in Git. The Windows x64 portable package is published separately as a Release asset (built from this repository plus third-party runtime libraries) and includes this notice together with `LICENSE` and `COPYING`.