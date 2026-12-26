#pragma once

#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CfucBadge final : public godot::Control
{
    GDCLASS(CfucBadge, godot::Control)
#include "Ui/Generated/CfucBadge.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    godot::Label* Caption = nullptr;

public:
    void _draw() override;
};

} // namespace CspDiscordRpcGdCpp
