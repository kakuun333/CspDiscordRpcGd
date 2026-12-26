#pragma once

#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CfucScrollbar final : public godot::Control
{
    GDCLASS(CfucScrollbar, godot::Control)
#include "Ui/Generated/CfucScrollbar.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    bool Dragging = false, Hovered = false, Wheeling = false;
    float Grab = 0;
    Ui::Motion<float> Thickness, Emphasis;
    Ui::Motion<godot::Color> Tint;
    float Thumb() const;
    void Hover(bool Value)
    {
        Hovered = Value;
        queue_redraw();
    }
    void Request(float Value);

public:
    bool IsDragging() const { return Dragging; }
    bool IsDirectInput() const { return Dragging || Wheeling; }
    bool KeepFocus = false;
    void _gui_input(const godot::Ref<godot::InputEvent>& Event) override;
    void _process(double) override { queue_redraw(); }
    void _draw() override;
    void _notification(int What);
};

} // namespace CspDiscordRpcGdCpp
