#pragma once

#include "../Standard/CfucDialog.h"
#include "CspWorkPicker.h"

namespace CspDiscordRpcGdCpp
{

class CspWorkDialog final : public godot::Control
{
    GDCLASS(CspWorkDialog, godot::Control)
#include "Ui/Generated/CspWorkDialog.inc"

public:
    void _ready() override;
    void _process(double Delta) override;
    CspWorkPicker* Picker() const { return PartPicker; }

protected:
    static void _bind_methods();

private:
    Ui::Motion<float> Fade, Zoom;
    void Refresh();
    void UpdateLayout();
    void Present(float Delta);
};

} // namespace CspDiscordRpcGdCpp
