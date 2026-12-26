#include "CfucGridView.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucGridView::_bind_methods()
{
    BindContract();
    godot::ClassDB::bind_method(godot::D_METHOD("set_item_factory", "factory"), &CfucGridView::SetItemFactory);
}

void CfucGridView::_ready()
{
    if (Built) return;
    set_focus_mode(FOCUS_ALL);
    set_clip_contents(true);
    Scroll = Ui::Add<CfucScrollView>(this, "Scroll");
    Scroll->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    Scroll->SetScrollbarVisibility("auto");
    Scroll->KeepEditorFocus();
    Space = Ui::Add<Control>(Scroll->Content, "Cells", true, true);
    connect("resized", callable_mp(this, &CfucGridView::Arrange));

    Built = true;
    Refresh();
}

void CfucGridView::Refresh()
{
    set_accessibility_name(GetAccessibleName());
    if (Previous != GetItems())
    {
        Previous = GetItems();
        FocusIndex = 0;
        SetItemFactory(Factory);
        return;
    }
    Arrange();
}

void CfucGridView::SetItemFactory(Callable Next)
{
    Factory = Next;
    if (!Space) return;
    Paint.clear();
    while (Space->get_child_count())
    {
        auto* Node = Space->get_child(0);
        Space->remove_child(Node);
        Node->queue_free();
    }
    PreviousY = -1;
    if (Built) Arrange();
}

void CfucGridView::_notification(int What)
{
    if (What == NOTIFICATION_FOCUS_ENTER || What == NOTIFICATION_FOCUS_EXIT) Arrange();
    if (What == NOTIFICATION_ACCESSIBILITY_UPDATE) DisplayServer::get_singleton()->accessibility_update_set_role(get_accessibility_element(), DisplayServer::ROLE_LIST);
}

void CfucGridView::Decorate(Button* Cell, int Index, float Delta)
{
    Dictionary Entry = Previous[Index];
    bool Selected = GetSelectedIds().has(Entry["id"]);
    bool Focus = Index == FocusIndex && has_focus(true);
    auto& StatePaint = Paint[Index];
    Color Background = Selected ? Ui::SecondaryContainer : Ui::SurfaceContainer;
    Color Foreground = Selected ? Ui::OnSecondaryContainer : Ui::OnSurface;
    Color Fill = StatePaint.Fill.Sample(Background, Delta, Ui::GridViewDuration, Ui::Curve::FastEffects);
    Color Ink = StatePaint.Ink.Sample(Foreground, Delta, Ui::GridViewDuration, Ui::Curve::FastEffects);
    StatePaint.Changing = Fill != Background || Ink != Foreground;
    for (auto State : { "normal", "hover", "pressed" })
    {
        float A = String(State) == "normal" ? 0 : String(State) == "hover" ? .08F
                                                                           : .12F;
        Cell->add_theme_stylebox_override(State, Ui::Box(A ? Fill.blend(Ui::Alpha(Ink, A)) : Fill, Ui::GridViewRadius, Focus ? 2 : 0, Ui::Primary));
        Cell->add_theme_color_override(String("font_") + (A ? String(State) + "_" : "") + "color", Ink);
    }
    Cell->set_accessibility_description(Selected ? "Selected" : "");
    if (Index == FocusIndex) set_accessibility_description(String(Entry["label"]) + (Selected ? " Selected" : ""));
}

