# CspDiscordRpcGd のビルド

[README](../README.ja-JP.md) ｜ [English](./BuildProject.en-US.md) ｜ [繁體中文](./BuildProject.zh-TW.md) ｜ 日本語

## 必要なツール

- Git, Node.js (npm, npx), Python 3.11+, SCons 4+, CMake 3.25+, Ninja
- Windows (x86-64) — Visual Studio (MSVC, Windows SDK, C++23)
- macOS (Universal) — Xcode Command Line Tools (C++23)
- Linux (x86-64、試験対応) — C++23 に対応した GCC と静的ライブラリ `libstdc++.a`、`libgcc.a`、`pkg-config`、libsystemd と X11 の開発パッケージ
- Godot 4.6。エディターの実行ファイルを `GODOT_PATH` に指定するか、`godot` に PATH を通してください。エクスポートには同じバージョンのエクスポートテンプレートが必要です。

### Nix を使った Linux 版のビルド（任意）

x86-64 の NixOS または Nix を導入した x86-64 Linux では、まず `<nixpkgs>` に `godot_4_6` が含まれていることを確認します。リポジトリのルートで以下を実行し、[shell.nix](../shell.nix) に定義されたビルド環境を読み込みます。

```sh
nix-shell
"$GODOT_PATH" --version
```

最初のコマンドでビルドツールと Linux の依存パッケージを読み込みます。シェルが起動したら、次のコマンドで Godot のバージョンが 4.6.x であることを確認します。引き続き同じシェルで、リポジトリのルートから以下のスキルのインストール、Debug ビルド、エクスポートを行ってください。

- **標準版**では、`GODOT_PATH` が指す起動スクリプトが、対応するエクスポートテンプレートへのリンクを `.godot/nix-data/godot/export_templates` に作成します。エディターの既存のテンプレートは変更しません。
- **軽量版**では、`--compact` を指定してテンプレートをビルドします。`shell.nix` の SCons ラッパーが実行時のライブラリ検索パスをテンプレートに埋め込みます。

どちらの出力も Nix ストア内のライブラリに依存します。Nix を使用しない Linux 環境に配布する場合は、対象のディストリビューション上で別途ビルドしてください。

#### `nix-shell --run` で軽量版をエクスポートする

Git サブモジュールを初期化したら、対話型の Nix シェルを開かずにリポジトリのルートから以下のコマンドを実行できます。

`unknown field compactStaticExportPreset` が表示された場合は、`skills-lock.json` に従ってプロジェクトのすべてのスキルを再インストールしてください。`--force` はこれらのスキルに加えたローカルの変更を上書きします。

```sh
nix-shell --run "npx skills install --force"
```

**バージョンの自動検出（推奨）**。Nix が提供する Godot エディターのバージョンに合わせてテンプレートをビルドします。

```sh
nix-shell --run "python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --compact --platform linux --jobs 8"
```

**Godot 4.6.2 を指定する場合**。Nix が提供するエディターが `4.6.2` の場合に限り、上のコマンドの代わりに以下を使用してください。

```sh
nix-shell --run "python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --compact --godot-version 4.6.2 --platform linux --jobs 8"
```

## godot-cpp-guide のインストール

リポジトリのルートで以下を実行します。Git でサブモジュールを初期化し、`npx skills install` で [skills-lock.json](../skills-lock.json) に記録されたスキルを復元します。

```sh
git submodule update --init --recursive
npx skills install
```

`compactStaticLink` に対応する `godot-cpp-guide` を使用してください。設定の検証で不明なフィールドが報告された場合は、新しい `godot-cpp-guide` フォルダーを `.agents/skills/` に展開してください。

以下はプロジェクト内にインストールした場合の例です。別の場所にインストールした場合はスクリプトのパスを置き換えてください。macOS と Linux では必要に応じて `python3` を使ってください。

## 設定の検証と Debug ビルド

リポジトリのルートからスキルの `build.py` を実行します。スクリプトは [godot-cpp.build.json](../godot-cpp.build.json) を読み込み、必要な godot-cpp ライブラリを SCons でビルドします。続いて CMake で GDExtension をビルドし、`bin/` にコピーします。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --validate-config
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation build --configuration Debug
```

既定では実行中の OS に対応する設定が選ばれます。ビルドに成功したら Godot で `project.godot` を開き、インポートが完了したら **F5** を押します。

Linux の初回ビルドでは Debug と Release の両方の godot-cpp ライブラリを用意します。メモリが不足する場合はビルドやエクスポートのコマンドに `--jobs 4` を追加してください。端末で起動を確認するには `godot --headless --import && godot --headless --quit-after 5` を実行します。

Linux でシステムトレイに最小化するには、X11 または XWayland と StatusNotifierItem 対応のパネルが必要です。閉じるときの動作をトレイへの最小化に設定して **×** を押すと、ウィンドウが非表示になります。トレイアイコンをクリックするか、エクスポートしたアプリをもう一度起動すると復元できます。

## リリース版のエクスポート

Debug ビルドの完了後、対象の OS で以下を実行します。Release 版の拡張をビルドし、各 OS のプリセットでアプリをエクスポートします。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation export --configuration Release
```

