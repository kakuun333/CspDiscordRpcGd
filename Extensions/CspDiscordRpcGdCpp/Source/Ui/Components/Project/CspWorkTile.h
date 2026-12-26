#pragma once

#include "../Standard/CfucImage.h"
#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CspWorkTile final : public godot::VBoxContainer
{
    GDCLASS(CspWorkTile, godot::VBoxContainer)
#include "Ui/Generated/CspWorkTile.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    godot::Label* Caption = nullptr;
};

} // namespace CspDiscordRpcGdCpp
