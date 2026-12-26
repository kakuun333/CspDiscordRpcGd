#include "CfucVerticalMenu.h"

#include "godot_cpp/classes/viewport.hpp"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucVerticalMenu::_bind_methods()
{
    BindContract();
}

void CfucVerticalMenu::_ready()
{
    if (Built) return;
    List = Ui::Add<CfucScrollView>(this, "Options");
    List->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    List->set_offset(SIDE_TOP, 8);
    List->set_offset(SIDE_BOTTOM, -8);
    List->SetScrollbarVisibility("auto");
    List->KeepEditorFocus();
    set_clip_contents(true);

    Built = true;
    Refresh();
}

void CfucVerticalMenu::Refresh()
{
    set_accessibility_name(GetAccessibleName());
    auto* Rows = List->Content;
    bool Changed = Previous != GetItems();
    if (Changed)
    {
        Previous = GetItems().duplicate(true);
        Paint.clear();
        Paint.resize(Previous.size());
        Active = -1;
        while (Rows->get_child_count())
        {
            auto* Old = Rows->get_child(0);
            Rows->remove_child(Old);
            Old->queue_free();
        }
        for (int I = 0; I < Previous.size(); ++I)
        {
            Dictionary Data = Previous[I];
            auto* Row = Ui::Add<Button>(Rows, "Option" + String::num_int64(I), true);
            Row->set_custom_minimum_size({ 0, Ui::VerticalMenuItemHeight });
            Row->set_clip_contents(true);
            Row->set_accessibility_name(Data["label"]);
            Row->set_focus_mode(Anchor ? FOCUS_NONE : FOCUS_ALL);
            Ui::EmptyButton(Row);
            auto* Line = Ui::Add<HBoxContainer>(Row, "Line");
            Line->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
            Line->set_offset(SIDE_LEFT, Ui::VerticalMenuInset);
            Line->set_offset(SIDE_RIGHT, -16);
            Line->set_mouse_behavior_recursive(MOUSE_BEHAVIOR_DISABLED);
            Line->add_theme_constant_override("separation", 12);
            for (int Side = 0; Side < 2; ++Side)
            {
                auto* Image = Ui::Add<TextureRect>(Line, Side ? "Check" : "Icon");
                Image->set_custom_minimum_size({ Ui::VerticalMenuIconSize, Ui::VerticalMenuIconSize });
                Image->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
                Image->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
                String Asset = Side ? String("@/icons/check.svg") : String(Data.get("icon", ""));
                Image->set_texture(Ui::Texture(Asset));
                Image->set_visible(!Asset.is_empty());
                if (!Asset.ends_with(".png")) Image->set_modulate(Ui::OnSurfaceVariant);
                if (!Side) Ui::Caption(Line, Data["label"], true, Ui::OnSurface, Ui::VerticalMenuLabelSize);
            }
            if (I > 0 && bool(Data.get("divider_before", false)))
            {
                auto* Rule = Ui::Add<PanelContainer>(Row, "Divider");
                Rule->set_mouse_filter(MOUSE_FILTER_IGNORE);
                Rule->set_anchors_and_offsets_preset(PRESET_TOP_WIDE);
                Rule->set_offset(SIDE_BOTTOM, 1);
                Rule->add_theme_stylebox_override("panel", Ui::Box(Ui::OutlineVariant));
            }
            Row->connect("button_down", callable_mp(this, &CfucVerticalMenu::Press).bind(I));
            Row->connect("pressed", callable_mp(this, &CfucVerticalMenu::Activate).bind(I));
        }
    }
    if (GetOpen() && !WasOpen)
    {
        Active = -1;
        Keyboard = false;
        List->Reset();
        show();
    }
    WasOpen = GetOpen();
    set_mouse_behavior_recursive(GetOpen() ? MOUSE_BEHAVIOR_INHERITED : MOUSE_BEHAVIOR_DISABLED);
    set_focus_behavior_recursive(GetOpen() ? FOCUS_BEHAVIOR_INHERITED : FOCUS_BEHAVIOR_DISABLED);
    set_process_input(GetOpen());
    PaintRows();
    Align();
    set_process(true);
    _process(0);
}

void CfucVerticalMenu::_notification(int What)
{
    if (What == NOTIFICATION_ACCESSIBILITY_UPDATE) DisplayServer::get_singleton()->accessibility_update_set_role(get_accessibility_element(), DisplayServer::ROLE_MENU);
}

void CfucVerticalMenu::Align()
{
    float H = std::min(304.F, 16 + float(Ui::VerticalMenuItemHeight) * Previous.size());
    if (!Anchor)
    {
        set_size({ 208, H });
        return;
    }
    Rect2 Bounds = Anchor->get_global_rect();
    Vector2 Screen = get_viewport_rect().size;
    float Below = Screen.y - Bounds.get_end().y, Above = Bounds.position.y;
    bool Up = Below < H && Above > Below;
    H = std::min(H, std::max(0.F, Up ? Above : Below));
    float W = std::min(Screen.x, Bounds.size.x);
    set_size({ W, H });
    set_position({ std::clamp(Bounds.position.x, 0.F, Screen.x - W), Up ? Above - H : Bounds.get_end().y });
    set_pivot_offset({ W / 2, Up ? H : 0 });
}

