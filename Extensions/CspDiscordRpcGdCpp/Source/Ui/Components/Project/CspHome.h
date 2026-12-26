#pragma once

#include "../Standard/CfucButton.h"
#include "../Standard/CfucExposedDropdownMenu.h"
#include "../Standard/CfucSwitch.h"
#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CspHome final : public godot::VBoxContainer
{
    GDCLASS(CspHome, godot::VBoxContainer)
#include "Ui/Generated/CspHome.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();

public:
    godot::VBoxContainer* Groups = nullptr;
    godot::VBoxContainer* GetGroupSlot() const { return Groups; }
    void FocusBrowse() { PartBrowse->grab_focus(); }
    void SetWorkTooltip(const godot::String& Path) { PartBrowse->set_meta("cfuc_hint", Path); }
};

} // namespace CspDiscordRpcGdCpp
