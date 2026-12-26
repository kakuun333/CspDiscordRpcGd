#include "CfucBadge.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucBadge::_bind_methods()
{
    BindContract();
}

void CfucBadge::_ready()
{
    if (Built) return;
    set_mouse_filter(MOUSE_FILTER_IGNORE);
    Caption = Ui::Caption(this, "", false, Ui::OnError, 11);
    Caption->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    Caption->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);

    Built = true;
    Refresh();
}

void CfucBadge::Refresh()
{
    String Text = GetLabel();
    if (Text.is_valid_int() && Text.to_int() > 999) Text = "999+";
    bool Large = GetVariant() == "large" && !Text.is_empty() && Text.length() <= 4;
    Caption->set_text(Large ? Text : String());
    Caption->set_visible(Large);
    float W = Large ? std::max(16.F, Caption->get_minimum_size().x + 8) : 6.F;
    set_custom_minimum_size({ W, Large ? 16.F : 6.F });
    reset_size();
    queue_redraw();
}

void CfucBadge::_draw()
{
    draw_style_box(Ui::Box(Ui::Error, get_size().y / 2), { Vector2(), get_size() });
}

} // namespace CspDiscordRpcGdCpp
