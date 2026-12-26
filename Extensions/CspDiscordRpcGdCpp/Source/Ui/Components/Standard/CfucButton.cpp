#include "CfucButton.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucButton::_bind_methods()
{
    BindContract();
}

void CfucButton::_ready()
{
    if (Built) return;
    set_focus_mode(FOCUS_ALL);
    set_default_cursor_shape(CURSOR_POINTING_HAND);
    set_custom_minimum_size({ 88, Ui::ButtonHeight });
    set_v_size_flags(SIZE_SHRINK_CENTER);

    Caption = Ui::Caption(this, "");
    Caption->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    Caption->set_offset(SIDE_LEFT, 16);
    Caption->set_offset(SIDE_RIGHT, -16);
    Caption->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);

    Built = true;
    Refresh();
}

void CfucButton::Refresh()
{
    set_accessibility_name(GetLabel());
    queue_accessibility_update();
    queue_redraw();
    Caption->set_text(GetLabel());
}

void CfucButton::_pressed()
{
    if (is_disabled()) return;
    if (GetVariant() == "toggle")
        emit_signal("selected_changed", !GetSelected());
    else
        emit_signal("activated");
}

void CfucButton::_notification(int What)
{
    if (What == NOTIFICATION_ACCESSIBILITY_UPDATE && GetVariant() == "toggle") Ui::CheckRole(this, DisplayServer::ROLE_CHECK_BUTTON, GetSelected());
    if (What == NOTIFICATION_EXIT_TREE)
    {
        set_process(false);
        Paint = {};
    }
}

void CfucButton::_draw()
{
    if (!Built) return;

    bool Toggle = GetVariant() == "toggle", Selected = Toggle && GetSelected();
    auto [Fill, Ink] = Ui::ButtonColors(GetColor(), Toggle, Selected, is_disabled());
    int Border = GetColor() == "outlined" && (!Selected || is_disabled()) ? 1 : 0;
    const int Radius = is_pressed() && !is_disabled() ? 8 : (Selected ? 12 : 20);
    Paint.Draw(this, { Vector2(), get_size() }, Fill, Ink, Radius, Border, false, GetColor() == "elevated");
    Caption->add_theme_color_override("font_color", Ink);
}

} // namespace CspDiscordRpcGdCpp
