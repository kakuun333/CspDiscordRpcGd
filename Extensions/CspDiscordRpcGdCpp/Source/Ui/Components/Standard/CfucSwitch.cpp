#include "CfucSwitch.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucSwitch::_bind_methods()
{
    BindContract();
}

void CfucSwitch::_ready()
{
    if (Built) return;
    set_focus_mode(FOCUS_ALL);
    set_default_cursor_shape(CURSOR_POINTING_HAND);
    set_custom_minimum_size({ Ui::SwitchTrackWidth, Ui::SwitchTrackHeight });
    set_v_size_flags(SIZE_SHRINK_CENTER);
    set_h_size_flags(SIZE_SHRINK_BEGIN);
    Glyph = Ui::Texture("@/icons/check.svg");

    Built = true;
    Refresh();
}

void CfucSwitch::Refresh()
{
    set_accessibility_name(GetAccessibleName());
    queue_accessibility_update();
    queue_redraw();
}

void CfucSwitch::_pressed()
{
    if (is_disabled()) return;
    emit_signal("checked_changed", !GetChecked());
}

void CfucSwitch::_notification(int What)
{
    if (What == NOTIFICATION_ACCESSIBILITY_UPDATE) Ui::CheckRole(this, DisplayServer::ROLE_CHECK_BUTTON, GetChecked());
    if (What == NOTIFICATION_EXIT_TREE)
    {
        set_process(false);
        Offset = {};
        Diameter = {};
        Track = {};
        Thumb = {};
    }
}

void CfucSwitch::_draw()
{
    if (!Built) return;
    const auto Center = get_size() * 0.5F;

    float Dt = get_process_delta_time();
    bool On = GetChecked(), Down = is_pressed() && !is_disabled();
    float D = Down ? 28 : On ? 24
                             : Ui::SwitchThumbSize,
          X = (On ? 36 : 16) - D / 2;
    float W = Diameter.Sample(D, Dt, Ui::SwitchDuration, Ui::Curve::EaseInOut);
    float Left = Offset.Sample(X, Dt, Ui::SwitchDuration, Ui::Curve::EaseInOut);
    Color Fill = On ? Ui::Primary : Ui::SurfaceContainerHighest, Ink = On ? Ui::OnPrimary : Ui::Outline;
    Color Bg = Track.Sample(Fill, Dt, Ui::SwitchDuration, Ui::Curve::EaseInOut);
    Color Fg = Thumb.Sample(Ink, Dt, Ui::SwitchDuration, Ui::Curve::EaseInOut);
    set_self_modulate(Ui::Alpha(Color(1, 1, 1), is_disabled() ? .5F : 1));
    draw_style_box(Ui::Box(Bg, 16, On ? 0 : 2, Ui::Outline), {
                                                                 Center - Vector2(26, 16), { Ui::SwitchTrackWidth, Ui::SwitchTrackHeight }
    });
    Vector2 Point(Center.x - 26 + Left + W / 2, Center.y);
    draw_circle(Point, W / 2, Fg, true, -1, true);
    if (On && Glyph.is_valid()) draw_texture_rect(Glyph, {
                                                             Point - Vector2(8, 8), { 16, 16 }
 },
                                                  false,
                                                  Ui::Primary);
    set_process(W != D || X != Left || Bg != Fill || Ink != Fg);
}

} // namespace CspDiscordRpcGdCpp
