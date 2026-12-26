#include "CfucRadioButton.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucRadioButton::_bind_methods()
{
    BindContract();
}

void CfucRadioButton::_ready()
{
    if (Built) return;
    set_focus_mode(FOCUS_ALL);
    set_default_cursor_shape(CURSOR_POINTING_HAND);
    set_custom_minimum_size({ 48, 48 });
    set_v_size_flags(SIZE_SHRINK_CENTER);
    set_h_size_flags(SIZE_SHRINK_BEGIN);

    Built = true;
    Refresh();
}

void CfucRadioButton::Refresh()
{
    set_accessibility_name(GetAccessibleName());
    queue_accessibility_update();
    queue_redraw();
}

void CfucRadioButton::_pressed()
{
    if (is_disabled()) return;
    if (!GetSelected()) emit_signal("selected_changed", true);
}

void CfucRadioButton::_notification(int What)
{
    if (What == NOTIFICATION_ACCESSIBILITY_UPDATE) Ui::CheckRole(this, DisplayServer::ROLE_RADIO_BUTTON, GetSelected());
    if (What == NOTIFICATION_EXIT_TREE)
    {
        set_process(false);
        Opacity = {};
        Scale = {};
    }
}

void CfucRadioButton::_draw()
{
    if (!Built) return;
    const auto Center = get_size() * 0.5F;

    bool Active = is_pressed() || has_focus(true);
    float A = is_disabled() ? 0 : Active     ? .12F
                              : is_hovered() ? .08F
                                             : 0,
          S = GetSelected() ? 1 : 0;
    if (is_disabled())
    {
        Opacity = {};
        Scale = {};
    }
    float Layer = Opacity.Sample(A, get_process_delta_time(), .1F), Dot = Scale.Sample(S, get_process_delta_time(), .15F);
    Color Ink = is_disabled() ? Ui::OnSurface : GetSelected()        ? Ui::Primary
                                            : Active || is_hovered() ? Ui::OnSurface
                                                                     : Ui::OnSurfaceVariant;
    set_self_modulate(Ui::Alpha(Color(1, 1, 1), is_disabled() ? .38F : 1));
    draw_circle(Center, 20, Ui::Alpha(GetSelected() ? Ui::Primary : Ui::OnSurface, Layer), true, -1, true);
    draw_circle(Center, 9, Ink, false, 2, true);
    if (Dot > 0) draw_circle(Center, 5 * Dot, Ink, true, -1, true);
    set_process(Dot != S || Layer != A);
}

} // namespace CspDiscordRpcGdCpp
