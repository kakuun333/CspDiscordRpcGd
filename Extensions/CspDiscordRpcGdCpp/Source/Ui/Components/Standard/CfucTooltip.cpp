#include "CfucTooltip.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucTooltip::_bind_methods()
{
    BindContract();
}

void CfucTooltip::_ready()
{
    if (Built) return;
    auto* Column = Ui::Add<VBoxContainer>(this, "Content", true);
    Column->add_theme_constant_override("separation", 4);
    Heading = Ui::Caption(Column, "", true);
    Body = Ui::Caption(Column, "", true);
    for (auto* Label : { Heading, Body })
    {
        // Godot reports a one-pixel minimum height for clipped, wrapping labels.
        Label->set_clip_text(false);
        Label->set_max_lines_visible(-1);
        Label->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
        Label->set_text_overrun_behavior(TextServer::OVERRUN_NO_TRIMMING);
    }
    Action = Ui::Add<CfucButton>(Column, "Action");
    Action->set_h_size_flags(SIZE_SHRINK_BEGIN);
    Action->SetColor("text");
    Action->set_custom_minimum_size({ 48, 40 });
    Action->connect("activated", callable_mp(this, &CfucTooltip::Activate));
    // Wrapping can change the minimum height once the column has its final width.
    connect("minimum_size_changed", Callable(this, "reset_size"));

    Built = true;
    Refresh();
}

void CfucTooltip::Refresh()
{
    bool Rich = GetVariant() == "rich", Interactive = Rich && !GetActionLabel().is_empty();
    auto Style = Ui::Box(Rich ? Ui::SurfaceContainer : Ui::InverseSurface, Rich ? 12 : 4);
    Style->set_content_margin_all(Rich ? 12 : 4);
    Style->set_content_margin(SIDE_LEFT, Rich ? 16 : 8);
    Style->set_content_margin(SIDE_RIGHT, Rich ? 16 : 8);
    if (Rich)
    {
        Style->set_shadow_size(6);
        Style->set_shadow_offset({ 0, 2 });
        Style->set_shadow_color(Ui::Alpha(Color(), .2F));
    }
    add_theme_stylebox_override("panel", Style);
    Heading->set_visible(Rich && !GetTitle().is_empty());
    Heading->set_text(GetTitle());
    Body->set_text(GetText());
    Body->add_theme_color_override("font_color", Rich ? Ui::OnSurfaceVariant : Ui::InverseOnSurface);
    Body->add_theme_font_size_override("font_size", Rich ? 14 : 12);
    Action->set_visible(Interactive);
    Action->set_disabled(!GetOpen());
    Action->SetLabel(GetActionLabel());
    set_mouse_behavior_recursive(Interactive && GetOpen() ? MOUSE_BEHAVIOR_INHERITED : MOUSE_BEHAVIOR_DISABLED);
    set_accessibility_name(Interactive && !GetTitle().is_empty() ? GetTitle() : GetText());
    queue_accessibility_update();
    float Width = Rich ? 320 : std::clamp(Body->get_theme_default_font()->get_multiline_string_size(tr(GetText()), HORIZONTAL_ALIGNMENT_LEFT, -1, 12).x + 18, 40.F, 320.F);
    const float TextWidth = Width - (Rich ? 32 : 16);
    Body->set_size({ TextWidth, 0 });
    Heading->set_size({ TextWidth, 0 });
    set_custom_minimum_size({ Width, 24 });
    reset_size();
    if (GetOpen()) show();
    set_process(true);
    _process(0);
}

void CfucTooltip::_notification(int What)
{
    if (What == NOTIFICATION_ACCESSIBILITY_UPDATE) DisplayServer::get_singleton()->accessibility_update_set_role(get_accessibility_element(), GetVariant() == "rich" && !GetActionLabel().is_empty() ? DisplayServer::ROLE_DIALOG : DisplayServer::ROLE_TOOLTIP);
}

void CfucTooltip::Activate()
{
    if (GetOpen() && GetVariant() == "rich" && !GetActionLabel().is_empty()) emit_signal("action_activated");
}

void CfucTooltip::_process(double Delta)
{
    if (!Built) return;
    float Target = GetOpen() ? 1 : 0;
    float Amount = Reveal.Sample(Target, Delta, GetOpen() ? .15F : .10F, GetOpen() ? Ui::Curve::EaseOut : Ui::Curve::EaseIn);
    set_pivot_offset(get_size() / 2);
    set_scale(Vector2(1, 1) * (.8F + .2F * Amount));
    set_modulate(Ui::Alpha(Color(1, 1, 1), Amount));
    if (Amount == Target)
    {
        if (!GetOpen()) hide();
        set_process(false);
    }
}

} // namespace CspDiscordRpcGdCpp
