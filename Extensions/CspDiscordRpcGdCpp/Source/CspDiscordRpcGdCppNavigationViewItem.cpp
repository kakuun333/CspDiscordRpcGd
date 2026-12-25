#include "CspDiscordRpcGdCppNavigationViewItem.h"

#include "godot_cpp/core/class_db.hpp"
#include "godot_cpp/core/math.hpp"

namespace CspDiscordRpcGdCpp
{
namespace
{

constexpr float LabelRevealPadding{ 4.0F };
constexpr float LabelFadeDistance{ 40.0F };

} // namespace

void CspDiscordRpcGdCppNavigationViewItem::Setup(const int32_t NewItemId, const godot::String& NewText, const godot::Ref<godot::Texture2D>& NewIcon)
{
    ItemId = NewItemId;
    ItemText = NewText;
    set_name(ItemText + godot::String("NavigationViewItem"));
    set_text(ItemText);
    set_tooltip_text(ItemText);
    set_button_icon(NewIcon);
    set_expand_icon(false);
    // The left inset anchors the icon in the compact cell at every animated width.
    set_icon_alignment(godot::HORIZONTAL_ALIGNMENT_LEFT);
    set_vertical_icon_alignment(godot::VERTICAL_ALIGNMENT_CENTER);
    set_text_alignment(godot::HORIZONTAL_ALIGNMENT_LEFT);
    set_clip_text(true);
    set_focus_mode(godot::Control::FOCUS_NONE);
    set_custom_minimum_size({ CompactExtent, CompactExtent });
    add_theme_font_size_override("font_size", 14);
    ApplyVisualState();
    LabelMinimumWidth = get_combined_minimum_size().x;
}

void CspDiscordRpcGdCppNavigationViewItem::SetExpansionWidth(float ItemWidth)
{
    // Hide the native text before its minimum width can constrain the navigation animation.
    const float RevealStartWidth = LabelMinimumWidth + LabelRevealPadding;
    const bool bShowLabel = ItemWidth > RevealStartWidth;
    if (bLabelVisible != bShowLabel)
    {
        bLabelVisible = bShowLabel;
        set_text(bLabelVisible ? ItemText : godot::String());
    }

    const float NewOpacity = godot::Math::smoothstep(RevealStartWidth, RevealStartWidth + LabelFadeDistance, ItemWidth);
    if (!godot::Math::is_equal_approx(LabelOpacity, NewOpacity))
    {
        LabelOpacity = NewOpacity;
        ApplyLabelColors();
    }
}

void CspDiscordRpcGdCppNavigationViewItem::SetSelected(const bool bNewSelected)
{
    if (bSelected == bNewSelected)
    {
        return;
    }

    bSelected = bNewSelected;
    ApplyVisualState();
}

int32_t CspDiscordRpcGdCppNavigationViewItem::GetItemId() const
{
    return ItemId;
}

void CspDiscordRpcGdCppNavigationViewItem::_bind_methods()
{
    godot::ClassDB::bind_method(godot::D_METHOD("get_item_id"), &CspDiscordRpcGdCppNavigationViewItem::GetItemId);
}

void CspDiscordRpcGdCppNavigationViewItem::ApplyVisualState()
{
    const godot::Color NormalColor{ godot::Color::hex(0x00000000) };
    const godot::Color HoverColor{ godot::Color::hex(0x6dabe42e) };
    const godot::Color SelectedColor{ godot::Color::hex(0x6dabe446) };
    add_theme_stylebox_override("normal", CreateButtonStyle(bSelected ? SelectedColor : NormalColor));
    add_theme_stylebox_override("hover", CreateButtonStyle(bSelected ? SelectedColor : HoverColor));
    add_theme_stylebox_override("pressed", CreateButtonStyle(SelectedColor));
    add_theme_stylebox_override("focus", CreateButtonStyle(NormalColor));
    ApplyLabelColors();
}

void CspDiscordRpcGdCppNavigationViewItem::ApplyLabelColors()
{
    godot::Color NormalFontColor = godot::Color::hex(0xe0e0e0ff);
    NormalFontColor.a = LabelOpacity;
    const godot::Color HighlightFontColor(1.0F, 1.0F, 1.0F, LabelOpacity);

    add_theme_color_override("font_color", NormalFontColor);
    add_theme_color_override("font_hover_color", HighlightFontColor);
    add_theme_color_override("font_pressed_color", HighlightFontColor);
    add_theme_color_override("font_hover_pressed_color", HighlightFontColor);
    add_theme_color_override("font_focus_color", NormalFontColor);
}

godot::Ref<godot::StyleBoxFlat> CspDiscordRpcGdCppNavigationViewItem::CreateButtonStyle(const godot::Color& Color) const
{
    godot::Ref<godot::StyleBoxFlat> Style;
    Style.instantiate();
    Style->set_bg_color(Color);
    Style->set_corner_radius_all(4);
    // Anchor the expanded icon to the center of the same compact item.
    const godot::Ref<godot::Texture2D> Icon = get_button_icon();
    const float IconWidth = Icon.is_valid() ? static_cast<float>(Icon->get_width()) : 0.0F;
    const float IconInset = godot::Math::max(0.0F, (CompactExtent - IconWidth) * 0.5F);
    Style->set_content_margin(godot::SIDE_LEFT, IconInset);
    Style->set_content_margin(godot::SIDE_TOP, 0.0f);
    Style->set_content_margin(godot::SIDE_RIGHT, IconInset);
    Style->set_content_margin(godot::SIDE_BOTTOM, 0.0f);
    return Style;
}

} // namespace CspDiscordRpcGdCpp
