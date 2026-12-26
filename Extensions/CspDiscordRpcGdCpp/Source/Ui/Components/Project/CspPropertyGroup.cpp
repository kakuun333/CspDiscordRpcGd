#include "CspPropertyGroup.h"

#include "godot_cpp/classes/grid_container.hpp"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CspPropertyGroup::_bind_methods()
{
    BindContract();
}

void CspPropertyGroup::_ready()
{
    if (Built) return;
    add_theme_constant_override("separation", Ui::AppGap);
    auto* Header = Ui::Add<HBoxContainer>(this, "Header", true);
    Header->add_theme_constant_override("separation", Ui::AppGap);
    PartToggle = Ui::Add<CfucIconButton>(Header, "Toggle");
    Heading = Ui::Caption(Header, "", false);
    PartWarning = Ui::Add<CfucIconButton>(Header, "Warning");
    PartWarning->add_theme_color_override("icon_color", Ui::AppWarning);
    Fields = Ui::Inset(this, 0, 0);
    Fields->add_theme_constant_override("margin_left", 24);
    auto* Grid = Ui::Add<GridContainer>(Fields, "Fields", true);
    Grid->set_columns(2);
    Grid->add_theme_constant_override("h_separation", Ui::AppGap);
    Grid->add_theme_constant_override("v_separation", Ui::AppGap);
    First = Ui::Caption(Grid, "");
    First->set_custom_minimum_size({ 166, 0 });
    PartFirst = Ui::Add<CfucTextField>(Grid, "First", true);
    Second = Ui::Caption(Grid, "");
    PartSecond = Ui::Add<CfucTextField>(Grid, "Second", true);
    ConnectParts();
    Built = true;
    Refresh();
}

void CspPropertyGroup::Refresh()
{
    ApplyInputs();
    Heading->set_text(GetTitle());
    PartWarning->set_visible(!GetWarning().is_empty());
    Fields->set_visible(GetExpanded());
    First->set_text(GetFirstLabel());
    Second->set_text(GetSecondLabel());
    PartFirst->Editor->set_accessibility_name(GetFirstLabel());
    PartSecond->Editor->set_accessibility_name(GetSecondLabel());
}

} // namespace CspDiscordRpcGdCpp
