# CspDiscordRpcGd

<p align="center">
  <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/Icon.svg">
</p>
<h3 align="center">CspDiscordRpcGd</h3>
<h4 align="center">
  CLIP STUDIO PAINT 用の Discord Rich Presence クライアントです。
</h4>
<h3 align="center">
  <a href="./README.zh-TW.md">繁體中文</a>｜<a href="./README.md">English</a>
</h3>

## 対応プラットフォーム

| プラットフォーム | アーキテクチャ | 対応状況 |
| --- | --- | --- |
| Windows | x86-64 | 対応 |
| macOS | Universal (Apple Silicon / Intel) | 対応 |
| Linux | x86-64 | 試験対応 |

## ソースからのビルド

[Windows、macOS、Linux のビルド手順](./Docs/BuildProject.ja-JP.md)

## 特徴

- 既存のクリスタ作品を検索し、以下の追加情報を表示できます：
  - 作品名
  - 総作業時間
  - 作品で使用されたクリスタのバージョン（Large Image Textとして表示）

- 「設定」でアプリの表示言語を切り替えられます。Discord Rich Presence の表示言語は変わりません。

  <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/LanguageOption.gif" alt="設定画面の表示言語の選択肢">

- アプリの画面と Discord Rich Presence のテキストは、どちらも次の4言語に対応しています。
  - English
  - 日本語
  - 繁体中国語
  - 簡体中国語

- Discord Rich Presence に表示するクリスタのメインアイコンを、Original と Version 5.0 から選択できます（Large Image Keyとして表示）
  <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/CspIconOption.png">

- Discord Rich Presence のボタンに対応
> [!WARNING]
> Discord Rich Presence のボタンは、自分のアカウントからは表示されない場合があります。  
> 別のアカウントでログインして、元のアカウントのアクティビティにボタンが表示されているか確認してみてください。

## 使い方

1. `CspDiscordRpcGd.exe` を実行します  
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/ProgramGui.png">

2. （任意ですが推奨）CSP 作品を選択すると、Discord Rich Presence により詳細な情報を表示できます  
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/ChooseWork.png">

3. Rich Presence に表示するテキストの言語を選択します  
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/Presence_English.png">
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/Presence_Japanese.png">
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/Presence_TraditionalChinese.png">
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/Presence_SimplifiedChinese.png">

4. Discord Rich Presence を有効にします  
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/TurnOnRichPresence.png">
