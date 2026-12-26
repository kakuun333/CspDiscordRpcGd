#include "Ui.h"

#include "Generated/EmbeddedBinaryResources.h"
#include "Generated/EmbeddedSvgResources.h"
#include "godot_cpp/classes/image.hpp"
#include "godot_cpp/classes/image_texture.hpp"
#include "godot_cpp/classes/line_edit.hpp"
#include "godot_cpp/classes/os.hpp"
#include "godot_cpp/classes/property_tweener.hpp"
#include "godot_cpp/classes/style_box_empty.hpp"
#include "godot_cpp/classes/tween.hpp"
#include "godot_cpp/classes/viewport.hpp"
#include <cstring>
#if defined(_WIN32)
    #define WIN32_LEAN_AND_MEAN
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #undef DrawText
    #undef ERROR
#elif defined(MACOS_ENABLED)
    #include "Platform/MacOsWindowUtils.h"
#endif

namespace CspDiscordRpcGdCpp::Ui
{

Color Alpha(Color Ink, float Opacity)
{
    Ink.a = Opacity;
    return Ink;
}

Ref<StyleBoxFlat> Box(Color Fill, int Radius, int Border, Color Stroke)
{
    Ref<StyleBoxFlat> Result;
    Result.instantiate();
    Result->set_bg_color(Fill);
    Result->set_corner_radius_all(Radius);
    Result->set_border_width_all(Border);
    Result->set_border_color(Stroke);
    Result->set_content_margin_all(0);
    return Result;
}

Dictionary Record(std::initializer_list<std::pair<const char*, Variant>> Pairs)
{
    Dictionary Result;
    for (const auto& [Key, Value] : Pairs)
        Result[Key] = Value;
    return Result;
}

Ref<Texture2D> Texture(const String& Asset)
{
    if (Asset.is_empty()) return {};
    static constexpr std::pair<const char*, const char*> Icons[] = {
#include "Ui/Generated/Icons.inc"
        { "@project/icons/Warning.svg",  EmbeddedSvgResources::Warning  },
        { "@project/icons/Collapse.svg", EmbeddedSvgResources::Collapse },
        { "@project/icons/Icon.svg",     EmbeddedSvgResources::Icon     }
    };
    Ref<Image> Pixels;
    Pixels.instantiate();
    for (const auto& [Key, Svg] : Icons)
    {
        if (Asset != Key) continue;
        String Source = String::utf8(Svg).replace("currentColor", "#ffffff");
        if (Asset.ends_with("Warning.svg")) Source = Source.replace("#ffdd65", "#ffffff");
        if (Pixels->load_svg_from_string(Source, 2.0f) != OK) return {};
        return ImageTexture::create_from_image(Pixels);
    }
    if (Asset == "@project/icons/CspIconVersion5.png" || Asset == "@project/icons/CspIconOriginal.png")
    {
        using namespace EmbeddedBinaryResources;
        bool Original = Asset.ends_with("Original.png");
        PackedByteArray Bytes;
        Bytes.resize(Original ? sizeof(CspIconOriginal) : sizeof(CspIconVersion5));
        std::memcpy(Bytes.ptrw(), Original ? CspIconOriginal : CspIconVersion5, Bytes.size());
        if (Pixels->load_png_from_buffer(Bytes) != OK) return {};
        Pixels->generate_mipmaps();
    }
    else if (Asset.begins_with("@") || Pixels->load(Asset) != OK)
        return {};
    return ImageTexture::create_from_image(Pixels);
}

Label* Caption(Control* Parent, const String& Text, bool Expand, Color Ink, int Size)
{
    auto* Result = Add<Label>(Parent, "Caption", Expand);
    Result->set_text(Text);
    Result->set_vertical_alignment(VERTICAL_ALIGNMENT_CENTER);
    Result->add_theme_color_override("font_color", Ink);
    Result->add_theme_font_size_override("font_size", Size);
    Result->set_max_lines_visible(1);
    if (Expand)
    {
        Result->set_clip_text(true);
        Result->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);
    }
    Result->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    return Result;
}

MarginContainer* Inset(Control* Parent, int Horizontal, int Vertical)
{
    auto* Margin = Add<MarginContainer>(Parent, "Inset", true);
    for (auto Side : { "margin_left", "margin_right" })
        Margin->add_theme_constant_override(Side, Horizontal);
    for (auto Side : { "margin_top", "margin_bottom" })
        Margin->add_theme_constant_override(Side, Vertical);
    return Margin;
}

void EmptyButton(Button* Target)
{
    Ref<StyleBoxEmpty> Empty;
    Empty.instantiate();
    for (auto State : { "normal", "hover", "pressed", "disabled", "focus", "hover_pressed" })
        Target->add_theme_stylebox_override(State, Empty);
}

void Ripple(Control* Target, Vector2 Center, Color Ink)
{
    if (ReducedMotion() || !Target->is_inside_tree()) return;
    float Radius = Target->get_size().length();
    auto* Wave = Add<PanelContainer>(Target, "Ripple");
    Wave->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
    Wave->add_theme_stylebox_override("panel", Box(Alpha(Ink, 0.12F), std::ceil(Radius)));
    Wave->set_size(Vector2(2, 2) * Radius);
    Wave->set_pivot_offset(Vector2(Radius, Radius));
    Wave->set_position(Center - Wave->get_pivot_offset());
    Wave->set_scale({ .01F, .01F });
    auto Animation = Wave->create_tween();
    Animation->set_parallel(true)->set_trans(Tween::TRANS_QUAD)->set_ease(Tween::EASE_OUT);
    Animation->tween_property(Wave, "scale", Vector2(1, 1), .32);
    Animation->tween_property(Wave, "modulate:a", 0, .32);
    Animation->connect("finished", Callable(Wave, "queue_free"));
}

