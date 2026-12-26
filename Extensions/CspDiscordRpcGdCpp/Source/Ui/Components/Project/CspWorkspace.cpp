#include "CspWorkspace.h"

#include "godot_cpp/classes/canvas_layer.hpp"
#include "godot_cpp/classes/input_event_mouse_motion.hpp"
#include "godot_cpp/classes/viewport.hpp"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CspWorkspace::_bind_methods()
{
    BindContract();
}

void CspWorkspace::_ready()
{
    if (Built) return;
    set_clip_contents(true);
    add_theme_constant_override("separation", 0);
    PartTitle = Ui::Add<CspTitleBar>(this, "TitleBar");
    auto* Body = Ui::Add<HBoxContainer>(this, "Body", true, true);
    Body->add_theme_constant_override("separation", 0);
    PartNavigation = memnew(CfucNavigationRail);
    PartNavigation->set_name("Navigation");
    PartNavigation->add_theme_color_override("rail_surface", Ui::WorkspaceRail);
    PartNavigation->SetExpanded(GetExpanded());
    PartNavigation->SetDestinations(GetDestinations());
    Body->add_child(PartNavigation);

    auto* Frame = Ui::Add<MarginContainer>(Body, "PageMargin", true, true);
    Frame->add_theme_constant_override("margin_right", Ui::PageMarginRight);
    Frame->add_theme_constant_override("margin_bottom", Ui::PageMarginBottom);
    auto* Column = Ui::Add<VBoxContainer>(Frame, "PageColumn", true, true);
    Column->add_theme_constant_override("separation", Ui::PageStatusGap);
    auto* Panel = Ui::Add<PanelContainer>(Column, "Page", true, true);
    auto Style = Ui::Box(Ui::PagePanel, Ui::PageRadius);
    // Keep the scroll viewport and its bars inside the curved edges at every scroll position.
    Style->set_content_margin(SIDE_TOP, Ui::PagePaddingTop);
    Style->set_content_margin(SIDE_BOTTOM, Ui::PagePaddingBottom);
    Panel->add_theme_stylebox_override("panel", Style);
    PartScroll = Ui::Add<CfucScrollView>(Panel, "Scroll", true, true);
    auto* Inset = Ui::Inset(PartScroll->Content, Ui::SpacingMedium, 0);
    Inset->add_theme_constant_override("margin_right", Ui::ScrollbarHitWidth);
    Inset->add_theme_constant_override("margin_bottom", Ui::SpacingMedium);
    Pages = Ui::Add<VBoxContainer>(Inset, "Pages", true, true);
    PartStatus = Ui::Add<CspStatusBar>(Column, "StatusBar", true);

    auto* Overlay = memnew(CanvasLayer);
    Overlay->set_layer(6);
    add_child(Overlay);
    PartHint = memnew(CfucTooltip);
    PartHint->set_name("Hint");
    PartHint->SetOpen(false);
    Overlay->add_child(PartHint);
    ConnectParts();
    Built = true;
    Refresh();
}

void CspWorkspace::Refresh()
{
    ApplyInputs();
}

void CspWorkspace::ToggleHint(Control* Anchor)
{
    LastHint = Anchor->get_instance_id();
    PinnedHint = PinnedHint == LastHint ? 0 : LastHint;
    Suppressed = !PinnedHint;
}

void CspWorkspace::_input(const Ref<InputEvent>& Event)
{
    Ref<InputEventKey> Key = Event;
    if (Key.is_valid() && Key->is_pressed())
    {
        Keyboard = true;
        if (Key->get_keycode() == KEY_ESCAPE || Key->get_keycode() == KEY_TAB)
        {
            PinnedHint = 0;
            Suppressed = true;
        }
    }
    if (Ref<InputEventMouseMotion>(Event).is_valid()) Keyboard = false;
    Ref<InputEventMouseButton> Mouse = Event;
    if (Mouse.is_valid() && Mouse->is_pressed())
    {
        Keyboard = false;
        auto* Hovered = get_viewport()->gui_get_hovered_control();
        if (PinnedHint && Hovered && Hovered->get_instance_id() == PinnedHint && Mouse->get_button_index() == MOUSE_BUTTON_LEFT) return;
        PinnedHint = 0;
        Suppressed = true;
    }
}

void CspWorkspace::_process(double Delta)
{
    if (!Built) return;
    Control* Anchor = Keyboard ? get_viewport()->gui_get_focus_owner() : get_viewport()->gui_get_hovered_control();
    if (PinnedHint) Anchor = Object::cast_to<Control>(ObjectDB::get_instance(PinnedHint));
    if (!Anchor || !is_ancestor_of(Anchor) || !Anchor->is_visible_in_tree() || !Anchor->has_meta("cfuc_hint"))
    {
        PinnedHint = 0;
        Anchor = nullptr;
    }
    uint64_t Id = Anchor ? Anchor->get_instance_id() : 0;
    if (Id != LastHint)
    {
        LastHint = Id;
        HoverTime = 0;
        Suppressed = false;
    }
    HoverTime += Delta;
    StateHintText = Anchor ? String(Anchor->get_meta("cfuc_hint")) : String();
    StateHintOpen = Anchor && !Suppressed && !StateHintText.is_empty() && (PinnedHint || HoverTime >= (Keyboard ? .15 : .5));
    if (StateHintOpen) PartHint->SetText(StateHintText);
    PartHint->SetOpen(StateHintOpen);
    if (!StateHintOpen) return;
    auto Bounds = Anchor->get_global_rect();
    auto Size = PartHint->get_size(), Screen = get_viewport_rect().size;
    float Left = Bounds.get_center().x - Size.x / 2;
    float Top = Bounds.position.y - Size.y - 4;
    if (Top < 0) Top = Bounds.get_end().y + 4;
    PartHint->set_position({ std::clamp(Left, 0.F, std::max(0.F, Screen.x - Size.x)), std::clamp(Top, 0.F, std::max(0.F, Screen.y - Size.y)) });
}

void CspWorkspace::_draw()
{
    draw_rect({ Vector2(), get_size() }, Ui::WorkspaceShell);
}

} // namespace CspDiscordRpcGdCpp
