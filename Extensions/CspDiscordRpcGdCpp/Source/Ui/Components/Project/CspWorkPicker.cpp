#include "CspWorkPicker.h"

#include "CspWorkTile.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CspWorkPicker::_bind_methods()
{
    BindContract();
}

void CspWorkPicker::_ready()
{
    if (Built) return;
    add_theme_constant_override("separation", Ui::AppGap);
    PartQuery = memnew(CfucSearch);
    PartQuery->set_name("Search");
    PartQuery->set_h_size_flags(SIZE_EXPAND_FILL);
    PartQuery->add_theme_color_override("search_surface", Ui::WorkSearch);
    add_child(PartQuery);
    PartGrid = memnew(CfucGridView);
    PartGrid->set_name("WorkGrid");
    PartGrid->SetItems(GetWorks());
    PartGrid->SetItemFactory(callable_mp(this, &CspWorkPicker::Tile));
    PartGrid->set_v_size_flags(SIZE_EXPAND_FILL);
    add_child(PartGrid);
    Empty = Ui::Caption(this, "No works match the current search.", true, Ui::OnSurfaceVariant);
    Empty->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
    ConnectParts();
    Built = true;
    Refresh();
}

void CspWorkPicker::Refresh()
{
    ApplyInputs();
    Empty->set_visible(GetEmpty());
}
Control* CspWorkPicker::Tile(Dictionary Item, int Index)
{
    auto* Result = memnew(CspWorkTile);
    Result->SetCaption(Item["label"]);
    String Source = Item.get("thumbnail", "");
    if (!Source.is_empty()) Result->SetSource(Source);
    return Result;
}

} // namespace CspDiscordRpcGdCpp
