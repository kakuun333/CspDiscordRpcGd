# CspDiscordRpcGd

<p align="center">
  <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/Icon.svg">
</p>
<h3 align="center">CspDiscordRpcGd</h3>
<h4 align="center">
  適用於 CLIP STUDIO PAINT 的 Discord Rich Presence 用戶端。
</h4>
<h3 align="center">
  <a href="./README.md">English</a>｜<a href="./README.ja-JP.md">日本語</a>
</h3>

## 平台支援

| 平台 | 架構 | 狀態 |
| --- | --- | --- |
| Windows | x86-64 | 支援 |
| macOS | Universal (Apple Silicon / Intel) | 支援 |
| Linux | x86-64 | 實驗性支援 |

## 從原始碼建置

[Windows、macOS 與 Linux 建置步驟](./Docs/BuildProject.zh-TW.md)

## 功能特色

- 可搜尋現有的 CSP 作品並顯示更多資訊，包括：
  - 作品名稱
  - 總作業時間
  - 作品所使用的 CSP 版本（顯示於 Large Image Text）

- 可在「設定」中切換介面語言，不影響 Discord Rich Presence 的顯示語言。

  <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/LanguageOption.png" alt="設定中的介面語言選項">

- 介面和 Discord Rich Presence 文字均支援以下四種語言。
  - English
  - 日本語
  - 繁體中文
  - 簡體中文

- 支援選擇 Original 或 Version 5.0 圖示當作你的 Discord Rich Presence 的大圖示（顯示於 Large Image Key）
  <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/CspIconOption.png">

- 支援 Discord Rich Presence 按鈕
> [!WARNING]
> Discord 不會在當前帳號的個人資料中顯示動態的按鈕，你需要另外使用其他帳號來查看當前帳號的按鈕是否生效。

## 使用方式

1. 執行 `CspDiscordRpcGd.exe`  
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/ProgramGui.png">

2. （可選，但建議）選擇一個 CSP 作品，以便在 Discord Rich Presence 中顯示更詳細的資訊  
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/ChooseWork.png">

3. 選擇你偏好的 Rich Presence 文字語言  
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/Presence_English.png">
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/Presence_Japanese.png">
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/Presence_TraditionalChinese.png">
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/Presence_SimplifiedChinese.png">

4. 開啟 Discord Rich Presence  
   <img src="https://github.com/kakuun333/CspDiscordRpcGd/raw/assets/Images/TurnOnRichPresence.png">
