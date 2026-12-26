# Building CspDiscordRpcGd

[README](../README.md) ｜ English ｜ [繁體中文](./BuildProject.zh-TW.md) ｜ [日本語](./BuildProject.ja-JP.md)

## Prerequisites

- Git, Node.js (npm, npx), Python 3.11+, SCons 4+, CMake 3.25+, Ninja
- Windows (x86-64) — Visual Studio (MSVC, Windows SDK, C++23)
- macOS (Universal) — Xcode Command Line Tools (C++23)
- Linux (x86-64, experimental) — GCC with C++23 support, static `libstdc++.a` and `libgcc.a`, `pkg-config`, and development packages for libsystemd and X11
- Godot 4.6 with matching export templates for release builds. Set `GODOT_PATH` to the editor executable or make `godot` available on PATH.

## Install godot-cpp-guide

Run these commands from the repository root. Git initializes the submodules and `npx skills install` restores the skills listed in [skills-lock.json](../skills-lock.json).

```sh
git submodule update --init --recursive
npx skills install
```

The examples use the project-local installation. If you installed the skill elsewhere, substitute its actual path. On macOS and Linux, use `python3` if needed.

## Validate the configuration and build Debug

From the repository root, run the skill’s `build.py`. It reads [godot-cpp.build.json](../godot-cpp.build.json), builds missing godot-cpp libraries with SCons, then builds the GDExtension with CMake and copies it to `bin/`.

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --validate-config
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation build --configuration Debug
```

The script selects the host platform by default. After a successful build, open `project.godot` in Godot, wait for imports to finish and press **F5**.

The first Linux build prepares both Debug and Release godot-cpp libraries. Add `--jobs 4` to the build or export command if memory is limited. To test startup from the terminal, run `godot --headless --import && godot --headless --quit-after 5`.

On Linux, **Minimize to System Tray** requires X11 or XWayland and a desktop panel that supports StatusNotifierItem. With this close action selected, press **×** to hide the window. Click the tray icon or launch the exported application again to restore it.

## Export a release

After the Debug build, run the following command on the target OS. It builds the Release extension and exports the application using the platform preset.

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation export --configuration Release
```

- Windows — `Export/Windows/x86_64/Release/`
- macOS — `Export/macOS/universal/Release/`
- Linux — `Export/Linux/x86_64/Release/`. Build on the target Linux distribution with the official export templates. Keep `CspDiscordRpcGd.x86_64` and `CspDiscordRpcGdCpp.linux.release.x86_64.so` together.

For the interactive menu, run `build.py` without arguments. Select the operation and configuration before confirming. The default is a Release export.

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py
```

## Compact desktop releases

Run from the repository root on the target OS with the Godot 4.6.2 editor. The first run downloads the official `4.6.2-stable` sources and the [AccessKit 0.21.2 SDK](https://github.com/godotengine/godot-accesskit-c-static/releases/tag/0.21.2). The build verifies the SDK checksum and links the accessibility driver statically. The script verifies the pinned commit and clean checkout, compiles the release template with SCons and calls the existing godot-cpp-guide exporter. Engine sources and installed stock templates stay unchanged.

```sh
python Extensions/CspDiscordRpcGdCpp/Scripts/build_compact.py --jobs 8
```

- Windows x86_64 requires MSVC and the Windows SDK. Ship the EXE and release DLL together.
- macOS requires Xcode. Godot builds x86_64 and arm64, packages both with `generate_bundle=yes` and the script verifies both slices with `lipo`. The export is a DMG.
- Linux x86_64 is experimental. Install a C++23 compiler and the [Godot Linux build dependencies](https://docs.godotengine.org/en/4.6/engine_details/development/compiling/compiling_for_linuxbsd.html). Ship the executable and .so together.

Use `--template-only` for templates in `Extensions/CspDiscordRpcGdCpp/Build/CompactTemplates/`. Full exports go to `Export/<platform>/<architecture>/Release-Compact/`. Use `--dry-run --platform macos` to inspect another target without downloading or building. Targets are `windows`, `macos` and `linux`.

A full export includes a Godot console launcher. Windows places `CspDiscordRpcGd.console.exe` and Linux places `CspDiscordRpcGd.sh` beside the executable. On macOS, the DMG contains `CspDiscordRpcGd.command`. Keep it next to the `.app` when copying it. Run the launcher to see application output in a terminal.

The compact build uses OpenGL, `optimize=size_extra` and `lto=full`. It retains advanced text shaping, SVG, image decoding and GDExtension. It omits 3D, physics, navigation, GDScript, Vulkan, D3D12 and Metal. Lower `--jobs` if memory is limited. Use the standard export above for additional engine features.
