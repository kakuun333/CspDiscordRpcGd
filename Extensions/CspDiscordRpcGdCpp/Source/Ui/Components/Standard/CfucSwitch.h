#pragma once

#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CfucSwitch final : public godot::BaseButton
{
    GDCLASS(CfucSwitch, godot::BaseButton)
#include "Ui/Generated/CfucSwitch.inc"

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
    Ui::Motion<float> Offset, Diameter;
    Ui::Motion<godot::Color> Track, Thumb;
    godot::Ref<godot::Texture2D> Glyph;
};

} // namespace CspDiscordRpcGdCpp
