#pragma once

#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CfucIconButton final : public godot::BaseButton
{
    GDCLASS(CfucIconButton, godot::BaseButton)
#include "Ui/Generated/CfucIconButton.inc"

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
    Ui::ButtonPaint Paint;
    godot::Ref<godot::Texture2D> Glyph;
    int Index = 1;
    godot::Vector2 SurfaceSize;
};

} // namespace CspDiscordRpcGdCpp
