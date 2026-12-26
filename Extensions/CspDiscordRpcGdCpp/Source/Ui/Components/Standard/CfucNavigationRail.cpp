#include "CfucNavigationRail.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucNavigationRail::_bind_methods()
{
    BindContract();
}

void CfucNavigationRail::_ready()
{
    if (Built) return;
    set_clip_contents(true);
    set_v_size_flags(SIZE_EXPAND_FILL);
    set_h_size_flags(SIZE_SHRINK_BEGIN);
    Menu = Ui::Add<CfucIconButton>(this, "Menu");
    Menu->SetColor("standard");
    Menu->SetIcon("@/icons/menu.svg");
    Menu->set_position({ 24, 12 });
    Menu->reset_size();
    Menu->connect("activated", callable_mp(this, &CfucNavigationRail::Toggle));
    Scroll = Ui::Add<CfucScrollView>(this, "Items");
    Scroll->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    Scroll->set_offset(SIDE_TOP, 84);
    Scroll->set_offset(SIDE_BOTTOM, -12);
    Scroll->SetScrollbarVisibility("hidden");

    Built = true;
    Refresh();
}

void CfucNavigationRail::Refresh()
{
    set_accessibility_name(GetAccessibleName());
    Menu->SetLabel(GetExpanded() ? "Collapse navigation" : "Expand navigation");
    auto* Rows = Scroll->Content;
    if (Previous != GetDestinations())
    {
        Previous = GetDestinations().duplicate(true);
        Items.clear();
        while (Rows->get_child_count())
        {
            auto* Old = Rows->get_child(0);
            Rows->remove_child(Old);
            Old->queue_free();
        }
        for (int I = 0; I < Previous.size(); ++I)
        {
            Dictionary Entry = Previous[I];
            String LabelText = Entry["label"];
            auto* Row = Ui::Add<Button>(Rows, "Destination" + String::num_int64(I), true);
            Row->set_meta("destination", Entry["id"]);
            Row->set_custom_minimum_size({ 0, Ui::NavigationRailItemHeight });
            Row->set_accessibility_name(LabelText);
            Row->set_disabled(Entry.get("disabled", false));
            Row->set_focus_mode(Row->is_disabled() ? FOCUS_NONE : FOCUS_ALL);
            Row->set_default_cursor_shape(CURSOR_POINTING_HAND);
            Ui::EmptyButton(Row);
            Row->add_theme_stylebox_override("focus", Ui::Box(Ui::Clear, 20, 2, Ui::Primary));
            Row->connect("pressed", callable_mp(this, &CfucNavigationRail::Select).bind(I));
            Row->connect("gui_input", callable_mp(this, &CfucNavigationRail::Press).bind(I));
            for (auto Signal : { "mouse_entered", "mouse_exited", "button_down", "button_up" })
                Row->connect(Signal, callable_mp(this, &CfucNavigationRail::Wake));

            // Keep the fixed hit area and ripple mask separate from the animated indicator.
            auto* Pill = Ui::Add<Panel>(Row, "Pill");
            Pill->set_mouse_behavior_recursive(MOUSE_BEHAVIOR_DISABLED);
            Pill->set_clip_children_mode(CLIP_CHILDREN_ONLY);
            auto* Indicator = Ui::Add<Panel>(Pill, "Indicator");
            auto* Layer = Ui::Add<Panel>(Pill, "StateLayer");
            Layer->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
            auto Mask = Ui::Box(Color(1, 1, 1), Ui::NavigationRailItemHeight / 2);
            for (auto* Part : { Pill, Indicator, Layer })
                Part->add_theme_stylebox_override("panel", Mask);
            auto* Glyph = Ui::Add<TextureRect>(Row, "Glyph");
            Glyph->set_mouse_filter(MOUSE_FILTER_IGNORE);
            Glyph->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
            Glyph->set_size({ Ui::NavigationRailIconSize, Ui::NavigationRailIconSize });
            Glyph->set_texture(Ui::Texture(Entry["icon"]));
            Items.push_back({ Row, Pill, Indicator, Layer, Glyph, Ui::Caption(Row, LabelText) });
            if (Entry.has("badge"))
            {
                Dictionary Data = Entry["badge"];
                auto* Mark = Ui::Add<CfucBadge>(Row, "Badge");
                Items.back().Badge = Mark;
                Mark->SetVariant(Data.get("variant", "small"));
                Mark->SetLabel(Data.get("label", ""));
                Row->set_accessibility_description(Data.get("description", ""));
            }
        }
    }
    for (int I = 0; I < Previous.size(); ++I)
    {
        Dictionary Entry = Previous[I];
        auto* Row = Object::cast_to<Button>(Rows->get_child(I));
        bool Selected = String(Entry["id"]) == GetSelectedId();
        Row->set_accessibility_description(String(Entry.has("badge") ? Dictionary(Entry["badge"]).get("description", "") : Variant("")) + (Selected ? " Current page" : ""));
        Row->set_modulate(Ui::Alpha(Color(1, 1, 1), Row->is_disabled() ? .38F : 1));
    }
    set_process(true);
    _process(0);
}

