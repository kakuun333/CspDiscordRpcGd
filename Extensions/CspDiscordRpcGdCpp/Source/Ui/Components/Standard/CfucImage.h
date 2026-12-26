#pragma once

#include "Ui/Styling/Ui.h"

namespace CspDiscordRpcGdCpp
{

class CfucImage final : public godot::Control
{
    GDCLASS(CfucImage, godot::Control)
#include "Ui/Generated/CfucImage.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    godot::TextureRect* Picture = nullptr;
    godot::String Loaded;

public:
    void _draw() override;
    void _notification(int What);
};

} // namespace CspDiscordRpcGdCpp
