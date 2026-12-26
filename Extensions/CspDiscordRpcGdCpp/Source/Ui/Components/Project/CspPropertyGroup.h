#pragma once

#include "../Standard/CfucIconButton.h"
#include "../Standard/CfucTextField.h"
#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CspPropertyGroup final : public godot::VBoxContainer
{
    GDCLASS(CspPropertyGroup, godot::VBoxContainer)
#include "Ui/Generated/CspPropertyGroup.inc"

public:
    void _ready() override;
    CfucIconButton* WarningButton() const { return PartWarning; }

protected:
    static void _bind_methods();

private:
    void Refresh();
    godot::Label *Heading = nullptr, *First = nullptr, *Second = nullptr;
    godot::MarginContainer* Fields = nullptr;
};

} // namespace CspDiscordRpcGdCpp
