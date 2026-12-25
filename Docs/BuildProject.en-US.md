# Building CspDiscordRpcGd

[README](../README.md) ｜ English ｜ [繁體中文](./BuildProject.zh-TW.md) ｜ [日本語](./BuildProject.ja-JP.md)

## Prerequisites

- Git, Node.js (npm, npx), Python 3.11+, SCons 4+, CMake 3.25+, Ninja
- Windows (x86-64) — Visual Studio (MSVC, Windows SDK, C++23)
- macOS (Universal) — Xcode Command Line Tools (C++23)
- Godot 4.6 with matching export templates for release builds. Set `GODOT_PATH` to the editor executable or make `godot` available on PATH.

## Install godot-cpp-guide

Run these commands from the repository root. Git initializes the submodules and `npx skills install` restores the skills listed in [skills-lock.json](../skills-lock.json).

```sh
git submodule update --init --recursive
npx skills install
```

The examples use the project-local installation. If you installed the skill elsewhere, substitute its actual path. On macOS, use `python3` if needed.

## Validate the configuration and build Debug

From the repository root, run the skill’s `build.py`. It reads [godot-cpp.build.json](../godot-cpp.build.json), builds missing godot-cpp libraries with SCons, then builds the GDExtension with CMake and copies it to `bin/`.

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --validate-config
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation build --configuration Debug
```

The script selects the host platform by default. After a successful build, open `project.godot` in Godot, wait for imports to finish and press **F5**.

## Export a release

After the Debug build, run the following command on the target OS. It builds the Release extension and exports the application using the platform preset.

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation export --configuration Release
```

- Windows — `Export/Windows/x86_64/Release/`
- macOS — `Export/macOS/universal/Release/`

For the interactive menu, run `build.py` without arguments. Select the operation and configuration before confirming. The default is a Release export.

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py
```
