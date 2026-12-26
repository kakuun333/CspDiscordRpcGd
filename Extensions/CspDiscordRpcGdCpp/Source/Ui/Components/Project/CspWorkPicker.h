#pragma once

#include "../Standard/CfucGridView.h"
#include "../Standard/CfucSearch.h"
#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CspWorkPicker final : public godot::VBoxContainer
{
    GDCLASS(CspWorkPicker, godot::VBoxContainer)
#include "Ui/Generated/CspWorkPicker.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    godot::Label* Empty = nullptr;
    godot::Control* Tile(godot::Dictionary Item, int Index);
};

} // namespace CspDiscordRpcGdCpp
