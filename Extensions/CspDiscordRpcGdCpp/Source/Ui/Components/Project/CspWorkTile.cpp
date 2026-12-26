#include "CspWorkTile.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CspWorkTile::_bind_methods()
{
    BindContract();
}

void CspWorkTile::_ready()
{
    if (Built) return;
    set_custom_minimum_size({ 0, Ui::CspWorkTileHeight });
    set_alignment(ALIGNMENT_CENTER);
    add_theme_constant_override("separation", 10);
    set_mouse_behavior_recursive(MOUSE_BEHAVIOR_DISABLED);
    PartThumbnail = memnew(CfucImage);
    PartThumbnail->SetWidth(160);
    PartThumbnail->SetHeight(160);
    PartThumbnail->set_h_size_flags(SIZE_SHRINK_CENTER);
    add_child(PartThumbnail);
    Caption = Ui::Caption(this, "");
    Caption->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    ConnectParts();
    Built = true;
    Refresh();
}

void CspWorkTile::Refresh()
{
    ApplyInputs();
    Caption->set_auto_translate_mode(GetCaption() == "Untitled Work" ? AUTO_TRANSLATE_MODE_INHERIT : AUTO_TRANSLATE_MODE_DISABLED);
    Caption->set_text(GetCaption());
}

} // namespace CspDiscordRpcGdCpp
