# Building CspDiscordRpcGd

[README](../README.md) ｜ English ｜ [繁體中文](./BuildProject.zh-TW.md) ｜ [日本語](./BuildProject.ja-JP.md)

## Prerequisites

- Git, Node.js (npm, npx), Python 3.11+, SCons 4+, CMake 3.25+, Ninja
- Windows (x86-64) — Visual Studio (MSVC, Windows SDK, C++23)
- macOS (Universal) — Xcode Command Line Tools (C++23)
- Linux (x86-64, experimental) — GCC with C++23 support, static `libstdc++.a` and `libgcc.a`, `pkg-config`, and development packages for libsystemd and X11
- Godot 4.6 with matching export templates for release builds. Set `GODOT_PATH` to the editor executable or make `godot` available on PATH.

### Build for Linux with Nix (optional)

On x86-64 Linux with Nix installed, including NixOS, make sure `<nixpkgs>` provides `godot_4_6`. Run the following commands from the repository root to load the build environment defined in [shell.nix](../shell.nix).

```sh
nix-shell
"$GODOT_PATH" --version
```

The first command loads the build tools and Linux dependencies. Once the shell opens, run the second command to check that Godot reports 4.6.x. Stay in the repository root in this shell for the skill installation, Debug build and export steps below.

- **Standard** exports use the wrapper set by `GODOT_PATH`. It links the matching export templates at `.godot/nix-data/godot/export_templates` and leaves your editor’s templates unchanged.
- **Compact** exports build a template with `--compact`. The SCons wrapper in `shell.nix` embeds the runtime library search paths in the template.

Both exports depend on libraries in the Nix store. For Linux systems without Nix, build separately on the target distribution.

#### Export Compact with `nix-shell --run`

After initializing the Git submodules, run these commands from the repository root without opening an interactive Nix shell.

If you see `unknown field compactStaticExportPreset`, reinstall all project skills from `skills-lock.json`. The `--force` flag overwrites local changes to these skills.

```sh
nix-shell --run "npx skills install --force"
```

**Automatic version detection (recommended)**. The script builds a template matching the Godot editor provided by Nix.

```sh
nix-shell --run "python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --compact --platform linux --jobs 8"
```

**Godot 4.6.2 only**. Use this command in place of the one above only if Nix provides exactly `4.6.2`.

```sh
nix-shell --run "python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --compact --godot-version 4.6.2 --platform linux --jobs 8"
```

## Install godot-cpp-guide

Run these commands from the repository root. Git initializes the submodules and `npx skills install` restores the skills listed in [skills-lock.json](../skills-lock.json).

```sh
git submodule update --init --recursive
npx skills install
```

Use a version of `godot-cpp-guide` that recognizes `compactStaticLink`. If configuration validation reports an unknown field, extract the updated `godot-cpp-guide` folder into `.agents/skills/`.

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
- Linux — `Export/Linux/x86_64/Release/`. When building without Nix, use the official export templates on the target distribution. Keep `CspDiscordRpcGd.x86_64` and `CspDiscordRpcGdCpp.linux.release.x86_64.so` together.

For the interactive menu, run `build.py` without arguments. Select the operation and configuration before confirming. The default is a Release export.

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py
```

## Compact desktop releases

`Compact` and `Compact template only` default to running the selected editor with `--version` and resolving its exact stable Godot tag. Set `--godot-path` to choose the editor, enter a version manually, or browse official releases in the menu. `--list-godot-versions` lists stable 4.x tags online.

Full exports require the matching editor and this project’s GDExtension requires Godot 4.6 or newer. `--template-only --godot-version 4.5.1` builds an older template without invoking an editor. A listed tag does not guarantee project or toolchain compatibility. The runner checks the selected source for supported SCons options and verifies the AccessKit SDK checksum when required. Source and object caches are version-specific. The active template and export paths are shared.

For an interactive Release export, choose `Standard` (default), `Compact` or `Compact template only`. The `--compact` flag defaults to a Release export and also supports `--operation clean-export`.

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --compact --jobs 8
python .agents/skills/godot-cpp-guide/scripts/build.py --list-godot-versions
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --template-only --godot-version 4.7.2
```

- Windows x86_64 requires MSVC and the Windows SDK. Ship `CspDiscordRpcGd.exe` with the `CspDiscordRpcGd.console.exe` terminal launcher.
- macOS requires Xcode. Godot builds x86_64 and arm64, packages both with `generate_bundle=yes` and the script verifies both slices with `lipo`. The export is a DMG.
- Linux x86_64 is experimental. Install a C++23 compiler and the [Godot Linux build dependencies](https://docs.godotengine.org/en/4.6/engine_details/development/compiling/compiling_for_linuxbsd.html). Ship `CspDiscordRpcGd.x86_64` with the `CspDiscordRpcGd.sh` terminal launcher. The system still needs libsystemd and X11.

Use `--template-only` for templates in `Extensions/CspDiscordRpcGdCpp/Build/CompactTemplates/`. Full exports go to `Export/<platform>/<architecture>/Release-Compact/`. Use `--dry-run --platform macos` to inspect another target without downloading or building. Targets are `windows`, `macos` and `linux`.

Dry runs do not probe the editor or use the network. Add `--godot-version 4.7.2` to preview version-specific compiler options.

Windows and Linux enable `platforms.<id>.compactStaticLink` in `godot-cpp.build.json`. A full Compact export links the extension into a template under `CompactTemplates/Static/` and embeds the PCK. The main executable runs on its own. Keep the launcher beside it to view terminal output. Set `compactStaticLink` to `false` to use a separate extension library. Standard exports, Debug builds and `--template-only` are unchanged. The macOS DMG still includes the `.app` and its `.command` launcher.

The compact build uses OpenGL, `optimize=size_extra` (`size` on older releases) and `lto=full`. It retains advanced text shaping, SVG, image decoding and GDExtension. It disables 2D physics and navigation when supported and omits 3D, GDScript, Vulkan, D3D12 and Metal. Lower `--jobs` if memory is limited. Use the standard export above for additional engine features.