void CfucGridView::Arrange()
{
    if (!Built || !Space) return;
    float Pitch = std::max(1.F, GetItemHeight() + GetRowGap());
    Columns = GetColumns() > 0 ? GetColumns() : std::max(1, int((get_size().x + GetColumnGap()) / std::max(1.F, GetMinItemWidth() + GetColumnGap())));
    Width = std::max(0.F, (get_size().x + GetColumnGap()) / Columns - GetColumnGap());
    int Rows = (Previous.size() + Columns - 1) / Columns;
    float Height = std::max(0.F, Rows * Pitch - GetRowGap());
    Space->set_custom_minimum_size({ 0, Height });
    PreviousY = std::min(Scroll->Viewport->get_v_scroll(), std::max(0, int(Height - get_size().y)));
    // Realize only the viewport plus one buffer row on either side.
    int First = std::max(0, int(PreviousY / Pitch) - 1) * Columns, Last = std::min(int(Previous.size()), (int(std::ceil((PreviousY + get_size().y) / Pitch)) + 1) * Columns);
    for (int I = Space->get_child_count() - 1; I >= 0; --I)
    {
        auto* Old = Space->get_child(I);
        int Index = Old->get_meta("index");
        if (Index < First || Index >= Last)
        {
            Paint.erase(Index);
            Space->remove_child(Old);
            Old->queue_free();
        }
    }
    for (int Index = First; Index < Last; ++Index)
    {
        String Name = "Cell" + String::num_int64(Index);
        auto* Cell = Object::cast_to<Button>(Space->get_node_or_null(NodePath(Name)));
        if (!Cell)
        {
            Dictionary Entry = Previous[Index];
            Cell = Ui::Add<Button>(Space, Name);
            Ui::EmptyButton(Cell);
            Cell->set_clip_contents(true);
            Cell->set_clip_text(true);
            Cell->set_focus_mode(FOCUS_NONE);
            Cell->set_meta("index", Index);
            Cell->set_accessibility_name(Entry["label"]);
            Cell->connect("pressed", callable_mp(this, &CfucGridView::Activate).bind(Index));
            Control* Body = Factory.is_valid() ? Object::cast_to<Control>(static_cast<Object*>(Factory.call(Entry, Index))) : nullptr;
            if (Body)
            {
                Body->set_name("Item");
                Body->set_mouse_behavior_recursive(MOUSE_BEHAVIOR_DISABLED);
                Cell->add_child(Body);
                Body->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
            }
            else
                Cell->set_text(Entry["label"]);
        }
        Cell->set_position({ (Index % Columns) * (Width + GetColumnGap()), (Index / Columns) * Pitch });
        Cell->set_size({ Width, GetItemHeight() });
        Decorate(Cell, Index);
    }
}

void CfucGridView::_process(double Delta)
{
    if (!Built || !is_visible_in_tree()) return;
    if (PreviousY != Scroll->Viewport->get_v_scroll()) Arrange();
    for (int I = 0; I < Space->get_child_count(); ++I)
    {
        auto* Cell = Object::cast_to<Button>(Space->get_child(I));
        int Index = Cell->get_meta("index");
        if (Paint.at(Index).Changing) Decorate(Cell, Index, Delta);
    }
}

void CfucGridView::Activate(int Index)
{
    if (Index < 0 || Index >= Previous.size()) return;
    FocusIndex = Index;
    grab_focus(!has_focus(true));
    Arrange();
    Array Next = GetSelectedIds().duplicate();
    String Id = Dictionary(Previous[Index])["id"];
    if (GetSelectionMode() == "single")
    {
        if (Next.size() == 1 && Next.has(Id)) return;
        Next = Array::make(Id);
    }
    else if (Next.has(Id))
        Next.erase(Id);
    else
        Next.push_back(Id);
    emit_signal("selected_ids_changed", Next);
}

void CfucGridView::Reveal()
{
    float Top = FocusIndex / Columns * (GetItemHeight() + GetRowGap()), Y = Scroll->Viewport->get_v_scroll();
    if (Top < Y)
        Scroll->Viewport->set_v_scroll(Top);
    else if (Top + GetItemHeight() > Y + get_size().y)
        Scroll->Viewport->set_v_scroll(Top + GetItemHeight() - get_size().y);
    Arrange();
}

void CfucGridView::_gui_input(const Ref<InputEvent>& Event)
{
    Ref<InputEventKey> KeyEvent = Event;
    if (KeyEvent.is_null() || !KeyEvent->is_pressed() || Previous.is_empty()) return;
    int Step = std::max(1, int(get_size().y / std::max(1.F, GetItemHeight() + GetRowGap()))) * Columns;
    switch (KeyEvent->get_keycode())
    {
        case KEY_LEFT:     --FocusIndex; break;
        case KEY_RIGHT:    ++FocusIndex; break;
        case KEY_UP:       FocusIndex -= Columns; break;
        case KEY_DOWN:     FocusIndex += Columns; break;
        case KEY_PAGEUP:   FocusIndex -= Step; break;
        case KEY_PAGEDOWN: FocusIndex += Step; break;
        case KEY_HOME:     FocusIndex = 0; break;
        case KEY_END:      FocusIndex = Previous.size() - 1; break;
        case KEY_ENTER:
        case KEY_KP_ENTER:
        case KEY_SPACE:
            if (!KeyEvent->is_echo()) Activate(FocusIndex);
            break;
        default: return;
    }
    FocusIndex = std::clamp(FocusIndex, 0, int(Previous.size()) - 1);
    Reveal();
    accept_event();
}

} // namespace CspDiscordRpcGdCpp
