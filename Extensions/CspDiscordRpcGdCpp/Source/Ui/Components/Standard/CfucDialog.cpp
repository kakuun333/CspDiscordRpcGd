#include "CfucDialog.h"

#include "godot_cpp/classes/viewport.hpp"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucDialog::_bind_methods()
{
    BindContract();
    ClassDB::bind_method(D_METHOD("get_content"), &CfucDialog::GetContent);
}

void CfucDialog::_ready()
{
    if (Built) return;
    set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    set_mouse_filter(MOUSE_FILTER_STOP);
    Scrim = Ui::Add<ColorRect>(this, "Scrim");
    Scrim->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    Scrim->set_color(Ui::AppScrim);
    Scrim->connect("gui_input", callable_mp(this, &CfucDialog::OnBackdrop));
    Surface = Ui::Add<PanelContainer>(this, "Surface");
    Surface->set_mouse_filter(MOUSE_FILTER_STOP);
    auto* Column = Ui::Add<VBoxContainer>(Surface, "Column", true, true);
    Column->add_theme_constant_override("separation", 0);
    Header = Ui::Add<HBoxContainer>(Column, "Header", true);
    Header->add_theme_constant_override("separation", Ui::AppSmall);
    Close = Ui::Add<CfucIconButton>(Header, "Close");
    Close->SetIcon("@/icons/close.svg");
    Close->SetColor("standard");
    Title = Ui::Caption(Header, "", true, Ui::OnSurface, 24);
    Apply = Ui::Add<CfucButton>(Header, "Apply");
    Body = Ui::Add<CfucScrollView>(Column, "Body", true, true);
    Body->SetDirection("vertical");
    Body->SetScrollbarVisibility("auto");
    Body->Content->add_theme_constant_override("separation", 24);
    Message = Ui::Caption(Body->Content, "", true, Ui::OnSurfaceVariant);
    Message->set_clip_text(false);
    Message->set_max_lines_visible(-1);
    Message->set_text_overrun_behavior(TextServer::OVERRUN_NO_TRIMMING);
    Message->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
    Content = Ui::Add<VBoxContainer>(Body->Content, "Form", true, true);
    Content->add_theme_constant_override("separation", Ui::SpacingMedium);
    Actions = Ui::Add<HBoxContainer>(Column, "Actions", true);
    Actions->set_alignment(BoxContainer::ALIGNMENT_END);
    Actions->add_theme_constant_override("separation", Ui::AppSmall);
    Cancel = Ui::Add<CfucButton>(Actions, "Cancel");
    ConfirmButton = Ui::Add<CfucButton>(Actions, "Confirm");
    for (auto* Button : { Apply, Cancel, ConfirmButton })
        Button->SetColor("text");
    Close->connect("activated", callable_mp(this, &CfucDialog::Dismiss));
    Cancel->connect("activated", callable_mp(this, &CfucDialog::Dismiss));
    Apply->connect("activated", callable_mp(this, &CfucDialog::Confirm));
    ConfirmButton->connect("activated", callable_mp(this, &CfucDialog::Confirm));
    connect("resized", callable_mp(this, &CfucDialog::Layout));
    Body->Content->connect("minimum_size_changed", callable_mp(this, &CfucDialog::Layout));
    hide();
    Built = true;
    Refresh();
}

void CfucDialog::SetPreferredPanelSize(Vector2 Size)
{
    if (Size == PreferredPanelSize) return;
    PreferredPanelSize = Size;
    Layout();
}

void CfucDialog::Layout()
{
    if (!Built || !GetOpen()) return;
    Vector2 Area = get_size();
    bool Full = GetVariant() == "full_screen";
    // Basic dialogs default to the CFUC decision panel. A host can size its task surface.
    Vector2 Desired = PreferredPanelSize;
    if (Desired.x <= 0) Desired.x = 420;
    if (Desired.y <= 0) Desired.y = Body->Content->get_combined_minimum_size().y + ChromeHeight;
    const Vector2 Available = (Area - Vector2(2 * Margin, 2 * Margin)).max(Vector2());
    const Vector2 Size = Full ? Area : Desired.min(Available);
    Surface->set_size(Size);
    Surface->set_pivot_offset(Surface->get_size() / 2);
    Surface->set_position(((Area - Surface->get_size()) / 2).round());
    if (Full)
    {
        Body->set_h_size_flags(SIZE_SHRINK_CENTER);
        Body->set_custom_minimum_size({ std::clamp(Size.x - 48, 0.F, 608.F), 0 });
    }
    else
    {
        Body->set_h_size_flags(SIZE_EXPAND_FILL);
        Body->set_custom_minimum_size({});
    }
}

