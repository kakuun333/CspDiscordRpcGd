#include "CfucSearch.h"

#include "godot_cpp/classes/canvas_layer.hpp"
#include "godot_cpp/classes/viewport.hpp"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucSearch::_bind_methods()
{
    BindContract();
}

void CfucSearch::_ready()
{
    if (Built) return;
    set_custom_minimum_size({ 0, 56 });
    set_v_size_flags(SIZE_SHRINK_CENTER);
    Field = Ui::Add<Panel>(this, "Field");
    Field->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    Leading = Ui::Add<TextureRect>(Field, "Magnifier");
    Leading->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    Leading->set_texture(Ui::Texture("@/icons/search.svg"));
    Leading->set_position({ 16, 16 });
    Leading->set_size({ 24, 24 });
    Leading->set_modulate(Ui::OnSurface);
    Leading->set_mouse_filter(MOUSE_FILTER_IGNORE);
    Editor = Ui::Add<LineEdit>(Field, "Editor");
    Editor->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    Editor->set_offset(SIDE_TOP, 4);
    Editor->set_offset(SIDE_BOTTOM, -4);
    for (auto Key : { "normal", "focus" })
        Editor->add_theme_stylebox_override(Key, Ui::Box(Ui::Clear));
    Editor->add_theme_color_override("font_color", Ui::OnSurface);
    Editor->add_theme_color_override("font_placeholder_color", Ui::OnSurfaceVariant);
    Editor->add_theme_color_override("caret_color", Ui::Primary);
    Editor->add_theme_color_override("selection_color", Ui::SecondaryContainer);
    Editor->add_theme_font_size_override("font_size", 16);
    Editor->connect("text_changed", callable_mp(this, &CfucSearch::Edit));
    Editor->connect("focus_entered", callable_mp(this, &CfucSearch::Focus));
    Editor->connect("focus_exited", callable_mp(this, &CfucSearch::Blur));
    Clear = Ui::Add<CfucIconButton>(Field, "Clear");
    Trailing = Ui::Add<CfucIconButton>(this, "Trailing");
    for (auto* Icon : { Clear, Trailing })
    {
        Icon->SetColor("standard");
        Icon->set_size({ 48, 48 });
    }
    Clear->SetIcon("@/icons/close.svg");
    Clear->SetLabel("Clear search");
    Clear->connect("activated", callable_mp(this, &CfucSearch::Reset));
    Trailing->connect("activated", callable_mp(this, &CfucSearch::Command));

    auto* Overlay = memnew(CanvasLayer);
    Overlay->set_layer(12);
    add_child(Overlay);
    Clip = Ui::Add<Control>(Overlay, "Suggestions");
    Clip->set_clip_contents(true);
    Clip->set_mouse_filter(MOUSE_FILTER_IGNORE);
    Scrim = Ui::Add<ColorRect>(this, "Scrim");
    Scrim->set_z_index(-1);
    Scrim->set_mouse_filter(MOUSE_FILTER_IGNORE);
    Results = Ui::Add<PanelContainer>(Clip, "Results");
    const auto Background = has_theme_color_override("search_surface") ? get_theme_color("search_surface") : Ui::SurfaceContainerHigh;
    FieldStyle = Ui::Box(Background, 28);
    Field->add_theme_stylebox_override("panel", FieldStyle);
    auto Style = Ui::Box(Background, 16);
    Style->set_content_margin(SIDE_TOP, 8);
    Style->set_content_margin(SIDE_BOTTOM, 8);
    Results->add_theme_stylebox_override("panel", Style);
    List = Ui::Add<CfucScrollView>(Results, "SuggestionsList", true, true);
    List->SetDirection("vertical");
    List->SetScrollbarVisibility("auto");
    List->SetAccessibleName(tr("Search suggestions"));
    List->KeepEditorFocus();
    Clip->hide();
    connect("resized", callable_mp(this, &CfucSearch::Align));
    set_notify_transform(true);
    Built = true;
    Refresh();
}

void CfucSearch::Refresh()
{
    Leading->set_visible(GetShowLeadingIcon());
    Trailing->set_visible(!GetTrailingIcon().is_empty());
    if (Trailing->is_visible())
    {
        Trailing->SetIcon(GetTrailingIcon());
        Trailing->SetLabel(GetTrailingLabel());
    }
    Editor->set_placeholder(GetPlaceholder());
    Editor->set_accessibility_name(tr(GetPlaceholder()));
    if (Editor->get_text() != GetQuery()) Editor->set_text(GetQuery());
    Clear->set_disabled(GetQuery().is_empty());
    Clear->set_focus_mode(GetQuery().is_empty() ? FOCUS_NONE : FOCUS_ALL);
    Clear->set_mouse_filter(GetQuery().is_empty() ? MOUSE_FILTER_IGNORE : MOUSE_FILTER_STOP);
    if (Expanded) Filter();
    Align();
    set_process(true);
    _process(0);
}