bool ReducedMotion()
{
    static const bool Reduced = []()
    {
        if (OS::get_singleton()->get_environment("CFUC_REDUCED_MOTION") == "1") return true;
#if defined(_WIN32)
        BOOL Enabled = TRUE;
        return SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &Enabled, 0) != 0 && !Enabled;
#elif defined(MACOS_ENABLED)
        return MacOsWindowUtils::PrefersReducedMotion();
#else
        return false;
#endif
    }();
    return Reduced;
}

float Progress(float T, Curve Shape)
{
    if (T >= 1) return 1;
    if (Shape == Curve::EaseInOut) return T * T * (3 - 2 * T);
    if (Shape == Curve::EaseIn) return T * T;
    if (Shape == Curve::EaseOut) return 1 - (1 - T) * (1 - T);
    const float Damping = Shape == Curve::Spatial ? 0.8F : 0.6F;
    const float X = T * (Shape == Curve::Spatial ? 0.4F * std::sqrt(380.F) : 0.32F * std::sqrt(800.F));
    if (Shape == Curve::FastEffects)
    {
        float A = T * 0.16F * std::sqrt(3800.F);
        return 1 - (1 + A) * std::exp(-A);
    }
    const float B = std::sqrt(1 - Damping * Damping);
    return 1 - std::exp(-Damping * X) * (std::cos(B * X) + Damping / B * std::sin(B * X));
}
std::pair<Color, Color> ButtonColors(const String& Style, bool Toggle, bool Selected, bool Disabled)
{
    if (Disabled) return { Style == "outlined" || Style == "text" || Style == "standard" ? Clear : Alpha(OnSurface, 0.1F), Alpha(OnSurface, 0.38F) };
    if (Style == "outlined") return Selected ? std::pair{ InverseSurface, InverseOnSurface } : std::pair{ Clear, OnSurfaceVariant };
    if (Style == "tonal") return Selected ? std::pair{ Secondary, OnSecondary } : std::pair{ SecondaryContainer, OnSecondaryContainer };
    if (Style == "standard") return { Clear, Selected ? Primary : OnSurfaceVariant };
    if (Style == "text") return Selected ? std::pair{ SecondaryContainer, OnSecondaryContainer } : std::pair{ Clear, Primary };
    if (Style == "elevated" && !Selected) return { SurfaceContainerLow, Primary };
    if (Toggle && !Selected) return { SurfaceContainer, OnSurfaceVariant };
    return { Primary, OnPrimary };
}

void ButtonPaint::Draw(BaseButton* Target, Rect2 Area, Color Fill, Color Ink, float Corner, int Border, bool Icon, bool Elevated)
{
    float Delta = Target->get_process_delta_time();
    bool Down = Target->is_pressed();
    float Layer = Target->is_disabled() ? 0 : Down || Target->has_focus() ? 0.1F
                                          : Target->is_hovered()          ? 0.08F
                                                                          : 0;
    auto Easing = Icon ? Curve::FastEffects : Curve::EaseOut;
    float Duration = Icon ? 0.16F : 0.1F;
    Color Back = Background.Sample(Fill, Delta, Duration, Easing);
    float R = Radius.Sample(Corner, Delta, Icon ? 0.32F : 0.1F, Icon ? Curve::FastSpatial : Curve::EaseOut);
    float Opacity = Overlay.Sample(Layer, Delta, Duration, Easing);
    auto Style = Box(Back.blend(Alpha(Ink, Opacity)), std::lround(R), Border, Target->is_disabled() ? Alpha(OnSurface, 0.1F) : OutlineVariant);
    if (Elevated && !Target->is_disabled())
    {
        Style->set_shadow_color(Alpha(Color(), 0.2F));
        Style->set_shadow_size(3);
        Style->set_shadow_offset({ 0, 1 });
    }
    Target->draw_style_box(Style, Area);
    Target->set_process(Back != Fill || R != Corner || Opacity != Layer);
}

void CheckRole(Control* Target, DisplayServer::AccessibilityRole Role, bool Checked)
{
    auto Id = Target->get_accessibility_element();
    if (!Id.is_valid()) return;
    auto* Server = DisplayServer::get_singleton();
    Server->accessibility_update_set_role(Id, Role);
    Server->accessibility_update_set_checked(Id, Checked);
}

void ReleaseEditor(Control* Root, const Ref<InputEvent>& Event)
{
    Ref<InputEventMouseButton> Click = Event;
    if (!Root || Click.is_null() || !Click->is_pressed() || Click->get_button_index() != MOUSE_BUTTON_LEFT) return;
    auto* Edit = Object::cast_to<LineEdit>(Root->get_viewport()->gui_get_focus_owner());
    if (Edit && Root->is_ancestor_of(Edit) && !Edit->get_global_rect().has_point(Click->get_position())) Edit->release_focus();
}

} // namespace CspDiscordRpcGdCpp::Ui
