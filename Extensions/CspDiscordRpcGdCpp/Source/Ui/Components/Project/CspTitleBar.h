#pragma once

#include "../Standard/CfucIconButton.h"
#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CspTitleBar final : public godot::PanelContainer
{
    GDCLASS(CspTitleBar, godot::PanelContainer)
#include "Ui/Generated/CspTitleBar.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();

public:
    godot::Label* DragArea = nullptr;
};

} // namespace CspDiscordRpcGdCpp
