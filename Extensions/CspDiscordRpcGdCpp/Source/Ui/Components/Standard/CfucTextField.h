#pragma once

#include "Ui/Styling/Ui.h"
#include "godot_cpp/classes/line_edit.hpp"

namespace CspDiscordRpcGdCpp
{

class CfucTextField final : public godot::Control
{
    GDCLASS(CfucTextField, godot::Control)
#include "Ui/Generated/CfucTextField.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();

public:
    godot::LineEdit* Editor = nullptr;
    void _draw() override;
    void _process(double) override { queue_redraw(); }
    void SetInsets(int Left, int Right);

private:
    int Leading = 0, Trailing = 0;
    godot::Label* Floating = nullptr;
    godot::Label* Message = nullptr;
    Ui::Motion<float> Float;
    void Propose(godot::String Value);
    void UpdateStyle();
};

} // namespace CspDiscordRpcGdCpp
