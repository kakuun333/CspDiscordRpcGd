#include "CspHome.h"

#include "godot_cpp/classes/grid_container.hpp"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CspHome::_bind_methods()
{
    BindContract();
    godot::ClassDB::bind_method(godot::D_METHOD("get_group_slot"), &CspHome::GetGroupSlot);
}

void CspHome::_ready()
{
    if (Built) return;
    add_theme_constant_override("separation", Ui::AppGap);
    auto* Grid = Ui::Add<GridContainer>(this, "Properties", true);
    Grid->set_columns(2);
    Grid->add_theme_constant_override("h_separation", Ui::AppGap);
    Grid->add_theme_constant_override("v_separation", Ui::AppGap);
    auto Caption = [Grid](String Name)
    {auto* Label=Ui::Caption(Grid,Name);Label->set_custom_minimum_size({206,0}); };
    Caption("Discord Rich Presence");
    PartPresence = Ui::Add<CfucSwitch>(Grid, "DiscordRichPresence");
    Caption("Update Presence");
    PartUpdate = Ui::Add<CfucButton>(Grid, "UpdatePresence", true);
    Caption("CSP Icon");
    PartIcon = Ui::Add<CfucExposedDropdownMenu>(Grid, "CspIcon", true);
    PartIcon->Field->Editor->set_accessibility_name("CSP Icon");
    Caption("Rich Presence Text Language");
    PartLanguage = Ui::Add<CfucExposedDropdownMenu>(Grid, "RichPresenceTextLanguage", true);
    PartLanguage->Field->Editor->set_accessibility_name("Rich Presence Text Language");
    Caption("Choose CSP Work");
    PartBrowse = Ui::Add<CfucButton>(Grid, "ChooseCSPWork", true);
    Groups = Ui::Add<VBoxContainer>(this, "Groups", true);
    Groups->add_theme_constant_override("separation", Ui::AppGap);
    ConnectParts();
    Built = true;
    Refresh();
}

void CspHome::Refresh()
{
    PartBrowse->set_auto_translate_mode(GetWorkLabel() == "Browse" ? AUTO_TRANSLATE_MODE_INHERIT : AUTO_TRANSLATE_MODE_DISABLED);
    ApplyInputs();
}

} // namespace CspDiscordRpcGdCpp
