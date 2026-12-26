#include "CspStatusBar.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CspStatusBar::_bind_methods()
{
    BindContract();
}

void CspStatusBar::_ready()
{
    if (Built) return;
    set_custom_minimum_size({ 0, Ui::CspStatusBarHeight });
    auto Style = Ui::Box(Ui::SurfaceContainerLow, Ui::AppRadius);
    Style->set_content_margin_all(Ui::AppSmall);
    Style->set_content_margin(SIDE_TOP, 4);
    Style->set_content_margin(SIDE_BOTTOM, 4);
    add_theme_stylebox_override("panel", Style);
    auto* Row = Ui::Add<HBoxContainer>(this, "Status", true);
    Row->add_theme_constant_override("separation", Ui::AppSmall);
    Dot = Ui::Add<PanelContainer>(Row, "Dot");
    Dot->set_custom_minimum_size({ 8, 8 });
    Dot->set_v_size_flags(SIZE_SHRINK_CENTER);
    Caption = Ui::Caption(Row, "", true, Ui::OnSurfaceVariant);
    Caption->set_mouse_filter(MOUSE_FILTER_PASS);
    ConnectParts();
    Built = true;
    Refresh();
}

void CspStatusBar::Refresh()
{
    ApplyInputs();
    Caption->set_text(GetMessage());
    Caption->set_meta("cfuc_hint", GetMessage());
    set_accessibility_name(GetMessage());
    Dot->add_theme_stylebox_override("panel", Ui::Box(GetTone() == "success" ? Ui::Tertiary : GetTone() == "error" ? Ui::Error
                                                                                                                   : Ui::AppWarning,
                                                      4));
}

} // namespace CspDiscordRpcGdCpp
