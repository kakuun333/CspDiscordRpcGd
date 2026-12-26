#pragma once

#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CspStatusBar final : public godot::PanelContainer
{
    GDCLASS(CspStatusBar, godot::PanelContainer)
#include "Ui/Generated/CspStatusBar.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    godot::PanelContainer* Dot = nullptr;
    godot::Label* Caption = nullptr;
};

} // namespace CspDiscordRpcGdCpp
