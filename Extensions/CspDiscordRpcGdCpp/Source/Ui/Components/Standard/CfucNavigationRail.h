#pragma once

#include "CfucBadge.h"
#include "CfucIconButton.h"
#include "CfucScrollView.h"
#include "Ui/Styling/Ui.h"
#include "godot_cpp/classes/panel.hpp"
#include <vector>

namespace CspDiscordRpcGdCpp
{

class CfucNavigationRail final : public godot::Control
{
    GDCLASS(CfucNavigationRail, godot::Control)
#include "Ui/Generated/CfucNavigationRail.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    CfucIconButton* Menu = nullptr;
    CfucScrollView* Scroll = nullptr;
    godot::Array Previous;
    Ui::Motion<float> Width;
    struct Destination
    {
        godot::Button* Row;
        godot::Panel* Pill;
        godot::Panel* Indicator;
        godot::Panel* Layer;
        godot::TextureRect* Glyph;
        godot::Label* Caption;
        CfucBadge* Badge = nullptr;
        Ui::Motion<float> Selection, Emphasis;
    };
    std::vector<Destination> Items;
    void Wake() { set_process(true); }
    void Press(const godot::Ref<godot::InputEvent>& Event, int Index);
    void Select(int Index);
    void Toggle();
    bool Arrange(float Value, double Delta);

public:
    void _process(double Delta) override;
    void _draw() override;
};

} // namespace CspDiscordRpcGdCpp
