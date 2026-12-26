#include "CspTitleBar.h"

#include "godot_cpp/classes/os.hpp"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CspTitleBar::_bind_methods()
{
    BindContract();
}

void CspTitleBar::_ready()
{
    if (Built) return;
    set_custom_minimum_size({ 0, Ui::CspTitleBarHeight });
    auto Style = Ui::Box(Ui::SurfaceContainer);
    Style->set_content_margin(SIDE_LEFT, Ui::AppSmall);
    Style->set_content_margin(SIDE_RIGHT, Ui::AppSmall);
    add_theme_stylebox_override("panel", Style);
    auto* Row = Ui::Add<HBoxContainer>(this, "Actions", true);
    Row->add_theme_constant_override("separation", Ui::AppSmall);
    auto* Brand = Ui::Add<TextureRect>(Row, "Brand");
    Brand->set_texture(Ui::Texture("@project/icons/Icon.svg"));
    Brand->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    Brand->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
    Brand->set_custom_minimum_size({ 20, 20 });
    DragArea = Ui::Caption(Row, "CspDiscordRpcGd");
    DragArea->set_mouse_filter(MOUSE_FILTER_STOP);
    DragArea->set_v_size_flags(SIZE_EXPAND_FILL);
    PartMinimize = Ui::Add<CfucIconButton>(Row, "Minimize");
    PartMaximize = Ui::Add<CfucIconButton>(Row, "Maximize");
    PartClose = Ui::Add<CfucIconButton>(Row, "Close");
    if (OS::get_singleton()->get_name() == "macOS")
    {
        Row->move_child(PartClose, 0);
        Row->move_child(PartMinimize, 1);
        Row->move_child(PartMaximize, 2);
    }
    ConnectParts();
    Built = true;
    Refresh();
}

void CspTitleBar::Refresh()
{
    ApplyInputs();
}

} // namespace CspDiscordRpcGdCpp