void CfucSearch::Align()
{
    if (!Built) return;
    bool Separate = Trailing->is_visible() && GetVariant() == "app_bar";
    Field->set_offset(SIDE_RIGHT, Separate ? -56 : 0);
    Trailing->set_position({ get_size().x - 52, 4 });
    Clear->set_position({ get_size().x - 52 - (Trailing->is_visible() ? 56 : 0), 4 });
    Editor->set_offset(SIDE_LEFT, GetShowLeadingIcon() ? 48 : 16);
    Editor->set_offset(SIDE_RIGHT, Trailing->is_visible() && !Separate ? -116 : -60);
    auto Origin = get_global_position();
    auto Screen = get_viewport_rect().size;
    Scrim->set_position(-Origin);
    Scrim->set_size(Screen);
    float Height = 16 + Ui::SearchRowHeight * std::clamp(int(Matches.size()), 1, 5);
    Height = std::min(Height, std::max(0.F, Screen.y - Origin.y - 64));
    Clip->set_position(Origin + Vector2(0, 60));
    Clip->set_size({ get_size().x, Height });
    Results->set_size(Clip->get_size());
}

void CfucSearch::_notification(int What)
{
    if (!Built) return;
    if (What == NOTIFICATION_TRANSFORM_CHANGED) Align();
    if (What == NOTIFICATION_VISIBILITY_CHANGED && !is_visible_in_tree())
    {
        Expanded = false;
        Clip->hide();
        Slide = {};
        Fade = {};
        set_process(false);
    }
}

void CfucSearch::Filter()
{
    auto* Rows = List->Content;
    while (Rows->get_child_count())
    {
        auto* Child = Rows->get_child(0);
        Rows->remove_child(Child);
        Child->queue_free();
    }
    Matches.clear();
    Active = -1;
    Dictionary Seen;
    for (int I = 0; I < GetSuggestions().size(); ++I)
    {
        String Value = GetSuggestions()[I];
        if (Value.is_empty() || Seen.has(Value) || (!GetQuery().is_empty() && Value.findn(GetQuery()) < 0)) continue;
        Seen[Value] = true;
        auto* Row = Ui::Add<Button>(Rows, "Suggestion" + String::num_int64(Matches.size()), true);
        Matches.push_back(Value);
        Ui::EmptyButton(Row);
        Row->set_custom_minimum_size({ 0, Ui::SearchRowHeight });
        Row->set_focus_mode(FOCUS_NONE);
        Row->set_clip_contents(true);
        Row->set_default_cursor_shape(CURSOR_POINTING_HAND);
        Row->set_accessibility_name(Value);
        Row->add_theme_stylebox_override("hover", Ui::Box(Ui::Alpha(Ui::OnSurface, .08F)));
        Row->add_theme_stylebox_override("pressed", Ui::Box(Ui::Alpha(Ui::OnSurface, .12F)));
        auto* Label = Ui::Caption(Row, Value);
        Label->set_auto_translate_mode(AUTO_TRANSLATE_MODE_DISABLED);
        Label->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
        Label->set_offset(SIDE_LEFT, 16);
        Label->set_offset(SIDE_RIGHT, -24);
        Row->connect("button_down", callable_mp(this, &CfucSearch::Press).bind(Row));
        Row->connect("pressed", callable_mp(this, &CfucSearch::Submit).bind(Value));
    }
    if (Matches.is_empty())
    {
        auto* Empty = Ui::Caption(Rows, GetEmptyText(), true, Ui::OnSurfaceVariant);
        Empty->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
        Empty->set_custom_minimum_size({ 0, Ui::SearchRowHeight });
    }
    List->Reset();
    Align();
}

void CfucSearch::Highlight(int Index)
{
    if (Matches.is_empty()) return;
    if (Active >= 0) Object::cast_to<Button>(List->Content->get_child(Active))->add_theme_stylebox_override("normal", Ui::Box(Ui::Clear));
    Active = std::clamp(Index, 0, int(Matches.size()) - 1);
    auto* Row = Object::cast_to<Button>(List->Content->get_child(Active));
    Row->add_theme_stylebox_override("normal", Ui::Box(Ui::SecondaryContainer));
    List->Viewport->ensure_control_visible(Row);
    Editor->set_accessibility_description(Matches[Active]);
}

