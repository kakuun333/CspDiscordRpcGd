# 建置 CspDiscordRpcGd

[README](../README.zh-TW.md) ｜ [English](./BuildProject.en-US.md) ｜ 繁體中文 ｜ [日本語](./BuildProject.ja-JP.md)

## 準備工具

- Git, Node.js (npm, npx), Python 3.11+, SCons 4+, CMake 3.25+, Ninja
- Windows (x86-64) — Visual Studio (MSVC, Windows SDK, C++23)
- macOS (Universal) — Xcode Command Line Tools (C++23)
- Linux (x86-64，實驗性支援) — 支援 C++23 的 GCC，含靜態程式庫 `libstdc++.a` 和 `libgcc.a`，另需 `pkg-config`、libsystemd 和 X11 開發套件
- Godot 4.6。請將 `GODOT_PATH` 設為編輯器執行檔的完整路徑，或讓終端機能執行 `godot`。匯出時需要安裝相同版本的匯出範本。

### 使用 Nix 建置 Linux 版（選用）

在 NixOS 或裝有 Nix 的 Linux x86-64 系統上，請先確認 `<nixpkgs>` 提供 `godot_4_6`，再於專案根目錄執行以下指令，載入 [shell.nix](../shell.nix) 定義的建置環境。

```sh
nix-shell
"$GODOT_PATH" --version
```

第一行會載入建置工具和 Linux 相依套件。進入 shell 後，執行第二行確認 Godot 版本為 4.6.x。請留在同一個 shell 的專案根目錄，依序完成下方的技能安裝、Debug 建置和匯出步驟。

- **標準版**使用 `GODOT_PATH` 指定的啟動腳本，將相符的匯出範本連結至 `.godot/nix-data/godot/export_templates`，不會更動編輯器原有的範本。
- **精簡版**使用 `--compact` 建置範本。建置時，`shell.nix` 提供的 SCons 會將執行時所需的程式庫搜尋路徑寫入範本。

兩種版本都依賴 Nix store 中的程式庫。若要發佈給未使用 Nix 的 Linux 使用者，請在目標發行版上另行建置。

#### 直接用 `nix-shell --run` 匯出精簡版

初始化 Git 子模組後，可在專案根目錄直接執行下列指令，無須先進入 `nix-shell`。

若出現 `unknown field compactStaticExportPreset`，請先依照 `skills-lock.json` 重新安裝所有專案技能。`--force` 會覆寫本機對這些技能的修改。

```sh
nix-shell --run "npx skills install --force"
```

**建議自動偵測版本**。腳本會使用 Nix 提供的 Godot 編輯器版本建置相符的範本。

```sh
nix-shell --run "python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --compact --platform linux --jobs 8"
```

**指定 Godot 4.6.2**。僅在 Nix 提供的編輯器版本恰好為 `4.6.2` 時，才改用下列指令。

```sh
nix-shell --run "python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --compact --godot-version 4.6.2 --platform linux --jobs 8"
```

## 安裝 godot-cpp-guide

在專案根目錄執行以下指令。Git 會初始化子模組，接著 `npx skills install` 會依照 [skills-lock.json](../skills-lock.json) 安裝專案使用的技能。

```sh
git submodule update --init --recursive
npx skills install
```

請使用支援 `compactStaticLink` 的 `godot-cpp-guide`。若驗證設定時出現未知欄位，請將新版 `godot-cpp-guide` 資料夾解壓至 `.agents/skills/`。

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
- Linux — `Export/Linux/x86_64/Release/`。未使用 Nix 時，請在目標發行版上使用官方匯出範本建置。請將 `CspDiscordRpcGd.x86_64` 與 `CspDiscordRpcGdCpp.linux.release.x86_64.so` 放在同一目錄。

若想透過互動式選單操作，請直接執行 `build.py`。選單預設會匯出 Release 版，確認前可更改操作和建置組態。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py
```

## 跨平台精簡版

首次使用 `Compact` 或 `Compact template only` 時，預設會執行所選編輯器的 `--version`，依結果尋找同版 Godot 官方穩定標籤。每次建置都會重新偵測。可用 `--godot-path` 指定編輯器，或在選單手動輸入版本、線上瀏覽官方清單。`--list-godot-versions` 會列出 4.x 穩定版。

完整匯出需要相同版本的編輯器，本專案的 GDExtension 最低相容版本為 4.6。使用 `--template-only --godot-version 4.5.1` 可略過編輯器，單獨建置舊版模板。標籤存在不代表專案或工具鏈支援該版本。建置時會依據官方原始碼選擇可用的 SCons 選項，並在需要時核對 AccessKit SDK 校驗碼。各版本使用獨立的原始碼與編譯快取，使用中的模板與匯出檔案則共用同一路徑。

互動模式下選擇匯出和 Release 後，可選 `Standard`（預設）、`Compact` 或 `Compact template only`。命令列的 `--compact` 預設會執行 Release 匯出，也可搭配 `--operation clean-export`。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --compact --jobs 8
python .agents/skills/godot-cpp-guide/scripts/build.py --list-godot-versions
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --template-only --godot-version 4.7.2
```

- Windows x86_64 使用 MSVC 和 Windows SDK。匯出主程式 `CspDiscordRpcGd.exe` 和終端機啟動器 `CspDiscordRpcGd.console.exe`。
- macOS 使用 Xcode 先後編譯 x86_64 和 arm64。Godot 會用 `generate_bundle=yes` 建立 ZIP，腳本再用 `lipo` 驗證兩個架構。匯出格式為 DMG。
- Linux x86_64 為實驗性支援。需要支援 C++23 的編譯器和 [Godot Linux 建置相依套件](https://docs.godotengine.org/en/4.6/engine_details/development/compiling/compiling_for_linuxbsd.html)。匯出主程式 `CspDiscordRpcGd.x86_64` 和終端機啟動器 `CspDiscordRpcGd.sh`。系統仍需安裝 libsystemd 和 X11。

`--template-only` 只編譯模板。模板位於 `Extensions/CspDiscordRpcGdCpp/Build/CompactTemplates/`。完整匯出位於 `Export/<平台>/<架構>/Release-Compact/`。可加上 `--dry-run --platform macos` 檢視其他平台的指令，不會下載或編譯。可選平台為 `windows`、`macos`、`linux`。

預演不會執行編輯器或查詢網路，請加上 `--godot-version 4.7.2` 查看指定版本的編譯參數。

Windows 和 Linux 預設在 `godot-cpp.build.json` 啟用 `platforms.<id>.compactStaticLink`。完整的精簡版匯出會將擴充功能靜態連結至 `CompactTemplates/Static/` 下的模板，並嵌入 PCK。主程式可獨立執行。若要查看終端機輸出，請將啟動器與主程式放在同一目錄，並執行啟動器。將 `compactStaticLink` 改為 `false` 即可恢復使用獨立的動態函式庫。標準版、Debug 和 `--template-only` 流程維持不變。macOS 的 DMG 仍包含 `.app` 和 `.command` 啟動器。

精簡版使用 OpenGL、`optimize=size_extra`（較舊版本使用 `size`） 和 `lto=full`，保留進階文字排版、SVG、圖片解碼與 GDExtension。支援停用 2D 物理和導航的版本會關閉這些功能。未包含 3D、GDScript、Vulkan、D3D12 或 Metal。記憶體不足時可降低 `--jobs`。需要其他引擎功能時可使用上方標準匯出流程。
