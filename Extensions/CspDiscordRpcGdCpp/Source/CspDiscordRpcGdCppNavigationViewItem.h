#pragma once

#include "godot_cpp/classes/button.hpp"
#include "godot_cpp/classes/style_box_flat.hpp"
#include "godot_cpp/classes/texture2d.hpp"
#include "godot_cpp/variant/color.hpp"

namespace CspDiscordRpcGdCpp
{

class CspDiscordRpcGdCppNavigationViewItem : public godot::Button
{
    GDCLASS(CspDiscordRpcGdCppNavigationViewItem, godot::Button)

public:
    static constexpr float CompactExtent{ 40.0F };

    CspDiscordRpcGdCppNavigationViewItem() = default;

    void Setup(int32_t NewItemId, const godot::String& NewText, const godot::Ref<godot::Texture2D>& NewIcon);
    void SetExpansionWidth(float ItemWidth);
    void SetSelected(bool bNewSelected);
    [[nodiscard]] int32_t GetItemId() const;

protected:
    static void _bind_methods();

private:
    void ApplyVisualState();
    void ApplyLabelColors();

private:
    godot::Ref<godot::StyleBoxFlat> CreateButtonStyle(const godot::Color& Color) const;

    godot::String ItemText;
    int32_t ItemId{ 0 };
    float LabelMinimumWidth{ CompactExtent };
    float LabelOpacity{ 1.0F };
    bool bLabelVisible{ true };
    bool bSelected{ false };
};

} // namespace CspDiscordRpcGdCpp
