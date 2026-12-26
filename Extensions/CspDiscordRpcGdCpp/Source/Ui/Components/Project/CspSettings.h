#pragma once

#include "../Standard/CfucExposedDropdownMenu.h"
#include "../Standard/CfucRadioButton.h"
#include "../Standard/CfucTextField.h"
#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CspSettings final : public godot::VBoxContainer
{
    GDCLASS(CspSettings, godot::VBoxContainer)
#include "Ui/Generated/CspSettings.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    void RadioKey(const godot::Ref<godot::InputEvent>& Event, bool Quit);
    void LabelInput(const godot::Ref<godot::InputEvent>& Event, bool Quit);

public:
    void SetPathTooltip(godot::String Hint) { PartPath->Editor->set_meta("cfuc_hint", Hint); }
};

} // namespace CspDiscordRpcGdCpp
