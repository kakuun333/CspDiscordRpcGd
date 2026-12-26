#pragma once

#include "CfucScrollbar.h"
#include "Ui/Styling/Ui.h"
#include "godot_cpp/classes/scroll_container.hpp"

namespace CspDiscordRpcGdCpp
{

class CfucScrollView final : public godot::Control
{
    GDCLASS(CfucScrollView, godot::Control)
#include "Ui/Generated/CfucScrollView.inc"

public:
    void _ready() override;

protected:
    static void _bind_methods();

private:
    void Refresh();
    CfucScrollbar* Bars[2]{};
    godot::Vector2 Last;
    Ui::Motion<float> Offset[2];
    float Goal[2]{};
    bool Paging[2]{};
    void Change(float Value, int Axis);
    void Measure();
    void Invalidate() { set_process(true); }

public:
    godot::ScrollContainer* Viewport = nullptr;
    godot::VBoxContainer* Content = nullptr;
    void _process(double Delta) override;
    void Reset();
    void KeepEditorFocus();
    godot::VBoxContainer* GetContent() const { return Content; }
};

} // namespace CspDiscordRpcGdCpp