- Windows — `Export/Windows/x86_64/Release/`
- macOS — `Export/macOS/universal/Release/`
- Linux — `Export/Linux/x86_64/Release/`。Nix を使わない場合は、対象のディストリビューション上で公式エクスポートテンプレートを使ってビルドしてください。`CspDiscordRpcGd.x86_64` と `CspDiscordRpcGdCpp.linux.release.x86_64.so` は同じディレクトリに置いてください。

対話メニューを使うには、引数なしで `build.py` を実行します。既定は Release 版のエクスポートです。確定する前に操作と構成を選択できます。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py
```

## デスクトップ向け軽量版

`Compact` と `Compact template only` は、既定で選択したエディターの `--version` を実行し、対応する Godot 公式の安定版タグを探します。`--godot-path` でエディターを指定できます。メニューではバージョンの手入力や公式リリースのオンライン検索も可能です。`--list-godot-versions` は 4.x の安定版タグを一覧表示します。

アプリのエクスポートには同じバージョンのエディターが必要です。本プロジェクトの GDExtension は Godot 4.6 以上に対応しています。`--template-only --godot-version 4.5.1` ならエディターなしで旧版のテンプレートのみをビルドできます。タグがあってもプロジェクトやツールチェーンとの互換性は保証されません。公式ソースから利用可能な SCons オプションを確認し、必要に応じて AccessKit SDK のチェックサムを検証します。ソースとビルドキャッシュはバージョン別ですが、使用中のテンプレートと出力先は共通です。

対話モードで Release のエクスポートを選ぶと、`Standard`（既定）、`Compact`、`Compact template only` を選択できます。`--compact` の既定動作は Release のエクスポートで、`--operation clean-export` も指定できます。

```sh
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --compact --jobs 8
python .agents/skills/godot-cpp-guide/scripts/build.py --list-godot-versions
python .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --template-only --godot-version 4.7.2
```

- Windows x86_64 には MSVC と Windows SDK が必要です。実行ファイル `CspDiscordRpcGd.exe` とコンソールランチャー `CspDiscordRpcGd.console.exe` が出力されます。
- macOS では Xcode が必要です。x86_64 と arm64 をビルドし、Godot の `generate_bundle=yes` で ZIP を作成します。`lipo` で両方のアーキテクチャを確認し、DMG にエクスポートします。
- Linux x86_64 は試験対応です。C++23 対応コンパイラと [Godot の Linux ビルド依存パッケージ](https://docs.godotengine.org/en/4.6/engine_details/development/compiling/compiling_for_linuxbsd.html) が必要です。実行ファイル `CspDiscordRpcGd.x86_64` とコンソールランチャー `CspDiscordRpcGd.sh` が出力されます。実行環境には引き続き libsystemd と X11 が必要です。

`--template-only` では `Extensions/CspDiscordRpcGdCpp/Build/CompactTemplates/` にテンプレートのみを生成します。アプリの出力先は `Export/<プラットフォーム>/<アーキテクチャ>/Release-Compact/` です。`--dry-run --platform macos` でダウンロードやビルドを行わずにコマンドを確認できます。対象は `windows`、`macos`、`linux` です。

ドライランではエディターを実行せず、ネットワークにも接続しません。バージョン別のビルド引数を確認するには `--godot-version 4.7.2` を追加します。

Windows と Linux では `godot-cpp.build.json` の `platforms.<id>.compactStaticLink` が有効です。軽量版のエクスポートでは、拡張機能を `CompactTemplates/Static/` 内のテンプレートに静的リンクし、PCK を埋め込みます。実行ファイルは単独で起動できます。ターミナルで出力を確認するには、ランチャーを実行ファイルと同じフォルダーに置いて起動してください。`compactStaticLink` を `false` に戻すと、拡張機能の共有ライブラリを使用します。標準版、Debug、`--template-only` の手順は変わりません。macOS の DMG には引き続き `.app` と `.command` ランチャーが含まれます。

軽量版は OpenGL、`optimize=size_extra`（旧版では `size`）、`lto=full` を使用し、高度な文字組み、SVG、画像デコード、GDExtension を維持します。対応するバージョンでは 2D 物理とナビゲーションを無効にします。3D、GDScript、Vulkan、D3D12、Metal は含みません。メモリが不足する場合は `--jobs` を減らしてください。他の機能が必要な場合は標準版を使用してください。
