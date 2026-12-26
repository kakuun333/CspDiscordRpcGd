#pragma once

#include "CfucScrollView.h"
#include "Ui/Styling/Ui.h"
#include <map>

namespace CspDiscordRpcGdCpp
{

class CfucGridView final : public godot::Control
{
    GDCLASS(CfucGridView, godot::Control)
#include "Ui/Generated/CfucGridView.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    CfucScrollView* Scroll = nullptr;
    godot::Control* Space = nullptr;
    int Columns = 1, FocusIndex = 0;
    float Width = 0;
    int PreviousY = -1;
    godot::Callable Factory;
    godot::Array Previous;
    void Arrange();
    void Activate(int Index);
    struct CellPaint
    {
        Ui::Motion<godot::Color> Fill, Ink;
        bool Changing = false;
    };
    std::map<int, CellPaint> Paint;
    void Decorate(godot::Button* Cell, int Index, float Delta = 0);
    void Reveal();

public:
    void SetItemFactory(godot::Callable Next);
    void _process(double) override;
    void _gui_input(const godot::Ref<godot::InputEvent>& Event) override;
    void _notification(int What);
};

} // namespace CspDiscordRpcGdCpp
