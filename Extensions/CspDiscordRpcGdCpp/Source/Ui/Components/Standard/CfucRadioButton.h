#pragma once

#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CfucRadioButton final : public godot::BaseButton
{
    GDCLASS(CfucRadioButton, godot::BaseButton)
#include "Ui/Generated/CfucRadioButton.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();

public:
    void _draw() override;
    void _pressed() override;
    void _process(double) override { queue_redraw(); }
    void _notification(int What);

private:
    Ui::Motion<float> Scale, Opacity;
};

} // namespace CspDiscordRpcGdCpp