void CfucVerticalMenu::_process(double Delta)
{
    if (!Built) return;
    if (GetOpen()) AdvanceFeedback(Delta);
    if (Anchor && GetOpen())
    {
        Align();
        if (!Anchor->is_visible_in_tree())
        {
            emit_signal("dismissed");
            return;
        }
    }
    float S = Scale.Sample(GetOpen() ? 1.F : .8F, Delta, .32F, Ui::Curve::FastSpatial), A = Opacity.Sample(GetOpen() ? 1.F : 0.F, Delta, .16F, Ui::Curve::FastEffects);
    set_scale({ S, S });
    set_modulate(Ui::Alpha(Color(1, 1, 1), A));
    if (!GetOpen() && A == 0 && S == .8F)
    {
        hide();
        set_process(false);
    }
}

void CfucVerticalMenu::_draw()
{
    auto Style = Ui::Box(Ui::SurfaceContainer, 4);
    Style->set_shadow_size(6);
    Style->set_shadow_offset({ 0, 2 });
    Style->set_shadow_color(Ui::Alpha(Color(), .2F));
    draw_style_box(Style, { Vector2(), get_size() });
}

void CfucVerticalMenu::PaintRows()
{
    for (int I = 0; I < Previous.size(); ++I)
    {
        auto* Row = Object::cast_to<Button>(List->Content->get_child(I));
        Dictionary Entry = Previous[I];
        bool Current = !Selected.is_empty() && Selected == String(Entry["id"]), Disabled = Entry.get("disabled", false);
        auto* Line = Object::cast_to<Control>(Row->get_child(0));
        Line->set_modulate(Ui::Alpha(Color(1, 1, 1), Disabled ? .38F : 1));
        Object::cast_to<Control>(Line->get_child(2))->set_visible(Current);
        auto Ink = Current ? Ui::OnPrimaryContainer : Ui::OnSurface;
        Object::cast_to<Label>(Line->get_child(1))->add_theme_color_override("font_color", Ink);
        auto Fill = Current ? Ui::PrimaryContainer : Ui::SurfaceContainer;
        if (I == Active && Keyboard) Fill = Fill.blend(Ui::Alpha(Ui::Primary, .1F));
        Paint[I].Fill = Fill;
        Paint[I].Ink = Ink;
        Paint[I].Disabled = Disabled;
    }
    AdvanceFeedback(0);
}

void CfucVerticalMenu::AdvanceFeedback(float Delta)
{
    for (int I = 0; I < Previous.size(); ++I)
    {
        auto* Row = Object::cast_to<Button>(List->Content->get_child(I));
        auto& Brush = Paint[I];
        float Goal = Brush.Disabled ? 0 : Row->is_pressed() ? .12F
                                      : Row->is_hovered()   ? .08F
                                                            : 0;
        if (Delta > 0 && Brush.Layer.Current == Goal && Brush.Layer.End == Goal) continue;
        float A = Brush.Layer.Sample(Goal, Delta, .16F, Ui::Curve::FastEffects);
        auto Background = Ui::Box(Brush.Fill.blend(Ui::Alpha(Brush.Ink, A)));
        for (auto State : { "normal", "hover", "pressed" })
            Row->add_theme_stylebox_override(State, Background);
    }
}

void CfucVerticalMenu::Press(int Index)
{
    if (!GetOpen() || Index < 0 || Index >= Previous.size() || Paint[Index].Disabled) return;
    auto* Row = Object::cast_to<Button>(List->Content->get_child(Index));
    Ui::Ripple(Row, Keyboard ? Row->get_size() / 2 : Row->get_local_mouse_position(), Paint[Index].Ink);
}

void CfucVerticalMenu::Activate(int Index)
{
    if (!GetOpen() || Index < 0 || Index >= Previous.size()) return;
    Dictionary Data = Previous[Index];
    if (!bool(Data.get("disabled", false))) emit_signal("item_activated", Data["id"]);
}

void CfucVerticalMenu::Move(int Step, bool Boundary)
{
    int Count = Previous.size();
    if (!Count) return;
    if (Boundary || Active < 0) Active = Step > 0 ? -1 : Count;
    for (int I = 0; I < Count; ++I)
    {
        Active = (Active + Step + Count) % Count;
        if (!Anchor || !bool(Dictionary(Previous[Active]).get("disabled", false))) break;
    }
    Keyboard = true;
    PaintRows();
    auto* Row = Object::cast_to<Control>(List->Content->get_child(Active));
    if (!Anchor) Row->grab_focus();
    List->Viewport->ensure_control_visible(Row);
}

void CfucVerticalMenu::_input(const Ref<InputEvent>& Event)
{
    if (!GetOpen() || !is_visible_in_tree()) return;
    Ref<InputEventMouseButton> Click = Event;
    if (Click.is_valid() && Click->is_pressed())
    {
        Keyboard = false;
        PaintRows();
        if (!get_global_rect().has_point(Click->get_position()) && (!Anchor || !Anchor->get_global_rect().has_point(Click->get_position()))) emit_signal("dismissed");
        return;
    }
    Ref<InputEventKey> K = Event;
    if (K.is_null() || !K->is_pressed()) return;
    auto Key = K->get_keycode();
    if (Key == KEY_TAB)
    {
        emit_signal("dismissed");
        return;
    }
    if (Key == KEY_ESCAPE)
        emit_signal("dismissed");
    else if (Key == KEY_UP || Key == KEY_DOWN || Key == KEY_HOME || Key == KEY_END)
        Move(Key == KEY_UP || Key == KEY_END ? -1 : 1, Key == KEY_HOME || Key == KEY_END);
    else if (Key == KEY_ENTER || Key == KEY_KP_ENTER || (Key == KEY_SPACE && !Editable))
    {
        if (!K->is_echo())
        {
            Press(Active);
            Activate(Active);
        }
    }
    else
        return;
    get_viewport()->set_input_as_handled();
}

} // namespace CspDiscordRpcGdCpp
