#include "CfucImage.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CfucImage::_bind_methods()
{
    BindContract();
}

void CfucImage::_ready()
{
    if (Built) return;
    set_mouse_filter(MOUSE_FILTER_IGNORE);
    Picture = Ui::Add<TextureRect>(this, "Picture");
    Picture->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
    Picture->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    Picture->set_mouse_filter(MOUSE_FILTER_IGNORE);
    set_clip_contents(true);

    Built = true;
    Refresh();
}

void CfucImage::Refresh()
{
    set_custom_minimum_size({ GetWidth(), GetHeight() });
    set_accessibility_name(GetAltText());
    if (Loaded != GetSource())
    {
        Loaded = GetSource();
        Picture->set_texture(Ui::Texture(Loaded));
    }
    Picture->set_stretch_mode(GetFit() == "cover" ? TextureRect::STRETCH_KEEP_ASPECT_COVERED : GetFit() == "stretch" ? TextureRect::STRETCH_SCALE
                                                                                           : GetFit() == "center"    ? TextureRect::STRETCH_KEEP_CENTERED
                                                                                                                     : TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
    set_clip_children_mode(GetCornerRadius() > 0 ? CLIP_CHILDREN_ONLY : CLIP_CHILDREN_DISABLED);
    queue_redraw();
}

void CfucImage::_draw()
{
    if (GetCornerRadius() > 0) draw_style_box(Ui::Box(Color(1, 1, 1), GetCornerRadius()), { Vector2(), get_size() });
}

void CfucImage::_notification(int What)
{
    if (What == NOTIFICATION_ACCESSIBILITY_UPDATE && !GetAltText().is_empty()) DisplayServer::get_singleton()->accessibility_update_set_role(get_accessibility_element(), DisplayServer::ROLE_IMAGE);
}

} // namespace CspDiscordRpcGdCpp