void CfucNavigationRail::Toggle()
{
    emit_signal("expanded_changed", !GetExpanded());
}

void CfucNavigationRail::Select(int Index)
{
    Dictionary Entry = Previous[Index];
    String Id = Entry["id"];
    if (!bool(Entry.get("disabled", false)) && GetSelectedId() != Id) emit_signal("selected_id_changed", Id);
}

void CfucNavigationRail::_draw()
{
    const auto Background = has_theme_color_override("rail_surface") ? get_theme_color("rail_surface") : Ui::Surface;
    draw_rect({ Vector2(), get_size() }, Background);
}

void CfucNavigationRail::_process(double Delta)
{
    if (!Built) return;
    float Target = GetExpanded() ? Ui::NavigationRailExpandedWidth : Ui::NavigationRailCollapsedWidth;
    float X = Width.Sample(Target, Delta, Ui::NavigationRailDuration, Ui::Curve::Spatial);
    const bool Moving = Arrange(X, Delta);
    set_process(X != Target || Moving);
}

void CfucNavigationRail::Press(const Ref<InputEvent>& Event, int Index)
{
    if (!Event->is_pressed() || Event->is_echo()) return;
    const auto& Item = Items.at(Index);
    if (Item.Row->is_disabled()) return;
    Ref<InputEventMouseButton> Click = Event;
    Vector2 Origin = Item.Pill->get_size() / 2;
    if (Click.is_valid() && Click->get_button_index() == MOUSE_BUTTON_LEFT)
        Origin = Click->get_position() - Item.Pill->get_position();
    else if (!Event->is_action_pressed("ui_accept"))
        return;
    Ui::Ripple(Item.Pill, Origin, Item.Glyph->get_modulate());
}

bool CfucNavigationRail::Arrange(float Value, double Delta)
{
    set_custom_minimum_size({ Value, 0 });
    constexpr float Range = Ui::NavigationRailExpandedWidth - Ui::NavigationRailCollapsedWidth;
    const float T = std::clamp((Value - Ui::NavigationRailCollapsedWidth) / Range, 0.F, 1.F);
    const float Fade = 2 * T - 1;
    const bool Wide = T >= .5F;
    const float Inset = 20 - 8 * T;
    const Vector2 Bounds(Value - 2 * Inset, Ui::NavigationRailPillHeight + (Ui::NavigationRailItemHeight - Ui::NavigationRailPillHeight) * T);
    Scroll->Content->add_theme_constant_override("separation", std::lround(4 * (1 - T)));
    bool Moving = false;
    for (auto& Item : Items)
    {
        auto* Row = Item.Row;
        const float Target = String(Row->get_meta("destination")) == GetSelectedId() ? 1.F : 0.F;
        const float Selection = Item.Selection.Sample(Target, Delta, Ui::NavigationRailDuration, Ui::Curve::Spatial);
        const float Amount = std::clamp(Selection, 0.F, 1.F);
        const float Layer = Row->is_disabled() ? 0.F : Row->is_pressed() ? .12F : Row->is_hovered() ? .08F : 0.F;
        const float Emphasis = Item.Emphasis.Sample(Layer, Delta, .1F);
        Moving |= Selection != Target || Emphasis != Layer;

        Item.Pill->set_position({ Inset, 2 - 2 * T });
        Item.Pill->set_size(Bounds);
        Item.Indicator->set_size({ Bounds.x * Amount, Bounds.y });
        Item.Indicator->set_position({ (1 - Amount) * Bounds.x / 2, 0 });
        Item.Indicator->set_self_modulate(Ui::Alpha(Ui::SecondaryContainer, Amount));
        const Color Ink = Ui::OnSurfaceVariant.lerp(Ui::OnSecondaryContainer, Amount);
        Item.Layer->set_self_modulate(Ui::Alpha(Ink, Emphasis));
        Item.Glyph->set_modulate(Ink);
        Item.Glyph->set_position({ 36, 6 + 10 * T });

        float Leading = 72;
        if (Item.Badge)
        {
            const bool Small = Item.Badge->GetVariant() == "small";
            Item.Badge->set_position(Small ? Vector2(54, 6 + 10 * T) : Vector2(48, 10 * T));
            Leading = std::max(Leading, Item.Badge->get_position().x + Item.Badge->get_size().x + 8);
        }
        auto* Caption = Item.Caption;
        Caption->set_modulate(Ui::Alpha(Color(1, 1, 1), Fade * Fade));
        Caption->add_theme_color_override("font_color", Wide ? Ink : Ui::OnSurfaceVariant.lerp(Ui::OnSurface, Amount));
        Caption->set_position(Wide ? Vector2(Leading, 16) : Vector2(4, 38));
        Caption->set_size(Wide ? Vector2(std::max(0.F, Value - Leading - 24), 24) : Vector2(Ui::NavigationRailCollapsedWidth - 8, 16));
        Caption->set_horizontal_alignment(Wide ? HORIZONTAL_ALIGNMENT_LEFT : HORIZONTAL_ALIGNMENT_CENTER);
        Caption->add_theme_font_size_override("font_size", Wide ? 14 : 12);
    }
    return Moving;
}

} // namespace CspDiscordRpcGdCpp