void CfucDialog::Refresh()
{
    bool Full = GetVariant() == "full_screen";
    const bool Opening = GetOpen() && !is_visible();
    auto Style = Ui::Box(Full ? Ui::Surface : Ui::SurfaceContainerHigh, Full ? 0 : 28);
    Style->set_content_margin_all(Full ? 8 : 24);
    Surface->add_theme_stylebox_override("panel", Style);
    Scrim->set_visible(!Full);
    Header->set_custom_minimum_size({ 0, Full ? 64.F : HeaderHeight });
    Actions->set_custom_minimum_size({ 0, ActionHeight });
    Actions->set_visible(!Full);
    Close->set_visible(Full);
    Apply->set_visible(Full);
    Title->set_text(GetTitle());
    Title->add_theme_font_size_override("font_size", Full ? 22 : 24);
    Message->set_text(GetText());
    Message->set_visible(!GetText().is_empty());
    set_accessibility_name(tr(GetTitle()));
    set_accessibility_description(tr(GetText()));
    Close->SetLabel(GetDismissLabel());
    Cancel->SetLabel(GetDismissLabel());
    for (auto* Button : { Apply, ConfirmButton })
    {
        Button->SetLabel(GetConfirmLabel());
        Button->set_disabled(GetConfirmDisabled());
    }
    set_visible(GetOpen());
    if (!GetOpen()) return RestoreFocus();
    Layout();
    if (Opening)
    {
        auto* Previous = get_viewport()->gui_get_focus_owner();
        if (Previous && !is_ancestor_of(Previous)) Opener = Previous->get_instance_id();
        if (Full)
            Close->grab_focus();
        else
            Cancel->grab_focus();
    }
}

void CfucDialog::RestoreFocus()
{
    if (!Opener) return;
    auto* Owner = Object::cast_to<Control>(ObjectDB::get_instance(Opener));
    Opener = 0;
    if (Owner && Owner->is_visible_in_tree() && Owner->get_focus_mode_with_override() != FOCUS_NONE) Owner->grab_focus();
}

void CfucDialog::_notification(int What)
{
    if (What == NOTIFICATION_ACCESSIBILITY_UPDATE)
        DisplayServer::get_singleton()->accessibility_update_set_role(get_accessibility_element(), DisplayServer::ROLE_DIALOG);
}

void CfucDialog::Dismiss()
{
    if (GetOpen()) emit_signal("dismissed");
}

void CfucDialog::Confirm()
{
    if (GetOpen() && !GetConfirmDisabled()) emit_signal("confirmed");
}

void CfucDialog::OnBackdrop(const Ref<InputEvent>& Event)
{
    Ref<InputEventMouseButton> Click = Event;
    if (GetVariant() == "basic" && Click.is_valid() && Click->is_pressed() && Click->get_button_index() == MOUSE_BUTTON_LEFT)
    {
        accept_event();
        Dismiss();
    }
}

void CfucDialog::_input(const Ref<InputEvent>& Event)
{
    if (!Built || !GetOpen() || !is_visible_in_tree()) return;
    Ref<InputEventKey> Key = Event;
    if (Key.is_null() || !Key->is_pressed()) return;
    if (Key->get_keycode() == KEY_ESCAPE)
    {
        get_viewport()->set_input_as_handled();
        if (!Key->is_echo()) Dismiss();
    }
    else if (Key->get_keycode() == KEY_TAB)
    {
        auto* Focus = get_viewport()->gui_get_focus_owner();
        auto* Next = Focus ? (Key->is_shift_pressed() ? Focus->find_prev_valid_focus() : Focus->find_next_valid_focus()) : nullptr;
        if (!Next || !is_ancestor_of(Next))
        {
            if (GetVariant() == "basic")
                Cancel->grab_focus();
            else
                Close->grab_focus();
            get_viewport()->set_input_as_handled();
        }
    }
}

} // namespace CspDiscordRpcGdCpp
