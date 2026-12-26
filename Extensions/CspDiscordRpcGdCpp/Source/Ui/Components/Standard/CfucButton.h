#pragma once

#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CfucButton final : public godot::BaseButton
{
    GDCLASS(CfucButton, godot::BaseButton)
#include "Ui/Generated/CfucButton.inc"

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

    godot::Label* Caption = nullptr;
};

} // namespace CspDiscordRpcGdCpp