void CfucSearch::SetExpanded(bool Value)
{
    if (Expanded == Value) return;
    Expanded = Value;
    if (Expanded)
    {
        Filter();
        Clip->show();
    }
    else
        Editor->set_accessibility_description("");
    Clip->set_mouse_behavior_recursive(Value ? MOUSE_BEHAVIOR_INHERITED : MOUSE_BEHAVIOR_DISABLED);
    Delay = Value && Fade.Current == 0 ? .05F : 0;
    set_process(true);
    _process(0);
}

void CfucSearch::Focus()
{
    SetExpanded(true);
    set_process(true);
}

void CfucSearch::Blur()
{
    SetExpanded(false);
    set_process(true);
}

void CfucSearch::Press(Button* Row)
{
    Ui::Ripple(Row, Row->get_local_mouse_position(), Ui::OnSurface);
}

void CfucSearch::Edit(String Value)
{
    emit_signal("query_changed", Value);
    if (Editor->get_text() != GetQuery()) Editor->set_text(GetQuery());
    SetExpanded(true);
}

void CfucSearch::Reset()
{
    Editor->grab_focus();
    Edit("");
}

void CfucSearch::Submit(String Value)
{
    SetExpanded(false);
    if (!Value.is_empty()) emit_signal("submitted", Value);
}

void CfucSearch::Command()
{
    SetExpanded(false);
    emit_signal("trailing_activated");
}

void CfucSearch::_input(const Ref<InputEvent>& Event)
{
    if (!Built || !is_visible_in_tree()) return;
    Ref<InputEventMouseButton> Click = Event;
    if (Click.is_valid() && Click->is_pressed() && Click->get_button_index() == MOUSE_BUTTON_LEFT)
    {
        Vector2 At = Click->get_position();
        if (Expanded && Clip->get_global_rect().has_point(At)) return;
        if (Editor->get_global_rect().has_point(At))
            SetExpanded(true);
        else if (!get_global_rect().has_point(At))
        {
            if (Expanded && GetShowScrim()) get_viewport()->set_input_as_handled();
            SetExpanded(false);
            Editor->release_focus();
        }
    }
    if (!Editor->has_focus()) return;
    Ref<InputEventKey> Key = Event;
    if (Key.is_null() || !Key->is_pressed() || Editor->has_ime_text()) return;
    switch (Key->get_keycode())
    {
        case KEY_ESCAPE:
            if (!Expanded) return;
            SetExpanded(false);
            break;
        case KEY_DOWN:
        case KEY_UP:
            SetExpanded(true);
            if (Key->get_keycode() == KEY_DOWN)
                Highlight(Active + 1);
            else
                Highlight(Active < 0 ? int(Matches.size()) - 1 : Active - 1);
            break;
        case KEY_ENTER:
        case KEY_KP_ENTER:
            if (!Key->is_echo()) Submit(Expanded && Active >= 0 ? Matches[Active] : GetQuery());
            break;
        default: return;
    }
    get_viewport()->set_input_as_handled();
}

void CfucSearch::_process(double Delta)
{
    if (!Built) return;
    float Target = Expanded ? 1 : 0;
    float Progress = Slide.Sample(Target, Delta, Expanded ? .4F : .32F, Expanded ? Ui::Curve::Spatial : Ui::Curve::FastSpatial);
    Delay = Ui::ReducedMotion() ? 0 : std::max(0.F, Delay - float(Delta));
    float Alpha = Fade.Sample(Target, Delay > 0 ? 0 : Delta, .1F, Expanded ? Ui::Curve::EaseIn : Ui::Curve::EaseOut);
    float Focused = Editor->has_focus() ? 1 : 0;
    float Border = Ring.Sample(Focused, Delta, .16F, Ui::Curve::FastEffects);
    float HasText = GetQuery().is_empty() ? 0 : 1;
    float Opacity = ClearAlpha.Sample(HasText, Delta, .1F);
    FieldStyle->set_border_width_all(Border > 0 ? 2 : 0);
    FieldStyle->set_border_color(Ui::Alpha(Ui::Primary, Border));
    Clear->set_modulate(Ui::Alpha(Color(1, 1, 1), Opacity));
    Scrim->set_visible(GetShowScrim() && Progress > 0);
    Scrim->set_color(Ui::Alpha(Color(), std::clamp(Progress, 0.F, 1.F) * .32F));
    Results->set_position({ 0, (Progress - 1) * Results->get_size().y * .5F });
    Results->set_modulate(Ui::Alpha(Color(1, 1, 1), Alpha));
    if (!Expanded && Progress == 0) Clip->hide();
    set_process(Progress != Target || Alpha != Target || Focused != Border || Opacity != HasText);
}

} // namespace CspDiscordRpcGdCpp
