#pragma once

#include "CfucScrollView.h"
#include "Ui/Styling/Ui.h"
#include <vector>

namespace CspDiscordRpcGdCpp
{

class CfucVerticalMenu final : public godot::Control
{
    GDCLASS(CfucVerticalMenu, godot::Control)
#include "Ui/Generated/CfucVerticalMenu.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    CfucScrollView* List = nullptr;
    godot::Array Previous;
    int Active = -1;
    bool Keyboard = false, WasOpen = false;
    Ui::Motion<float> Scale, Opacity;
    void Press(int Index);
    void Activate(int Index);
    struct RowPaint
    {
        Ui::Motion<float> Layer;
        godot::Color Fill, Ink;
        bool Disabled = false;
    };
    std::vector<RowPaint> Paint;
    void PaintRows();
    void AdvanceFeedback(float Delta);
    void Align();

public:
    godot::Control* Anchor = nullptr;
    godot::String Selected;
    bool Editable = false;
    void Move(int Step, bool Boundary = false);
    void _process(double Delta) override;
    void _input(const godot::Ref<godot::InputEvent>& Event) override;
    void _draw() override;
    void _notification(int What);
};

} // namespace CspDiscordRpcGdCpp
