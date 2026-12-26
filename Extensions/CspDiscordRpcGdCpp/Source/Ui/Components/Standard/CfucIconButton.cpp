#include "CfucIconButton.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucIconButton::_bind_methods()
{
    BindContract();
}

void CfucIconButton::_ready()
{
    if (Built) return;
    set_focus_mode(FOCUS_ALL);
    set_default_cursor_shape(CURSOR_POINTING_HAND);
    set_custom_minimum_size({ 48, 48 });
    set_v_size_flags(SIZE_SHRINK_CENTER);

    Built = true;
    Refresh();
}

void CfucIconButton::Refresh()
{
    set_accessibility_name(GetLabel());
    queue_accessibility_update();
    queue_redraw();

    set_meta("cfuc_hint", GetLabel());
    Glyph = Ui::Texture(GetVariant() == "toggle" && GetSelected() ? GetSelectedIcon() : GetIcon());
    Index = GetSize() == "extra_small" ? 0 : GetSize() == "medium"    ? 2
                                         : GetSize() == "large"       ? 3
                                         : GetSize() == "extra_large" ? 4
                                                                      : 1;
    static constexpr int Widths[][3] = {
        { 28,  32,  40  },
        { 32,  40,  52  },
        { 48,  56,  72  },
        { 64,  96,  128 },
        { 104, 136, 184 }
    };
    SurfaceSize = { float(Widths[Index][GetWidth() == "narrow" ? 0 : GetWidth() == "wide" ? 2
                                                                                          : 1]),
                    float(Widths[Index][1]) };
    set_custom_minimum_size(SurfaceSize.max({ 48, 48 }));
}

void CfucIconButton::_pressed()
{
    if (is_disabled()) return;
    if (GetVariant() == "toggle")
        emit_signal("selected_changed", !GetSelected());
    else
        emit_signal("activated");
}

void CfucIconButton::_notification(int What)
{
    if (What == NOTIFICATION_ACCESSIBILITY_UPDATE && GetVariant() == "toggle") Ui::CheckRole(this, DisplayServer::ROLE_CHECK_BUTTON, GetSelected());
    if (What == NOTIFICATION_EXIT_TREE)
    {
        set_process(false);
        Paint = {};
    }
}

void CfucIconButton::_draw()
{
    if (!Built) return;
    const auto Center = get_size() * 0.5F;
    bool Toggle = GetVariant() == "toggle", Selected = Toggle && GetSelected();
    auto [Fill, Ink] = Ui::ButtonColors(GetColor(), Toggle, Selected, is_disabled());
    if (!is_disabled() && has_theme_color_override("icon_color")) Ink = get_theme_color("icon_color");
    int Border = GetColor() == "outlined" && (!Selected || is_disabled()) ? std::max(1, Index - 1) : 0;
    static constexpr int Symbols[] = { 20, 24, 24, 32, 40 }, Corners[] = { 12, 12, 16, 28, 28 }, Down[] = { 8, 8, 12, 16, 16 };
    float Radius = is_pressed() && !is_disabled() ? Down[Index] : ((GetShape() == "round") != Selected ? SurfaceSize.y / 2 : Corners[Index]);
    Paint.Draw(this, { Center - SurfaceSize / 2, SurfaceSize }, Fill, Ink, Radius, Border, true, false);
    Vector2 Size(Symbols[Index], Symbols[Index]);
    if (Glyph.is_valid()) draw_texture_rect(Glyph, { Center - Size / 2, Size }, false, Ink);
}

} // namespace CspDiscordRpcGdCpp
