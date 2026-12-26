#pragma once

#include "CfucButton.h"
#include "CfucIconButton.h"
#include "CfucScrollView.h"
#include "godot_cpp/classes/color_rect.hpp"

namespace CspDiscordRpcGdCpp
{

class CfucDialog final : public godot::Control
{
    GDCLASS(CfucDialog, godot::Control)
#include "Ui/Generated/CfucDialog.inc"

public:
    void _ready() override;
    void _input(const godot::Ref<godot::InputEvent>& Event) override;
    void _notification(int What);
    godot::VBoxContainer* GetContent() const { return Content; }
    void SetPreferredPanelSize(godot::Vector2 Size);
    void SetSurfaceScale(float Value) { Surface->set_scale({ Value, Value }); }

protected:
    static void _bind_methods();

private:
    static constexpr float Margin = 24, HeaderHeight = 48, ActionHeight = 64;
    static constexpr float ChromeHeight = 2 * Margin + HeaderHeight + ActionHeight;
    godot::Vector2 PreferredPanelSize;
    void Refresh();
    void Layout();
    void OnBackdrop(const godot::Ref<godot::InputEvent>& Event);
    void Dismiss();
    void Confirm();
    void RestoreFocus();
    uint64_t Opener = 0;
    godot::ColorRect* Scrim = nullptr;
    godot::PanelContainer* Surface = nullptr;
    godot::HBoxContainer *Header = nullptr, *Actions = nullptr;
    godot::Label *Title = nullptr, *Message = nullptr;
    godot::VBoxContainer* Content = nullptr;
    CfucIconButton* Close = nullptr;
    CfucButton *Apply = nullptr, *Cancel = nullptr, *ConfirmButton = nullptr;
    CfucScrollView* Body = nullptr;
};

} // namespace CspDiscordRpcGdCpp
