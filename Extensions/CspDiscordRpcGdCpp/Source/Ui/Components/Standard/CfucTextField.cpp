#include "CfucTextField.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucTextField::_bind_methods()
{
    BindContract();
}

void CfucTextField::_ready()
{
    if (Built) return;
    set_h_size_flags(SIZE_EXPAND_FILL);
    set_v_size_flags(SIZE_SHRINK_CENTER);
    Editor = Ui::Add<LineEdit>(this, "Editor");
    Editor->set_anchors_and_offsets_preset(PRESET_TOP_WIDE);
    Editor->set_offset(SIDE_BOTTOM, Ui::TextFieldHeight);
    Editor->add_theme_font_size_override("font_size", 16);
    Editor->add_theme_color_override("font_color", Ui::OnSurface);
    Editor->add_theme_color_override("font_uneditable_color", Ui::OnSurface);
    Editor->add_theme_color_override("font_placeholder_color", Ui::OnSurfaceVariant);
    Editor->add_theme_color_override("caret_color", Ui::Primary);
    Editor->add_theme_color_override("selection_color", Ui::PrimaryContainer);
    Editor->add_theme_color_override("clear_button_color", Ui::OnSurfaceVariant);
    Editor->add_theme_color_override("clear_button_color_pressed", Ui::Pressed);
    Editor->connect("text_changed", callable_mp(this, &CfucTextField::Propose));
    for (auto Signal : { "focus_entered", "focus_exited", "mouse_entered", "mouse_exited" })
        Editor->connect(Signal, callable_mp(this, &CfucTextField::UpdateStyle));
    Floating = Ui::Caption(this, "");
    Message = Ui::Caption(this, "", true, Ui::OnSurfaceVariant, 12);
    Message->set_anchors_and_offsets_preset(PRESET_TOP_WIDE);
    Message->set_offset(SIDE_LEFT, 16);
    Message->set_offset(SIDE_RIGHT, -16);
    Message->set_offset(SIDE_TOP, 60);
    Message->set_offset(SIDE_BOTTOM, 76);

    Built = true;
    Refresh();
}

void CfucTextField::Refresh()
{
    if (Editor->get_text() != GetValue()) Editor->set_text(GetValue());
    Editor->set_editable(!GetReadOnly() && !GetDisabled());
    Editor->set_default_cursor_shape(GetDisabled() ? CURSOR_FORBIDDEN : GetReadOnly() ? CURSOR_ARROW
                                                                                      : CURSOR_IBEAM);
    Editor->set_focus_mode(GetDisabled() ? FOCUS_NONE : FOCUS_ALL);
    Editor->set_mouse_filter(GetDisabled() ? MOUSE_FILTER_IGNORE : MOUSE_FILTER_STOP);
    if (!GetLabel().is_empty()) Editor->set_accessibility_name(GetLabel());
    String Help = GetErrorText().is_empty() ? GetSupportingText() : GetErrorText();
    Editor->set_accessibility_description(Help);
    Message->set_visible(!Help.is_empty());
    Message->set_text(Help);
    Message->add_theme_color_override("font_color", GetErrorText().is_empty() ? Ui::OnSurfaceVariant : Ui::Error);
    Floating->set_text(GetLabel());
    Floating->set_visible(!GetLabel().is_empty());
    set_custom_minimum_size({ 280, Help.is_empty() ? float(Ui::TextFieldHeight) : 76.F });
    set_modulate(Ui::Alpha(Color(1, 1, 1), GetDisabled() ? .38F : 1));
    UpdateStyle();
}

void CfucTextField::SetInsets(int Left, int Right)
{
    Leading = Left;
    Trailing = Right;
    if (Built) UpdateStyle();
}

void CfucTextField::Propose(String Value)
{
    if (!GetReadOnly() && !GetDisabled()) emit_signal("value_changed", Value);
    if (Editor->get_text() != GetValue()) Editor->set_text(GetValue());
}

void CfucTextField::UpdateStyle()
{
    bool Filled = GetVariant() == "filled";
    auto Style = Ui::Box(Ui::Clear);
    Style->set_content_margin(SIDE_LEFT, 16 + Leading);
    Style->set_content_margin(SIDE_RIGHT, 16 + Trailing);
    if (Filled && !GetLabel().is_empty())
    {
        Style->set_content_margin(SIDE_TOP, 24);
        Style->set_content_margin(SIDE_BOTTOM, 8);
    }
    for (auto Key : { "normal", "focus", "read_only" })
        Editor->add_theme_stylebox_override(Key, Style);
    Editor->set_placeholder(Editor->has_focus() || GetLabel().is_empty() ? GetPlaceholder() : "");
    queue_redraw();
}

void CfucTextField::_draw()
{
    if (!Built) return;
    bool Filled = GetVariant() == "filled", Focus = Editor->has_focus(), HasError = !GetErrorText().is_empty();
    float Target = Focus || !GetValue().is_empty() ? 1 : 0;
    float T = Float.Sample(Target, get_process_delta_time(), Ui::TextFieldDuration, Ui::Curve::EaseInOut);
    set_process(T != Target);
    int Stroke = Focus ? 2 : 1;
    Color Ink = HasError ? Ui::Error : Focus                                                          ? Ui::Primary
                                   : Editor->get_global_rect().has_point(get_global_mouse_position()) ? Ui::OnSurface
                                   : Filled                                                           ? Ui::OnSurfaceVariant
                                                                                                      : Ui::Outline;
    int Size = std::lround(16 - 4 * T);
    Floating->add_theme_font_size_override("font_size", Size);
    Floating->add_theme_color_override("font_color", Focus || HasError ? Ink : Ui::OnSurfaceVariant);
    float W = std::min({ 256.F, get_size().x - 32, Floating->get_theme_default_font()->get_string_size(GetLabel(), HORIZONTAL_ALIGNMENT_LEFT, -1, Size).x + 1 });
    Floating->set_position({ 16, 16 - (Filled ? 8 : 24) * T });
    Floating->set_size({ W, 24 - 8 * T });
    if (Filled)
    {
        auto Background = Ui::Box(Ui::SurfaceContainerHighest, 4);
        Background->set_corner_radius(CORNER_BOTTOM_LEFT, 0);
        Background->set_corner_radius(CORNER_BOTTOM_RIGHT, 0);
        draw_style_box(Background, {
                                       { 0,            0  },
                                       { get_size().x, 56 }
        });
        draw_rect({
                      { 0,            56.F - Stroke },
                      { get_size().x, float(Stroke) }
        },
                  Ink);
    }
    else
    {
        auto Outline = Ui::Box(Ui::Clear, 4, Stroke, Ink);
        bool Cut = T > .6F && !GetLabel().is_empty();
        if (Cut) Outline->set_border_width(SIDE_TOP, 0);
        draw_style_box(Outline, {
                                    { 0,            0  },
                                    { get_size().x, 56 }
        });
        if (Cut)
        {
            draw_rect({
                          { 3, 0             },
                          { 9, float(Stroke) }
            },
                      Ink);
            draw_rect({
                          { 20 + W,                0             },
                          { get_size().x - W - 23, float(Stroke) }
            },
                      Ink);
        }
    }
}

} // namespace CspDiscordRpcGdCpp
