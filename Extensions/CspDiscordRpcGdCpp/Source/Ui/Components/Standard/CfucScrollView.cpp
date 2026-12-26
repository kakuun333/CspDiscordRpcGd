#include "CfucScrollView.h"
#include "godot_cpp/classes/h_scroll_bar.hpp"
#include "godot_cpp/classes/v_scroll_bar.hpp"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucScrollView::_bind_methods()
{
    BindContract();
    godot::ClassDB::bind_method(godot::D_METHOD("get_content"), &CfucScrollView::GetContent);
}

void CfucScrollView::_ready()
{
    if (Built) return;
    set_clip_contents(true);
    set_h_size_flags(SIZE_EXPAND_FILL);
    set_v_size_flags(SIZE_EXPAND_FILL);
    Viewport = Ui::Add<ScrollContainer>(this, "Viewport");
    Viewport->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    Viewport->add_theme_stylebox_override("panel", Ui::Box(Ui::Clear));
    Viewport->set_follow_focus(true);
    Content = Ui::Add<VBoxContainer>(Viewport, "Content", true, true);
    Content->add_theme_constant_override("separation", 0);
    for (int Axis = 0; Axis < 2; ++Axis)
    {
        auto* Bar = Bars[Axis] = Ui::Add<CfucScrollbar>(this, Axis ? "VerticalBar" : "HorizontalBar");
        Bar->SetOrientation(Axis ? "vertical" : "horizontal");
        Bar->connect("position_changed", callable_mp(this, &CfucScrollView::Change).bind(Axis));
    }

    const auto Invalidate = callable_mp(this, &CfucScrollView::Invalidate);
    Viewport->connect("resized", Invalidate);
    Content->connect("resized", Invalidate);
    Viewport->get_h_scroll_bar()->connect("value_changed", Invalidate.unbind(1));
    Viewport->get_v_scroll_bar()->connect("value_changed", Invalidate.unbind(1));
    connect("visibility_changed", Invalidate);
    Built = true;
    Refresh();
}

void CfucScrollView::Refresh()
{
    set_accessibility_name(GetAccessibleName());
    bool H = GetDirection() != "vertical", V = GetDirection() != "horizontal";
    Viewport->set_horizontal_scroll_mode(H ? ScrollContainer::SCROLL_MODE_SHOW_NEVER : ScrollContainer::SCROLL_MODE_DISABLED);
    Viewport->set_vertical_scroll_mode(V ? ScrollContainer::SCROLL_MODE_SHOW_NEVER : ScrollContainer::SCROLL_MODE_DISABLED);
    Viewport->set_mouse_filter(GetDisabled() ? MOUSE_FILTER_IGNORE : MOUSE_FILTER_PASS);
    Viewport->set_follow_focus(!GetDisabled());
    Viewport->set_force_pass_scroll_events(GetOverscroll() == "auto");
    bool Reserved = GetScrollbarPlacement() == "reserved";
    Viewport->set_offset(SIDE_RIGHT, Reserved && V ? -Ui::ScrollbarHitWidth : 0);
    Viewport->set_offset(SIDE_BOTTOM, Reserved && H ? -Ui::ScrollbarHitWidth : 0);
    for (auto* Bar : Bars)
    {
        Bar->SetAccessibleName(GetAccessibleName());
        Bar->SetDisabled(GetDisabled());
        Bar->SetTrackVisibility(GetTrackVisibility());
        Bar->SetInteractive(GetInteractive());
    }
    Measure();
}

void CfucScrollView::KeepEditorFocus()
{
    for (auto* Bar : Bars)
    {
        Bar->KeepFocus = true;
        Bar->set_focus_mode(FOCUS_NONE);
    }
}

void CfucScrollView::Reset()
{
    Paging[0] = Paging[1] = false;
    Viewport->set_h_scroll(0);
    Viewport->set_v_scroll(0);
}

void CfucScrollView::Change(float Value, int Axis)
{
    Invalidate();
    float Travel = std::max(0.F, Content->get_size()[Axis] - Viewport->get_size()[Axis]);
    Goal[Axis] = Value * Travel;
    Paging[Axis] = !Ui::ReducedMotion() && GetScrollBehavior() == "smooth" && !Bars[Axis]->IsDirectInput();
    Offset[Axis] = {};
    Offset[Axis].Sample(Axis ? Viewport->get_v_scroll() : Viewport->get_h_scroll(), 0, .15F);
    if (!Paging[Axis])
    {
        if (Axis)
            Viewport->set_v_scroll(Goal[Axis]);
        else
            Viewport->set_h_scroll(Goal[Axis]);
        // A second wheel event can arrive before Measure runs on the next frame.
        const float Applied = Axis ? Viewport->get_v_scroll() : Viewport->get_h_scroll();
        Bars[Axis]->SetPosition(Travel > 0 ? Applied / Travel : 0);
    }
}

void CfucScrollView::Measure()
{
    Vector2 Size = get_size(), Area = Viewport->get_size(), Extent = Content->get_size(), Pos(Viewport->get_h_scroll(), Viewport->get_v_scroll());
    bool Visible[2]{};
    for (int Axis = 0; Axis < 2; ++Axis)
    {
        float Travel = std::max(0.F, Extent[Axis] - Area[Axis]);
        Visible[Axis] = GetDirection() != (Axis ? "horizontal" : "vertical") && GetScrollbarVisibility() != "hidden" && (GetScrollbarVisibility() == "always" || Travel > 0);
        Bars[Axis]->set_visible(Visible[Axis]);
        Bars[Axis]->SetViewportFraction(Extent[Axis] > 0 ? std::clamp(Area[Axis] / Extent[Axis], 0.F, 1.F) : 1);
        Bars[Axis]->SetPosition(Travel > 0 ? std::clamp(Pos[Axis] / Travel, 0.F, 1.F) : 0);
    }
    for (int Axis = 0; Axis < 2; ++Axis)
    {
        Bars[Axis]->SetLength(std::max(0.F, Size[Axis] - (Visible[1 - Axis] ? Ui::ScrollbarHitWidth : 0)));
        Bars[Axis]->set_position(Axis ? Vector2(Size.x - Ui::ScrollbarHitWidth, 0) : Vector2(0, Size.y - Ui::ScrollbarHitWidth));
    }
    if (Last != Pos)
    {
        Last = Pos;
        emit_signal("scrolled", Pos.x, Pos.y);
    }
}

void CfucScrollView::_process(double Delta)
{
    set_process(false);
    if (!Built || !is_visible_in_tree()) return;
    for (int Axis = 0; Axis < 2; ++Axis)
        if (Paging[Axis])
        {
            if (GetDisabled())
            {
                Paging[Axis] = false;
                continue;
            }
            float X = Offset[Axis].Sample(Goal[Axis], Delta, .15F);
            if (Axis)
                Viewport->set_v_scroll(X);
            else
                Viewport->set_h_scroll(X);
            Paging[Axis] = X != Goal[Axis];
            if (Paging[Axis]) Invalidate();
        }
    Measure();
}

} // namespace CspDiscordRpcGdCpp
