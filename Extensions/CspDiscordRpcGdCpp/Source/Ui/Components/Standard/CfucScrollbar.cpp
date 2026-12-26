#include "CfucScrollbar.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucScrollbar::_bind_methods()
{
    BindContract();
}

void CfucScrollbar::_ready()
{
    if (Built) return;
    connect("mouse_entered", callable_mp(this, &CfucScrollbar::Hover).bind(true));
    connect("mouse_exited", callable_mp(this, &CfucScrollbar::Hover).bind(false));

    Built = true;
    Refresh();
}

void CfucScrollbar::Refresh()
{
    bool Active = GetInteractive() && !GetDisabled() && GetViewportFraction() < 1 && GetLength() > Ui::ScrollbarMinimum;
    if (!Active) Dragging = false;
    set_mouse_filter(Active ? MOUSE_FILTER_PASS : MOUSE_FILTER_IGNORE);
    set_focus_mode(Active && !KeepFocus ? FOCUS_ALL : FOCUS_NONE);
    set_accessibility_name(GetAccessibleName());
    queue_accessibility_update();
    Vector2 Size = GetOrientation() == "vertical" ? Vector2(Ui::ScrollbarHitWidth, GetLength()) : Vector2(GetLength(), Ui::ScrollbarHitWidth);
    set_custom_minimum_size(Size);
    set_size(Size);
    queue_redraw();
}
float CfucScrollbar::Thumb() const
{
    return std::min(GetLength(), std::max(float(Ui::ScrollbarMinimum), GetLength() * GetViewportFraction()));
}

void CfucScrollbar::_notification(int What)
{
    if (What == NOTIFICATION_EXIT_TREE || What == NOTIFICATION_VISIBILITY_CHANGED || What == NOTIFICATION_WM_WINDOW_FOCUS_OUT)
    {
        Dragging = false;
        Hovered = false;
    }
    if (What == NOTIFICATION_FOCUS_ENTER || What == NOTIFICATION_FOCUS_EXIT) queue_redraw();
    if (What == NOTIFICATION_ACCESSIBILITY_UPDATE)
    {
        auto* Server = DisplayServer::get_singleton();
        auto Id = get_accessibility_element();
        Server->accessibility_update_set_role(Id, DisplayServer::ROLE_SCROLL_BAR);
        Server->accessibility_update_set_num_range(Id, 0, 1);
        Server->accessibility_update_set_num_value(Id, GetPosition());
    }
}

void CfucScrollbar::_draw()
{
    bool V = GetOrientation() == "vertical", Strong = Dragging || has_focus(), Active = Strong || Hovered;
    float Delta = get_process_delta_time(), Width = Active ? Ui::ScrollbarActiveThickness : Ui::ScrollbarThickness, Level = Active ? .16F : .08F;
    float W = Thickness.Sample(Width, Delta, Ui::ScrollbarDuration, Ui::Curve::FastEffects);
    float A = Emphasis.Sample(Level, Delta, Ui::ScrollbarDuration, Ui::Curve::FastEffects);
    Color Ink = GetDisabled() ? Ui::Alpha(Ui::OnSurface, .38F) : Active ? Ui::Alpha(Ui::Primary, Strong ? 1 : .84F)
                                                                        : Ui::Alpha(Ui::OnSurfaceVariant, .56F);
    Color C = Tint.Sample(Ink, Delta, Ui::ScrollbarDuration, Ui::Curve::FastEffects);
    float X = std::clamp(GetPosition(), 0.F, 1.F) * (GetLength() - Thumb());
    constexpr float Center = Ui::ScrollbarHitWidth / 2.F;
    if (GetTrackVisibility())
        draw_style_box(Ui::Box(Ui::Alpha(Ui::OnSurface, A), 2), V ? Rect2(Center - 2, 0, 4, GetLength()) : Rect2(0, Center - 2, GetLength(), 4));
    draw_style_box(Ui::Box(C, 5), V ? Rect2(Center - W / 2, X, W, Thumb()) : Rect2(X, Center - W / 2, Thumb(), W));
    set_process(A != Level || W != Width || Ink != C);
}

void CfucScrollbar::Request(float Value)
{
    float Next = std::clamp(Value, 0.F, 1.F);
    if (Next != GetPosition()) emit_signal("position_changed", Next);
}

void CfucScrollbar::_gui_input(const Ref<InputEvent>& Event)
{
    float Travel = GetLength() - Thumb();
    if (!GetInteractive() || GetDisabled() || Travel <= 0) return;
    float Current = std::clamp(GetPosition(), 0.F, 1.F), Page = GetViewportFraction() / (1 - GetViewportFraction());
    Ref<InputEventMouse> Mouse = Event;
    Ref<InputEventMouseButton> Click = Event;
    Ref<InputEventKey> KeyEvent = Event;
    if (Mouse.is_valid())
    {
        auto Point = Mouse->get_position();
        float X = GetOrientation() == "vertical" ? Point.y : Point.x;
        if (Click.is_valid())
        {
            const auto Button = Click->get_button_index();
            if (Button == MOUSE_BUTTON_WHEEL_UP || Button == MOUSE_BUTTON_WHEEL_DOWN ||
                Button == MOUSE_BUTTON_WHEEL_LEFT || Button == MOUSE_BUTTON_WHEEL_RIGHT)
            {
                if (!Click->is_pressed() || Dragging) return;
                // Match Godot ScrollContainer's wheel step on the hovered bar's axis.
                const float Sign = Button == MOUSE_BUTTON_WHEEL_UP || Button == MOUSE_BUTTON_WHEEL_LEFT ? -1.F : 1.F;
                const float Next = std::clamp(Current + Sign * Page * Click->get_factor() / 8.F, 0.F, 1.F);
                if (Next == Current) return;
                Wheeling = true;
                Request(Next);
                Wheeling = false;
                accept_event();
                return;
            }
            if (Button != MOUSE_BUTTON_LEFT) return;
            Grab = X - Current * Travel;
            Dragging = Click->is_pressed() && Grab >= 0 && Grab <= Thumb();
            if (Click->is_pressed() && !Dragging) Request(Current + (Grab < 0 ? -Page : Page));
            queue_redraw();
            accept_event();
        }
        else if (Dragging)
        {
            Request((X - Grab) / Travel);
            accept_event();
        }
    }
    else if (KeyEvent.is_valid() && KeyEvent->is_pressed())
    {
        switch (KeyEvent->get_keycode())
        {
            case KEY_HOME:     Request(0); break;
            case KEY_END:      Request(1); break;
            case KEY_PAGEUP:   Request(Current - Page); break;
            case KEY_PAGEDOWN: Request(Current + Page); break;
            case KEY_UP:
            case KEY_LEFT:     Request(Current - .05F); break;
            case KEY_DOWN:
            case KEY_RIGHT:    Request(Current + .05F); break;
            default:           return;
        }
        accept_event();
    }
}

} // namespace CspDiscordRpcGdCpp
