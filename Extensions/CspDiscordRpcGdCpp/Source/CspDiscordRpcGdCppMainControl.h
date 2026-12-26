#pragma once

#include "CspDiscordRpcGdCppWorkData.h"
#include "Platform/SingleInstance.h"
#if defined(LINUXBSD_ENABLED)
    #include "Platform/LinuxTray.h"
#endif
#include "godot_cpp/classes/control.hpp"
#include "godot_cpp/classes/display_server.hpp"
#include "godot_cpp/classes/input_event.hpp"
#include "godot_cpp/variant/vector2i.hpp"
#include <cstdint>
#include <vector>

namespace godot
{

class PopupMenu;
class StatusIndicator;

} // namespace godot

namespace CspDiscordRpcGdCpp
{

class CspDiscordRpcGdCppWorkBrowser;
class CspHome;
class CspSettings;
class CspWorkspace;
class CspPropertyGroup;

class CspDiscordRpcGdCppMainControl final : public godot::Control
{
    GDCLASS(CspDiscordRpcGdCppMainControl, godot::Control)

public:
    enum class ECloseAction : int32_t
    {
        MinimizeToSystemTray = 0,
        Close,
    };

    enum class ERichPresenceTextLanguage : int32_t
    {
        English = 0,
        Japanese,
        TraditionalChinese,
        SimplifiedChinese,
    };

    enum class ECspIcon : int32_t
    {
        Original = 0,
        Version5,
    };

    CspDiscordRpcGdCppMainControl() = default;

    virtual void _ready() override;
    void _process(double Delta) override;
    virtual void _input(const godot::Ref<godot::InputEvent>& Event) override;
    virtual void _exit_tree() override;
    void SetRichPresenceTextLanguage(int32_t NewRichPresenceTextLanguage);
    [[nodiscard]] int32_t GetRichPresenceTextLanguage() const;

protected:
    static void _bind_methods();

private:
    SingleInstance Instance;
#if defined(LINUXBSD_ENABLED)
    LinuxTray Tray;
#endif
    double ActivationDelay = 0;
    enum class EStatusTone : uint8_t
    {
        INFO,
        SUCCESS,
        ERROR,
    };

    void SetCspIcon(int32_t NewCspIcon);
    [[nodiscard]] godot::String GetCspIconLargeImageKey() const;
    void LoadPropertySettings();
    void SavePropertySettings() const;
    void RefreshClipStudioCommonRootPathPlaceholder() const;
    void OnCloseActionToggled(bool bToggled, int32_t NewCloseAction);
    void ApplySelectedCspWorkPath(const godot::String& WorkPath, const godot::String& FallbackWorkName);
    CspPropertyGroup* CreateGroup(const godot::String& Name);
    void OnChoiceChanged(godot::String Id, bool Icon);
    void OnFieldChanged(godot::String Value, CspPropertyGroup* Group, bool First);
    void OnPathChanged(godot::String Value);
    void OnCollapsiblePropertyGroupToggled(CspPropertyGroup* Group);
    void EnsureCloseStatusIndicator();
    void HideCloseStatusIndicator();
    void ExecuteCloseAction(ECloseAction CloseAction);
    void OnLocaleChanged(godot::String Locale);
    godot::String StatusWorkName;
    void UpdateStatusText(const godot::String& StatusText, EStatusTone StatusTone = EStatusTone::INFO) const;
    void SyncToViewportSize();
    void CaptureRestoreWindowState();
    void RestoreWindowState(bool bRestorePosition) const;
    void RestoreWindowStateForTitleBarDrag(const godot::Vector2& LocalMousePosition) const;
    void UpdateMaximizeButtonIcon();
    void AddResizeHandle(const godot::String& Name,
                         godot::DisplayServer::WindowResizeEdge ResizeEdge,
                         godot::Control::CursorShape CursorShape,
                         float AnchorLeft,
                         float AnchorTop,
                         float AnchorRight,
                         float AnchorBottom,
                         float OffsetLeft,
                         float OffsetTop,
                         float OffsetRight,
                         float OffsetBottom);
    void UpdateNavigationContentVisibility() const;
    void OnNavigationViewSelectedItemChanged(godot::String Id);

    void OnTitleBarGuiInput(const godot::Ref<godot::InputEvent>& Event);
    void OnResizeHandleGuiInput(const godot::Ref<godot::InputEvent>& Event, int32_t ResizeEdge);
    void OnMinimizePressed();
    void OnMaximizePressed();
    void OnClosePressed();
    void OnChooseCspWorkPressed();
    void OnCspWorkChosen(const godot::String& WorkName, const godot::String& WorkPath);
    void OnCloseStatusIndicatorPressed(int32_t MouseButton, const godot::Vector2i& MousePosition);
    void OnCloseStatusIndicatorMenuIdPressed(int32_t Id);
    void OnWorkBrowserTreeExited();
    void OnDiscordRichPresenceToggled(bool bToggled);
    void OnCspIconSelected(int32_t SelectedIndex);
    void OnRichPresenceTextLanguageSelected(int32_t SelectedIndex);
    void OnUpdatePresencePressed();

    CspWorkspace* Workspace{ nullptr };
    CspHome* Home{ nullptr };
    CspSettings* Settings{ nullptr };
    CspPropertyGroup* SmallImage{ nullptr };
    CspPropertyGroup* Button1{ nullptr };
    CspPropertyGroup* Button2{ nullptr };
    godot::PopupMenu* CloseStatusIndicatorMenu{ nullptr };
    godot::StatusIndicator* CloseStatusIndicator{ nullptr };
    CspDiscordRpcGdCppWorkBrowser* WorkBrowser{ nullptr };
    godot::Vector2i RestoreWindowPosition;
    godot::Vector2i RestoreWindowSize;
    CspDiscordRpcGdCppWorkData SelectedCspWorkData;
    godot::String SelectedCSPWorkPath;
    int64_t PresenceStartTimestamp{ 0 };
    ECloseAction CloseAction{ ECloseAction::MinimizeToSystemTray };
    ECspIcon CspIcon{ ECspIcon::Version5 };
    ERichPresenceTextLanguage RichPresenceTextLanguage{ ERichPresenceTextLanguage::English };
    bool bIsApplyingPropertySettings{ false };
    bool bHasRestoreWindowState{ false };
    bool bIsWindowMaximized{ false };
};

} // namespace CspDiscordRpcGdCpp
