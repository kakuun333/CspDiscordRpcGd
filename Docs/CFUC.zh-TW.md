# CFUC 原生 UI 維護與驗證紀錄

以儲存庫根目錄的 [cfuc-ui-project.yaml](../cfuc-ui-project.yaml) 解析專案資源。以下擴充套件相對路徑均以 `Extensions/CspDiscordRpcGdCpp/` 為起點。使用專案安裝的 [CrossFrameworkUiComponents](https://github.com/kakuun333/CrossFrameworkUiComponents) 與 DSL 1.3.0。實測環境為 Windows x86_64、Godot 4.6.2 stable、godot-cpp 4.6.0 stable API（`973a98f9b877327a5f51abe58e035bf7eeabf3e4`）。`bin/CspDiscordRpcGdCpp.gdextension` 的最低版本由 4.1 調為 4.6，與專案和編譯用 API 一致。

## 標準元件

規格位於 `.agents/skills/cross-framework-ui-components/assets/components/`。原生檔案位於 `Source/Ui/Components/Standard/`。表中包含標準規格的子元件與原生組裝額外使用的元件。

| 規格路徑 | C++ 類別 | 標頭 | 實作 | 用途及組合 |
|---|---|---|---|---|
| [actions/button/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/actions/button/component.yaml) | `CfucButton` | [CfucButton.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucButton.h) | [CfucButton.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucButton.cpp) | Update、Browse、取消、確認及提示動作 |
| [actions/icon-button/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/actions/icon-button/component.yaml) | `CfucIconButton` | [CfucIconButton.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucIconButton.h) | [CfucIconButton.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucIconButton.cpp) | 標題列、屬性群組及導覽列按鈕 |
| [actions/vertical-menu/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/actions/vertical-menu/component.yaml) | `CfucVerticalMenu` | [CfucVerticalMenu.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucVerticalMenu.h) | [CfucVerticalMenu.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucVerticalMenu.cpp) | 下拉選項，重用 ScrollView |
| [communication/badge/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/communication/badge/component.yaml) | `CfucBadge` | [CfucBadge.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucBadge.h) | [CfucBadge.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucBadge.cpp) | NavigationRail 的可選徽章 |
| [communication/tooltip/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/communication/tooltip/component.yaml) | `CfucTooltip` | [CfucTooltip.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucTooltip.h) | [CfucTooltip.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucTooltip.cpp) | 滑鼠與鍵盤焦點提示，rich 動作重用 Button |
| [inputs/exposed-dropdown-menu/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/inputs/exposed-dropdown-menu/component.yaml) | `CfucExposedDropdownMenu` | [CfucExposedDropdownMenu.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucExposedDropdownMenu.h) | [CfucExposedDropdownMenu.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucExposedDropdownMenu.cpp) | CSP 圖示及語言選單，組合 TextField、VerticalMenu |
| [inputs/radio-button/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/inputs/radio-button/component.yaml) | `CfucRadioButton` | [CfucRadioButton.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucRadioButton.h) | [CfucRadioButton.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucRadioButton.cpp) | 關閉應用程式與縮到系統匣的互斥選項 |
| [inputs/switch/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/inputs/switch/component.yaml) | `CfucSwitch` | [CfucSwitch.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucSwitch.h) | [CfucSwitch.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucSwitch.cpp) | Discord Rich Presence 啟用狀態 |
| [inputs/text-field/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/inputs/text-field/component.yaml) | `CfucTextField` | [CfucTextField.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucTextField.h) | [CfucTextField.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucTextField.cpp) | 路徑、搜尋、屬性欄位和下拉選單輸入框 |
| [layout/grid-view/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/layout/grid-view/component.yaml) | `CfucGridView` | [CfucGridView.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucGridView.h) | [CfucGridView.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucGridView.cpp) | 作品選取與虛擬化，重用 ScrollView 和 item 插槽 |
| [layout/scroll-view/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/layout/scroll-view/component.yaml) | `CfucScrollView` | [CfucScrollView.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucScrollView.h) | [CfucScrollView.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucScrollView.cpp) | 頁面、導覽、選單與作品區，兩軸共用 Scrollbar |
| [layout/scrollbar/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/layout/scrollbar/component.yaml) | `CfucScrollbar` | [CfucScrollbar.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucScrollbar.h) | [CfucScrollbar.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucScrollbar.cpp) | 捲軸位置、拖曳及鍵盤操作 |
| [media/image/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/media/image/component.yaml) | `CfucImage` | [CfucImage.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucImage.h) | [CfucImage.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucImage.cpp) | 作品縮圖與無圖片替代圖 |
| [navigation/navigation-rail/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/navigation/navigation-rail/component.yaml) | `CfucNavigationRail` | [CfucNavigationRail.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucNavigationRail.h) | [CfucNavigationRail.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucNavigationRail.cpp) | 取代 NavigationView 及 NavigationViewItem，重用 IconButton、Badge、ScrollView |
| [communication/dialog/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/communication/dialog/component.yaml) | `CfucDialog` | [CfucDialog.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucDialog.h) | [CfucDialog.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucDialog.cpp) | 固定置中的作品選擇對話框、遮罩與動作，重用 Button、IconButton 和 ScrollView |
| [navigation/search/component.yaml](../.agents/skills/cross-framework-ui-components/assets/components/navigation/search/component.yaml) | `CfucSearch` | [CfucSearch.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucSearch.h) | [CfucSearch.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Standard/CfucSearch.cpp) | 作品名稱搜尋、建議與鍵盤選取，重用 IconButton 和 ScrollView |

## 專案元件

規格位於 [Ui/Components](../Extensions/CspDiscordRpcGdCpp/Ui/Components/registry.yaml)，原生檔案位於 `Source/Ui/Components/Project/`。

| 規格路徑 | C++ 類別 | 標頭 | 實作 | 用途及組合 |
|---|---|---|---|---|
| [layout/csp-workspace/component.yaml](../Extensions/CspDiscordRpcGdCpp/Ui/Components/layout/csp-workspace/component.yaml) | `CspWorkspace` | [CspWorkspace.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspWorkspace.h) | [CspWorkspace.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspWorkspace.cpp) | 組合 CspTitleBar、NavigationRail、ScrollView、CspStatusBar 和 Tooltip，容納頁面與提示浮層 |
| [layout/csp-title-bar/component.yaml](../Extensions/CspDiscordRpcGdCpp/Ui/Components/layout/csp-title-bar/component.yaml) | `CspTitleBar` | [CspTitleBar.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspTitleBar.h) | [CspTitleBar.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspTitleBar.cpp) | 保留品牌圖示及視窗操作順序，組合三個 IconButton |
| [layout/csp-status-bar/component.yaml](../Extensions/CspDiscordRpcGdCpp/Ui/Components/layout/csp-status-bar/component.yaml) | `CspStatusBar` | [CspStatusBar.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspStatusBar.h) | [CspStatusBar.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspStatusBar.cpp) | 持續呈現應用狀態訊息及三種語意色 |
| [layout/csp-home/component.yaml](../Extensions/CspDiscordRpcGdCpp/Ui/Components/layout/csp-home/component.yaml) | `CspHome` | [CspHome.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspHome.h) | [CspHome.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspHome.cpp) | 組合 Switch、Button、ExposedDropdownMenu，提供 groups 插槽 |
| [layout/csp-property-group/component.yaml](../Extensions/CspDiscordRpcGdCpp/Ui/Components/layout/csp-property-group/component.yaml) | `CspPropertyGroup` | [CspPropertyGroup.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspPropertyGroup.h) | [CspPropertyGroup.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspPropertyGroup.cpp) | 組合展開用 IconButton、兩個 TextField 及選用的警告 IconButton，供 Small Image、Button 1 和 Button 2 分別實例化 |
| [layout/csp-settings/component.yaml](../Extensions/CspDiscordRpcGdCpp/Ui/Components/layout/csp-settings/component.yaml) | `CspSettings` | [CspSettings.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspSettings.h) | [CspSettings.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspSettings.cpp) | 組合介面語言 ExposedDropdownMenu、路徑 TextField 與兩個 RadioButton，處理鍵盤方向鍵切換 |
| [layout/csp-work-dialog/component.yaml](../Extensions/CspDiscordRpcGdCpp/Ui/Components/layout/csp-work-dialog/component.yaml) | `CspWorkDialog` | [CspWorkDialog.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspWorkDialog.h) | [CspWorkDialog.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspWorkDialog.cpp) | 組合 Dialog 與 CspWorkPicker，控制作品選擇器的尺寸和進場動畫 |
| [layout/csp-work-picker/component.yaml](../Extensions/CspDiscordRpcGdCpp/Ui/Components/layout/csp-work-picker/component.yaml) | `CspWorkPicker` | [CspWorkPicker.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspWorkPicker.h) | [CspWorkPicker.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspWorkPicker.cpp) | 組合 Search、GridView 與空清單提示。確認和取消由外層 Dialog 提供 |
| [layout/csp-work-tile/component.yaml](../Extensions/CspDiscordRpcGdCpp/Ui/Components/layout/csp-work-tile/component.yaml) | `CspWorkTile` | [CspWorkTile.h](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspWorkTile.h) | [CspWorkTile.cpp](../Extensions/CspDiscordRpcGdCpp/Source/Ui/Components/Project/CspWorkTile.cpp) | 透過 Image 和作品名稱呈現 GridView 的 item 插槽，選取與焦點由 GridView 管理 |

## 原生整合與清理

- `Scripts/cfuc_sync.py` 在開發時呼叫 CFUC 的解析工具。修改 YAML 後執行一次不帶 `--check` 的同步，將 `Source/Ui/Generated/` 下每個類別的 `.inc`、`CyanDark.h`、`Icons.inc` 和標準 SVG 一起納入版本管理。C++ 程式碼負責排版、輸入、動畫和生命週期，修改這些行為時也要檢查手寫部分。應用程式執行時不依賴 Python、Skill 或 YAML 解析器。專案建置腳本本身仍使用 Python。
- `Source/RegisterTypes.cpp` 註冊 25 個原生類別。各類別在 `_bind_methods()` 呼叫 `BindContract()`。為避開 Godot 屬性名稱，IconButton 的 `size` 映射至 `icon_size`，Scrollbar 的 `position` 映射至 `scroll_position`，CspSettings 的 `path` 映射至 `root_path`。繼承 BaseButton 的控制項使用原生 `disabled`。
- `Source/CspDiscordRpcGdCppMainControl.{h,cpp}` 擁有頁面、設定、RPC 和視窗狀態，將接受的值回寫給受控元件。`Source/CspDiscordRpcGdCppWorkBrowser.{h,cpp}` 透過 CspWorkDialog 將 CspWorkPicker 放進 CfucDialog 的 content 插槽，負責作品篩選、選取與 `work_chosen`。作品由 CspWorkPicker 注入 CspWorkTile。三組屬性共用類別，各有獨立資料。
- 已移除 `Source/CspDiscordRpcGdCpp{NavigationView,NavigationViewItem,WorkItem}.{h,cpp}`、原頁面中重複的控制項組裝與樣式，以及 `Resources/Icons/{Close,Expand,Home,Maximize,Menu,Minimize,Restore,Settings}.svg`。保留品牌圖示、CSP PNG、Warning 和 Collapse。
- `CMakeLists.txt`、`CMake/EmbeddedSvgResources.cmake` 將原生元件與資源編入擴充套件。`Resources/Icons/Standard/` 收錄 17 個標準 SVG，透過 `@/icons/` 對照。專案資源使用 `@project/`。共用樣式、圖示及動態效果由 `Source/Ui/Styling/Ui.{h,cpp}` 管理。`Source/Platform/MacOsWindowUtils.{h,mm}` 加入系統減少動態效果查詢。

### 受控開關使用方式

在已進入場景樹的控制項內建立實例。此例假設宿主類別為 `SettingsHost`，其成員 `Presence` 為 `CfucSwitch*`。回呼接受請求時才寫回狀態，拒絕時保留原值。

```cpp
void SettingsHost::_ready()
{
    Presence = Ui::Add<CfucSwitch>(this, "Presence");
    Presence->SetChecked(false);
    Presence->connect("checked_changed", callable_mp(this, &SettingsHost::OnRequested));
}

void SettingsHost::OnRequested(bool Next)
{
    Presence->SetChecked(Next);
}
```

## Cyan Dark

預設主題為 [Ui/Themes/cyan-dark.yaml](../Extensions/CspDiscordRpcGdCpp/Ui/Themes/cyan-dark.yaml)，專案規格均引用 `@project/themes/cyan-dark.yaml`。樣式由 `Ui/Styles/stylesheet.yaml`、`Ui/Styles/tokens.yaml` 及標準 stylesheet 共用。

| 用途 | 色碼與使用方式 |
|---|---|
| 主操作與焦點 | `accent` 解析為主色 `#80B6EF`，主色上的文字為 `#092E50` |
| 互動 | Hover `#A0CBF8`、Pressed `#609AD6`。依元件規格使用狀態色層，停用按鈕文字採用 38% 不透明度 |
| 背景與層次 | `#202731`，容器由低至高為 `#191F28`、`#252D38`、`#2A333F`、`#323D4A`、`#394553` |
| 選取與回饋 | secondary `#ADC8E3`、選取容器 `#365371`、tertiary `#89D2C5`、錯誤 `#FFB4AB` |
| 文字與輪廓 | 主次文字 `#E4EDF7`、`#B3C4D7`，輸入框與較淡分隔線 `#8FA3BA`、`#536476` |
| 專案擴充 | 警告 `#E4C285`、遮罩 `#080F1985`，間距 12／8、邊框 1、狀態列圓角 6 |

依 [Material 3 色彩角色](https://m3.material.io/styles/color/roles) 區分背景與容器。`CspWorkspace` 的主內容區使用 `color_surface`，導覽列與頁面外框透過 `app_shell` 和標題列共用 `color_surface_container`。標準 NavigationRail 未套用專案樣式時仍使用 `color_surface`。CFUC 預覽顯示標準元件的內層底色，原生測試另以畫面取色檢查展開與收合邊界。

首頁和設定頁共用 `CspWorkspace` 的 `app_page_panel`。圓角半徑為 20 px，頁面頂部與底部內距分別為 16 px、12 px。狀態列固定在圓角容器下方 8 px，和頁面左右對齊。整欄右側和底部邊距各 16 px。原生 PanelContainer 使用 StyleBoxFlat，保持捲動區在圓角內側。圖形測試比對首頁、收合導覽列的設定頁和窄視窗捲至底部時的四角像素與邊界。

捲軸沿用 CFUC 的可見軌道，主頁與設定頁為右側捲軸保留 24 px 操作空間。滑鼠在滑塊或軌道上時，沿該捲軸方向捲動。每一格滾輪移動可視區的八分之一，依 Godot 傳入的滾輪係數調整。測試涵蓋連續輸入、水平捲動、停用、作品格及單次事件回報。

按鈕 1 和按鈕 2 的警告沿用 `Warning.svg`、`app_warning` 和標準 `IconButton`。懸停會顯示提示，點擊或按空白鍵會觸發一次 `warning_requested`，由 `CspWorkspace` 的共用 Tooltip 顯示說明。再次啟動、按 Esc 或點擊外部可關閉，不會改變群組的展開狀態。

導覽列採標準展開寬度 220、收合寬度 96 和 400 ms 過渡。原先展開寬度為 180。屬性群組保留立即展開與收合。

## 介面語言、垂直同步與作品選擇

- 使用 `TranslationServer` 和 [Resources/Translations](../Resources/Translations) 中的 `zh_TW.po`、`zh_CN.po`、`ja.po`，英文使用原始字串。首次啟動和無有效偏好時採用英文。設定頁的 `InterfaceLocale` 只影響介面，首頁的 `RichPresenceTextLanguage` 只影響 Discord 動態。
- 目前安裝的標準 Dialog 宣告 `animations: []`。專案 `CspWorkDialog` 在開啟時以 200 ms 的 `ease_out` 淡入，並以 320 ms 的 `expressive_spatial` 將面板從 92% 放大到原尺寸。遮罩保持全視窗大小，焦點立即移入對話框。關閉時立即隱藏，減少動態效果模式跳過進場。時間、曲線和起訖值由 `Scripts/cfuc_sync.py` 從 YAML 解析。
- 首頁屬性群組與設定頁的文字欄採 `filled`，使用 `color_surface_container_highest`（`#394553`），比 `color_surface`（`#202731`）明亮。下拉選單未公開欄位樣式屬性，專案透過 `app_dropdown_field_variant` 設定原生 TextField 實例。標籤在左側的欄位採垂直置中。圖形測試檢查底色、焦點底線、進場中間值和結束狀態。
- 作品選擇使用置中的 basic Dialog。對話框預設佔主視窗寬度 80%、高度 86%，以 420 × 440 為偏好下限，空間不足時優先保留每邊 24 px。GridView 依 168 px 最小欄寬和 16 px 間距自動調整欄數。搜尋欄和建議清單使用主題背景色 `#202731`，對話框使用 `#323D4A`。Search 可用方向鍵、Enter 或滑鼠選取建議。Escape 先收起建議，再按一次取消選擇。作品名稱搜尋保留大小寫與日文平假名、片假名正規化。
- 專案與主視窗均指定啟用 VSync。保留低處理器模式，將每輪最短間隔改為 4 ms。圖形測試讀回 `VSYNC_ENABLED`，閒置 30 週期重繪 0 次。這項檢查無法測出實體螢幕是否仍有撕裂。
- 重新產生並驗證 registry、9 個專案規格與完整 25 個原生元件對照。執行 Settings、PropertyGroup、WorkPicker、Search、WorkDialog 和 Dialog 預覽。Windows Debug 圖形模式 132 項、降低動態效果 115 項、一般無視窗模式 118 項，皆為 0 失敗。下方指令可重跑。測試會使用暫存設定並建立 16 個測試檔，作品搜尋仍包含系統的 CELSYS 目錄。

### 介面字型

[專案主題](../Resources/Fonts/UiTheme.tres)使用 [Noto Sans CJK Medium 字型子集](../Resources/Fonts/NotoSansCJK-UI.res)，保留繁中、簡中和日文的地區字形。作品名稱和輸入內容若有子集以外的字元，會優先使用已安裝的 Noto Sans CJK，並保留系統後備字型。各匯出預設都會打包 [SIL Open Font License](../Resources/Fonts/OFL.txt)。

新增翻譯或選單文字後，若 UI 測試回報缺字，請從專案根目錄重新產生字型。需要 Godot 4.6、HarfBuzz 的 `hb-subset` 和 [Noto CJK Sans2.004](https://github.com/notofonts/noto-cjk/tree/Sans2.004) 的 `Sans/Variable/OTC/NotoSansCJK-VF.otf.ttc`。一般建置直接使用已產生的資源。

```sh
godot --headless --script Extensions/CspDiscordRpcGdCpp/Scripts/subset_ui_font.gd -- /path/to/NotoSansCJK-VF.otf.ttc
```

在專案的 `nix-shell` 內建置 Linux Compact 時，SCons 包裝腳本會將同一份 Godot 原始碼中的 `icudt_godot.dat` 放在範本旁。匯出時 Godot 會把這份斷詞資料打包到執行檔裡。

## Tooltip、導覽動畫與效能修正

Tooltip 的文字標籤關閉單行裁切，先依寬度計算換行，再以容器最小尺寸調整背景。NavigationRail 依每個目的地的受控選取狀態，使用 400 ms spatial spring 從中心縮放指示器，同步改變填色透明度和前景色。按壓波紋裁切在膠囊內，持續 320 ms。展開比例為 p 時，標籤透明度採用 (2p − 1)²。ScrollView 在尺寸、捲動位置和可見性改變時更新，平滑捲動期間持續取樣。

專案使用 GL Compatibility 和 Godot 低處理器使用模式。使用下方三條原生測試指令重跑，圖形模式 56 項、降低動態效果 51 項、一般無視窗模式 53 項，皆為 0 失敗。圖形測試的 30 個閒置處理週期中實際重繪 0 次。新增檢查涵蓋單行文字字形、背景高度、多行警告、導覽選取中間影格、標籤淡化、波紋回收和減少動態效果。

## 初次重構驗證指令及結果

下列 PowerShell 指令按工作目錄整理。以 `$Spec` 代表上表各列的絕對 YAML 路徑，範例先指定首頁。專案驗證全程使用根目錄作為 Project Context。

```powershell
$Root = 'E:/Programming/Projects/CspDiscordRpcGd'
$Ext = "$Root/Extensions/CspDiscordRpcGdCpp"
$Theme = "$Ext/Ui/Themes/cyan-dark.yaml"
$Spec = "$Ext/Ui/Components/layout/csp-home/component.yaml"
$Godot = 'E:/Programming/Godot/Engine/Godot_v4.6.2-stable_win64_console.exe'

Set-Location "$Root/.agents/skills/cross-framework-ui-components"
rtk proxy python3.14 -X utf8 scripts/generate_registry.py --project $Root
rtk proxy python3.14 -X utf8 scripts/generate_registry.py --check --project $Root
rtk proxy python3.14 -X utf8 scripts/validate_library.py --project $Root
rtk proxy python3.14 -X utf8 scripts/validate_spec.py $Spec --project $Root
rtk proxy python3.14 -X utf8 scripts/validate_spec.py $Spec --project $Root --resolve --theme $Theme
rtk proxy python3.14 -u -X utf8 scripts/preview.py $Spec --project $Root --theme $Theme --no-open

Set-Location $Ext
rtk proxy python3.14 -X utf8 Scripts/cfuc_sync.py --check
```

- 已重新產生 registry，通過一致性檢查、元件庫驗證和 9 份專案規格驗證。`cfuc_sync.py --check` 逐份呼叫上面的 `validate_spec.py` 解析 25 份規格。Image 沒有 stylesheet，解析時只傳 `--resolve`。另檢查類別、標頭和實作檔的唯一性、ClassDB 註冊、子元件建立位置、產生檔案及 16 份圖示。
- Preview 是本機 HTTP 服務。逐份打開輸出的網址後停止該服務，才執行下一份。以 Chromium 檢視 22 份預覽，並在 Button、Switch、RadioButton、NavigationRail、ExposedDropdownMenu、CspHome 和 CspPropertyGroup 上執行滑鼠互動。比較原生視窗後調整了 YAML 的縮放及最小尺寸，並重跑預覽。Preview 的 ScrollView 使用範例內容，部分欄位固定寬度 280。原生頁面注入實際內容，沿用雙欄配置並依可用寬度展開。

```powershell
Set-Location $Root
rtk proxy python3.14 -X utf8 .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation build --configuration Debug --platform windows --jobs 10

Set-Location $Ext
rtk proxy python3.14 -X utf8 Ui/Tests/run_smoke.py --godot $Godot --gui
rtk proxy python3.14 -X utf8 Ui/Tests/run_smoke.py --godot $Godot --reduced
rtk proxy python3.14 -X utf8 Ui/Tests/run_smoke.py --godot $Godot

Set-Location $Root
rtk proxy python3.14 -X utf8 .agents/skills/godot-cpp-guide/scripts/build.py --non-interactive --project-root . --operation export --configuration Release --platform windows --jobs 10
rtk git diff --check
```

| 測試 | 實際結果 |
|---|---|
| 清理後 Debug 編譯與載入 | 成功，Godot 4.6.2 載入 Windows x86_64 DLL 及主場景 |
| 圖形模式 | 45 項通過，0 失敗。D3D12 Forward+，1296 × 759 與 680 × 440。Update 按鈕取樣為 `#80B6EFFF`，收合中間寬度約 168.28 |
| 降低動態效果 | 45 項通過，0 失敗。設定 `CFUC_REDUCED_MOTION=1`，確認收合直接到 96 |
| 一般無視窗模式 | 44 項通過，0 失敗，初始 1280 × 720 |
| Release 編譯、匯出及啟動 | 成功，隔離目錄僅放 EXE 及 DLL，正常退出，設定檔自動建立且 RPC 關閉 |
| Git 空白檢查 | 通過 |

測試入口 [run_smoke.py](../Extensions/CspDiscordRpcGdCpp/Ui/Tests/run_smoke.py) 將 Debug DLL、描述檔、主場景及測試資料複製到 `Build/UiTest-*`。只有整合測試使用 [smoke.gd](../Extensions/CspDiscordRpcGdCpp/Ui/Tests/smoke.gd)。三次執行有共用檢查，涵蓋導覽、群組獨立性、按下與滑入、焦點和鍵盤、停用、重入、主控端拒絕變更、下拉篩選、提示動作、搜尋與選取、取消、設定序列化、捲動和一萬筆資料的虛擬化。圖形模式另存七張截圖。

匯出結果位於 `Export/Windows/x86_64/Release/`。本次將 `CspDiscordRpcGd.exe` 和 `CspDiscordRpcGdCpp.windows.release.x86_64.dll` 複製至空白的 `Build/UiExportTest/`，在該目錄執行下列命令，退出碼為 0，日誌僅有引擎和顯示裝置資訊。原本的匯出目錄設定檔未帶入測試。

```powershell
Start-Process -WindowStyle Hidden -FilePath .\CspDiscordRpcGd.exe -ArgumentList "--log-file","./release.log","--quit-after","40" -Wait -PassThru
```

## UTF-8 設定與視窗縮放回歸

- 讀取設定檔時以 `godot::String::utf8` 解碼，再交給 JSON 解析。測試先儲存含繁簡中文、日文、emoji、重音字母和希臘字母的 Small Image Text，再重建主控件並比對載入值和第二次儲存內容。
- 匯出後在隔離目錄寫入含上述文字的 UTF-8 設定檔，關閉 RPC，連續兩次執行上方啟動指令（改用 `--quit-after 45`）。兩次退出碼均為 0，文字與語系皆保留。
- Windows 圖形模式保持對話框開啟，依序切換至 840 × 560、440 × 400，再還原至 1296 × 759，檢查尺寸與置中。搜尋欄及面板實際取色分別為 `#202731`、`#323D4A`。CFUC 單獨預覽 CspWorkPicker 時未包含外層 Dialog，Search 內部仍顯示標準的高層容器底色。原生實作由專案樣式 `app_work_search` 指定該實例的底色。

## 驗證界線

- 測試用 16 個空白 `.clip` 檔案確認清單與狀態傳遞，未驗證真實作品內容、實際縮圖資料庫與 Discord 線上更新。隔離測試關閉 RPC。
- 僅在 Windows 實測。未編譯或執行 macOS 和 Linux 版本，未手動操作系統匣、作業系統視窗拖曳及還原。Release 驗證啟動與設定保存，完整互動測試使用 Debug。
- 字體使用 Godot 可用字型及後備字型。尚未逐一驗證所有語系的長字串、輸入法、螢幕閱讀器、觸控長按與每種狀態組合，也未做 Preview 和原生畫面的逐像素比對。靜態相依檢查無法判斷所有互動語意。
