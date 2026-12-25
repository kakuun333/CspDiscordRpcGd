# 建置 CspDiscordRpcGd

[README](../README.zh-TW.md) ｜ [English](./BuildProject.en-US.md) ｜ 繁體中文 ｜ [日本語](./BuildProject.ja-JP.md)

## 準備工具

- Git, Node.js (npm, npx), Python 3.11+, SCons 4+, CMake 3.25+, Ninja
- Windows (x86-64) — Visual Studio (MSVC, Windows SDK, C++23)
- macOS (Universal) — Xcode Command Line Tools (C++23)
- Godot 4.6。請將 `GODOT_PATH` 設為編輯器執行檔的完整路徑，或讓終端機能執行 `godot`。匯出時需要安裝相同版本的匯出範本。

## 安裝 godot-cpp-guide

在專案根目錄執行以下指令。Git 會初始化子模組，接著 `npx skills install` 會依照 [skills-lock.json](../skills-lock.json) 安裝專案使用的技能。

```sh
git submodule update --init --recursive
npx skills install
```

以下範例使用專案內的安裝路徑。若安裝位置不同，請替換腳本路徑。macOS 可依環境將 `python` 改為 `python3`。

## 驗證設定並建置 Debug 版

在專案根目錄執行技能提供的 `build.py`。腳本會讀取 [godot-cpp.build.json](../godot-cpp.build.json)，用 SCons 編譯缺少的 godot-cpp 程式庫，再用 CMake 建置 GDExtension 並複製到 `bin/`。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --validate-config
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation build --configuration Debug
```

腳本預設使用目前作業系統的平台設定。建置成功後，用 Godot 開啟 `project.godot`，等資源匯入完成後按 **F5** 執行。

## 匯出正式版

完成 Debug 建置後，在目標作業系統執行以下指令。腳本會建置 Release 版擴充套件，再套用該平台的匯出預設組態來匯出應用程式。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation export --configuration Release
```

- Windows — `Export/Windows/x86_64/Release/`
- macOS — `Export/macOS/universal/Release/`

若想透過互動式選單操作，請直接執行 `build.py`。選單預設會匯出 Release 版，確認前可更改操作和建置組態。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py
```
