# CspDiscordRpcGd のビルド

[README](../README.ja-JP.md) ｜ [English](./BuildProject.en-US.md) ｜ [繁體中文](./BuildProject.zh-TW.md) ｜ 日本語

## 必要なツール

- Git, Node.js (npm, npx), Python 3.11+, SCons 4+, CMake 3.25+, Ninja
- Windows (x86-64) — Visual Studio (MSVC, Windows SDK, C++23)
- macOS (Universal) — Xcode Command Line Tools (C++23)
- Godot 4.6。エディターの実行ファイルを `GODOT_PATH` に指定するか、`godot` に PATH を通してください。エクスポートには同じバージョンのエクスポートテンプレートが必要です。

## godot-cpp-guide のインストール

リポジトリのルートで以下を実行します。Git でサブモジュールを初期化し、`npx skills install` で [skills-lock.json](../skills-lock.json) に記録されたスキルを復元します。

```sh
git submodule update --init --recursive
npx skills install
```

以下はプロジェクト内にインストールした場合の例です。別の場所にインストールした場合はスクリプトのパスを置き換えてください。macOS では必要に応じて `python3` を使ってください。

## 設定の検証と Debug ビルド

リポジトリのルートからスキルの `build.py` を実行します。スクリプトは [godot-cpp.build.json](../godot-cpp.build.json) を読み込み、必要な godot-cpp ライブラリを SCons でビルドします。続いて CMake で GDExtension をビルドし、`bin/` にコピーします。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --validate-config
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation build --configuration Debug
```

既定では実行中の OS に対応する設定が選ばれます。ビルドに成功したら Godot で `project.godot` を開き、インポートが完了したら **F5** を押します。

## リリース版のエクスポート

Debug ビルドの完了後、対象の OS で以下を実行します。Release 版の拡張をビルドし、各 OS のプリセットでアプリをエクスポートします。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation export --configuration Release
```

- Windows — `Export/Windows/x86_64/Release/`
- macOS — `Export/macOS/universal/Release/`

対話メニューを使うには、引数なしで `build.py` を実行します。既定は Release 版のエクスポートです。確定する前に操作と構成を選択できます。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py
```
