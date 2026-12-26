#pragma once

#include "CfucTextField.h"
#include "CfucVerticalMenu.h"
#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CfucExposedDropdownMenu final : public godot::Control
{
    GDCLASS(CfucExposedDropdownMenu, godot::Control)
#include "Ui/Generated/CfucExposedDropdownMenu.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    bool Open = false;
    godot::String Filter;
    CfucVerticalMenu* Menu = nullptr;
    godot::TextureRect* Arrow = nullptr;
    godot::TextureRect* Leading = nullptr;
    Ui::Motion<float> Rotation;
    void Toggle();
    void Dismiss();
    void FilterChanged(godot::String Value);
    void Select(godot::String Id);
    void AnchorInput(const godot::Ref<godot::InputEvent>& Event);

public:
    CfucTextField* Field = nullptr;
    void _process(double Delta) override;
    void _exit_tree() override;
    void _notification(int What);
    void _input(const godot::Ref<godot::InputEvent>& Event) override;
};

} // namespace CspDiscordRpcGdCpp
