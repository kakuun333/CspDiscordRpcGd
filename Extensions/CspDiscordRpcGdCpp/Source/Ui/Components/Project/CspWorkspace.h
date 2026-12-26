#pragma once

#include "../Standard/CfucNavigationRail.h"
#include "../Standard/CfucScrollView.h"
#include "../Standard/CfucTooltip.h"
#include "CspStatusBar.h"
#include "CspTitleBar.h"
#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CspWorkspace final : public godot::VBoxContainer
{
    GDCLASS(CspWorkspace, godot::VBoxContainer)
#include "Ui/Generated/CspWorkspace.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    uint64_t LastHint = 0;
    uint64_t PinnedHint = 0;
    double HoverTime = 0;
    bool Suppressed = false;
    bool Keyboard = false;

public:
    void _process(double Delta) override;
    void _input(const godot::Ref<godot::InputEvent>& Event) override;

public:
    godot::VBoxContainer* Pages = nullptr;
    CspTitleBar* Title() const { return PartTitle; }
    CspStatusBar* Status() const { return PartStatus; }
    void ToggleHint(godot::Control* Anchor);
    void ResetScroll() { PartScroll->Reset(); }
    void _draw() override;
};

} // namespace CspDiscordRpcGdCpp
