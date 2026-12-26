#include "CspSettings.h"

#include "godot_cpp/classes/grid_container.hpp"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CspSettings::_bind_methods()
{
    BindContract();
}

void CspSettings::_ready()
{
    if (Built) return;
    auto* Grid = Ui::Add<GridContainer>(this, "Properties", true);
    Grid->set_columns(2);
    Grid->add_theme_constant_override("h_separation", Ui::AppGap);
    Grid->add_theme_constant_override("v_separation", Ui::AppGap);
    Ui::Caption(Grid, "Interface Language");
    PartLocale = Ui::Add<CfucExposedDropdownMenu>(Grid, "InterfaceLanguage", true);
    PartLocale->Field->Editor->set_accessibility_name("Interface Language");
    Ui::Caption(Grid, "CLIPStudioCommon Root Path", true)->set_custom_minimum_size({ 206, 0 });
    PartPath = Ui::Add<CfucTextField>(Grid, "ClipStudioCommonRootPath", true);
    PartPath->Editor->set_accessibility_name("CLIPStudioCommon Root Path");
    Ui::Caption(Grid, "Window Close Action");
    auto* Row = Ui::Add<HBoxContainer>(Grid, "CloseAction", true);
    Row->add_theme_constant_override("separation", Ui::AppSmall);
    for (bool Quit : { false, true })
    {
        auto* Radio = Ui::Add<CfucRadioButton>(Row, Quit ? "CloseApplication" : "MinimizeToSystemTray");
        (Quit ? PartQuit : PartTray) = Radio;
        Radio->connect("gui_input", callable_mp(this, &CspSettings::RadioKey).bind(Quit));
        auto* Label = Ui::Caption(Row, Quit ? "Close" : "Minimize to System Tray", false);
        Label->set_mouse_filter(MOUSE_FILTER_STOP);
        Label->set_default_cursor_shape(CURSOR_POINTING_HAND);
        Label->connect("gui_input", callable_mp(this, &CspSettings::LabelInput).bind(Quit));
    }
    ConnectParts();
    Built = true;
    Refresh();
}

void CspSettings::Refresh()
{
    ApplyInputs();
    PartTray->set_focus_mode(GetQuit() ? FOCUS_CLICK : FOCUS_ALL);
    PartQuit->set_focus_mode(GetQuit() ? FOCUS_ALL : FOCUS_CLICK);
}

void CspSettings::RadioKey(const Ref<InputEvent>& Event, bool Quit)
{
    Ref<InputEventKey> K = Event;
    if (K.is_null() || !K->is_pressed()) return;
    if (K->get_keycode() == KEY_UP || K->get_keycode() == KEY_DOWN || K->get_keycode() == KEY_LEFT || K->get_keycode() == KEY_RIGHT)
    {
        auto* Target = Quit ? PartTray : PartQuit;
        if (!Target->is_disabled())
        {
            Target->_pressed();
            Target->grab_focus();
        }
        accept_event();
    }
}

void CspSettings::LabelInput(const Ref<InputEvent>& Event, bool Quit)
{
    Ref<InputEventMouseButton> Click = Event;
    if (Click.is_valid() && Click->get_button_index() == MOUSE_BUTTON_LEFT && Click->is_pressed()) (Quit ? PartQuit : PartTray)->_pressed();
}

} // namespace CspDiscordRpcGdCpp
