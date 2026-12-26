#pragma once

#include "CfucIconButton.h"
#include "CfucScrollView.h"
#include "godot_cpp/classes/color_rect.hpp"
#include "godot_cpp/classes/line_edit.hpp"
#include "godot_cpp/classes/panel.hpp"

namespace CspDiscordRpcGdCpp
{

class CfucSearch final : public godot::Control
{
    GDCLASS(CfucSearch, godot::Control)
#include "Ui/Generated/CfucSearch.inc"
public:
    void _ready() override;
    void _input(const godot::Ref<godot::InputEvent>& Event) override;
    void _process(double Delta) override;
    void _notification(int What);

protected:
    static void _bind_methods();

private:
    godot::Panel* Field = nullptr;
    godot::Ref<godot::StyleBoxFlat> FieldStyle;
    godot::LineEdit* Editor = nullptr;
    godot::TextureRect* Leading = nullptr;
    CfucIconButton *Clear = nullptr, *Trailing = nullptr;
    godot::Control* Clip = nullptr;
    godot::PanelContainer* Results = nullptr;
    godot::ColorRect* Scrim = nullptr;
    CfucScrollView* List = nullptr;
    godot::PackedStringArray Matches;
    Ui::Motion<float> Slide, Fade, Ring, ClearAlpha;
    bool Expanded = false;
    float Delay = 0;
    int Active = -1;
    void Refresh();
    void Filter();
    void Align();
    void Focus();
    void Blur();
    void SetExpanded(bool Value);
    void Submit(godot::String Value);
    void Edit(godot::String Value);
    void Reset();
    void Command();
    void Highlight(int Index);
    void Press(godot::Button* Row);
};

} // namespace CspDiscordRpcGdCpp
