# 建置 CspDiscordRpcGd

[README](../README.zh-TW.md) ｜ [English](./BuildProject.en-US.md) ｜ 繁體中文 ｜ [日本語](./BuildProject.ja-JP.md)

## 準備工具

- Git, Node.js (npm, npx), Python 3.11+, SCons 4+, CMake 3.25+, Ninja
- Windows (x86-64) — Visual Studio (MSVC, Windows SDK, C++23)
- macOS (Universal) — Xcode Command Line Tools (C++23)
- Linux (x86-64，實驗性支援) — 支援 C++23 的 GCC，含靜態程式庫 `libstdc++.a` 和 `libgcc.a`，另需 `pkg-config`、libsystemd 和 X11 開發套件
- Godot 4.6。請將 `GODOT_PATH` 設為編輯器執行檔的完整路徑，或讓終端機能執行 `godot`。匯出時需要安裝相同版本的匯出範本。

## 安裝 godot-cpp-guide

在專案根目錄執行以下指令。Git 會初始化子模組，接著 `npx skills install` 會依照 [skills-lock.json](../skills-lock.json) 安裝專案使用的技能。

```sh
git submodule update --init --recursive
npx skills install
```

以下範例使用專案內的安裝路徑。若安裝位置不同，請替換腳本路徑。macOS 和 Linux 可依環境將 `python` 改為 `python3`。

## 驗證設定並建置 Debug 版

在專案根目錄執行技能提供的 `build.py`。腳本會讀取 [godot-cpp.build.json](../godot-cpp.build.json)，用 SCons 編譯缺少的 godot-cpp 程式庫，再用 CMake 建置 GDExtension 並複製到 `bin/`。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --validate-config
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation build --configuration Debug
```

腳本預設使用目前作業系統的平台設定。建置成功後，用 Godot 開啟 `project.godot`，等資源匯入完成後按 **F5** 執行。

Linux 首次建置會同時準備 Debug 和 Release 的 godot-cpp 靜態程式庫。若記憶體不足，可在建置或匯出指令加上 `--jobs 4`。要在終端機測試啟動，可執行 `godot --headless --import && godot --headless --quit-after 5`。

Linux 的「縮小至系統匣」需要 X11 或 XWayland，以及支援 StatusNotifierItem 的桌面面板。選擇此關閉動作後，按 **×** 可隱藏視窗，點選系統匣圖示或再次執行匯出的程式即可還原。

## 匯出正式版

完成 Debug 建置後，在目標作業系統執行以下指令。腳本會建置 Release 版擴充套件，再套用該平台的匯出預設組態來匯出應用程式。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation export --configuration Release
```

- Windows — `Export/Windows/x86_64/Release/`
- macOS — `Export/macOS/universal/Release/`
- Linux — `Export/Linux/x86_64/Release/`。請在目標 Linux 發行版上使用官方匯出範本建置。請將 `CspDiscordRpcGd.x86_64` 與 `CspDiscordRpcGdCpp.linux.release.x86_64.so` 放在同一目錄。

若想透過互動式選單操作，請直接執行 `build.py`。選單預設會匯出 Release 版，確認前可更改操作和建置組態。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py
```

## 跨平台精簡版

在目標作業系統上從儲存庫根目錄執行。首次執行會下載 Godot 官方 `4.6.2-stable` 原始碼及 [AccessKit 0.21.2 SDK](https://github.com/godotengine/godot-accesskit-c-static/releases/tag/0.21.2)。腳本檢查固定的 Git 提交、工作樹與 SDK 校驗碼，再用 SCons 編譯 Release 模板並靜態連結無障礙驅動程式。請使用 Godot 4.6.2 編輯器。腳本沿用專案的 `godot-cpp-guide` 編譯 GDExtension 並匯出，不會修改引擎原始碼或替換已安裝的標準模板。

```sh
python Extensions/CspDiscordRpcGdCpp/Scripts/build_compact.py --jobs 8
```

- Windows x86_64 使用 MSVC 和 Windows SDK。發佈時保留 EXE 和同目錄的 Release DLL。
- macOS 使用 Xcode 先後編譯 x86_64 和 arm64。Godot 會用 `generate_bundle=yes` 建立 ZIP，腳本再用 `lipo` 驗證兩個架構。匯出格式為 DMG。
- Linux x86_64 為實驗性支援。需要支援 C++23 的編譯器和 [Godot Linux 建置相依套件](https://docs.godotengine.org/en/4.6/engine_details/development/compiling/compiling_for_linuxbsd.html)。請一併發佈可執行檔和 .so。

`--template-only` 只編譯模板。模板位於 `Extensions/CspDiscordRpcGdCpp/Build/CompactTemplates/`。完整匯出位於 `Export/<平台>/<架構>/Release-Compact/`。可加上 `--dry-run --platform macos` 檢視其他平台的指令，不會下載或編譯。可選平台為 `windows`、`macos`、`linux`。

完整匯出會一併產生 Godot 主控台啟動器。Windows 的 `CspDiscordRpcGd.console.exe` 和 Linux 的 `CspDiscordRpcGd.sh` 位於主程式旁。macOS 的 `CspDiscordRpcGd.command` 位於 DMG 內，複製時請與 `.app` 放在同一目錄。執行啟動器即可在終端機查看程式輸出。

精簡版使用 OpenGL、`optimize=size_extra` 和 `lto=full`，保留進階文字排版、SVG、圖片解碼與 GDExtension。未包含 3D、物理、導航、GDScript、Vulkan、D3D12 或 Metal。記憶體不足時可降低 `--jobs`。需要其他引擎功能時可使用上方標準匯出流程。
