#pragma once

#include "CfucButton.h"
#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CfucTooltip final : public godot::PanelContainer
{
    GDCLASS(CfucTooltip, godot::PanelContainer)
#include "Ui/Generated/CfucTooltip.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    godot::Label* Heading = nullptr;
    godot::Label* Body = nullptr;
    CfucButton* Action = nullptr;
    Ui::Motion<float> Reveal;
    void Activate();

public:
    void _process(double Delta) override;
    void _notification(int What);
};

} // namespace CspDiscordRpcGdCpp
