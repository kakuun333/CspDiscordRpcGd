#include "CfucExposedDropdownMenu.h"

#include "godot_cpp/classes/canvas_layer.hpp"
#include "godot_cpp/classes/viewport.hpp"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucExposedDropdownMenu::_bind_methods()
{
    BindContract();
}

void CfucExposedDropdownMenu::_ready()
{
    if (Built) return;
    set_custom_minimum_size({ 280, Ui::TextFieldHeight });
    set_v_size_flags(SIZE_SHRINK_CENTER);
    set_h_size_flags(SIZE_EXPAND_FILL);
    Field = Ui::Add<CfucTextField>(this, "Anchor");
    Field->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    Field->Editor->connect("gui_input", callable_mp(this, &CfucExposedDropdownMenu::AnchorInput));
    Field->connect("value_changed", callable_mp(this, &CfucExposedDropdownMenu::FilterChanged));
    Leading = Ui::Add<TextureRect>(this, "Leading");
    Leading->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    Leading->set_position({ 16, 16 });
    Leading->set_size({ 24, 24 });
    Leading->set_mouse_filter(MOUSE_FILTER_IGNORE);
    auto* ToggleArea = Ui::Add<Button>(this, "Toggle");
    Ui::EmptyButton(ToggleArea);
    ToggleArea->set_focus_mode(FOCUS_NONE);
    ToggleArea->set_clip_contents(true);
    ToggleArea->set_anchors_and_offsets_preset(PRESET_TOP_RIGHT);
    ToggleArea->set_offset(SIDE_LEFT, -48);
    ToggleArea->set_offset(SIDE_TOP, 4);
    ToggleArea->set_offset(SIDE_BOTTOM, 52);
    ToggleArea->connect("pressed", callable_mp(this, &CfucExposedDropdownMenu::Toggle));
    Arrow = Ui::Add<TextureRect>(ToggleArea, "Arrow");
    Arrow->set_mouse_filter(MOUSE_FILTER_IGNORE);
    Arrow->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    Arrow->set_texture(Ui::Texture("@/icons/arrow-drop-down.svg"));
    Arrow->set_position({ 12, 12 });
    Arrow->set_size({ 24, 24 });
    Arrow->set_pivot_offset({ 12, 12 });
    auto* Layer = memnew(CanvasLayer);
    Layer->set_layer(5);
    add_child(Layer);
    Menu = memnew(CfucVerticalMenu);
    Menu->Anchor = this;
    Menu->SetOpen(false);
    Menu->set_name("Options");
    Layer->add_child(Menu);
    Menu->connect("item_activated", callable_mp(this, &CfucExposedDropdownMenu::Select));
    Menu->connect("dismissed", callable_mp(this, &CfucExposedDropdownMenu::Dismiss));

    Built = true;
    Refresh();
}

void CfucExposedDropdownMenu::Refresh()
{
    if (GetDisabled())
    {
        Open = false;
        Filter = "";
    }
    bool Editable = GetMode() == "editable";
    Array Options;
    String Text, Icon;
    for (int I = 0; I < GetItems().size(); ++I)
    {
        Dictionary Item = GetItems()[I];
        String Label = Item["label"];
        if (String(Item["id"]) == GetSelectedId())
        {
            Text = Editable ? Label : tr(Label);
            Icon = Item.get("icon", "");
        }
        if (Filter.is_empty() || Label.findn(Filter) >= 0) Options.push_back(Item);
    }
    if (Options.is_empty()) Options.push_back(Ui::Record({
        { "id",       ""             },
        { "label",    GetEmptyText() },
        { "disabled", true           }
 }));
    Leading->set_visible(!Icon.is_empty());
    if (Leading->get_meta("asset", String("")) != Icon)
    {
        Leading->set_meta("asset", Icon);
        Leading->set_texture(Ui::Texture(Icon));
    }
    Leading->set_modulate(Icon.ends_with(".png") ? Color(1, 1, 1) : Ui::OnSurfaceVariant);
    Field->SetInsets(Icon.is_empty() ? 0 : 36, 40);
    Field->SetLabel(GetLabel());
    Field->SetReadOnly(!Editable);
    Field->SetDisabled(GetDisabled());
    Field->SetValue(Editable && Open ? Filter : Text);
    Field->Editor->set_clip_contents(true);
    Field->Editor->set_accessibility_description(tr(Open ? "Expanded" : "Collapsed"));
    Arrow->set_modulate(Ui::Alpha(Ui::OnSurfaceVariant, GetDisabled() ? .38F : 1));
    Menu->Editable = Editable;
    Menu->Selected = GetSelectedId();
    Menu->SetAccessibleName(GetLabel());
    Menu->SetItems(Options);
    Menu->SetOpen(Open);
    set_process(true);
    _process(0);
}

void CfucExposedDropdownMenu::_notification(int What)
{
    if (What == NOTIFICATION_TRANSLATION_CHANGED && Built) Refresh();
}

void CfucExposedDropdownMenu::_exit_tree()
{
    if (Built) Dismiss();
}

void CfucExposedDropdownMenu::_process(double Delta)
{
    float Target = Open ? 180 : 0;
    float Angle = Rotation.Sample(Target, Delta, Ui::ExposedDropdownMenuDuration, Ui::Curve::Spatial);
    Arrow->set_rotation_degrees(Angle);
    set_process(Angle != Target);
}

void CfucExposedDropdownMenu::Toggle()
{
    if (GetDisabled()) return;
    Field->Editor->grab_focus();
    if (GetMode() == "read_only")
    {
        Vector2 Origin = Field->Editor->get_local_mouse_position();
        if (!Rect2(Vector2(), Field->Editor->get_size()).has_point(Origin) || Field->Editor->has_focus(true)) Origin = Field->Editor->get_size() / 2;
        Ui::Ripple(Field->Editor, Origin, Ui::Primary);
    }
    Open = !Open;
    Filter = "";
    Refresh();
}

void CfucExposedDropdownMenu::Dismiss()
{
    if (!Open) return;
    Open = false;
    Filter = "";
    Refresh();
}

void CfucExposedDropdownMenu::FilterChanged(String Value)
{
    if (GetDisabled() || GetMode() != "editable") return;
    Open = true;
    Filter = Value;
    Refresh();
}

void CfucExposedDropdownMenu::Select(String Id)
{
    if (!Open || GetDisabled()) return;
    Dismiss();
    Field->Editor->grab_focus();
    if (Id != GetSelectedId()) emit_signal("selected_id_changed", Id);
}

void CfucExposedDropdownMenu::AnchorInput(const Ref<InputEvent>& Event)
{
    Ref<InputEventMouseButton> Click = Event;
    if (Click.is_valid() && Click->get_button_index() == MOUSE_BUTTON_LEFT && Click->is_pressed() && (GetMode() == "read_only" || !Open)) Toggle();
}

void CfucExposedDropdownMenu::_input(const Ref<InputEvent>& Event)
{
    if (!Built || Open || GetDisabled() || !Field->Editor->has_focus()) return;
    Ref<InputEventKey> K = Event;
    if (K.is_null() || !K->is_pressed() || K->is_echo()) return;
    auto Key = K->get_keycode();
    if (Key == KEY_DOWN || Key == KEY_UP || Key == KEY_ENTER || (Key == KEY_SPACE && GetMode() == "read_only"))
    {
        Toggle();
        Menu->Move(Key == KEY_UP ? -1 : 1, true);
        get_viewport()->set_input_as_handled();
    }
}

} // namespace CspDiscordRpcGdCpp
