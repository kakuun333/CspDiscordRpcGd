#pragma once

#include "Ui/Generated/CyanDark.h"
#include "godot_cpp/classes/button.hpp"
#include "godot_cpp/classes/font.hpp"
#include "godot_cpp/classes/h_box_container.hpp"
#include "godot_cpp/classes/input_event_key.hpp"
#include "godot_cpp/classes/input_event_mouse_button.hpp"
#include "godot_cpp/classes/label.hpp"
#include "godot_cpp/classes/margin_container.hpp"
#include "godot_cpp/classes/panel_container.hpp"
#include "godot_cpp/classes/style_box_flat.hpp"
#include "godot_cpp/classes/texture_rect.hpp"
#include "godot_cpp/classes/v_box_container.hpp"
#include "godot_cpp/core/class_db.hpp"
#include "godot_cpp/core/object.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <utility>

namespace CspDiscordRpcGdCpp::Ui
{

using namespace godot;
inline const Color Clear{ 0, 0, 0, 0 };
Color Alpha(Color Ink, float Opacity);
Ref<StyleBoxFlat> Box(Color Fill, int Radius = 0, int Border = 0, Color Stroke = OutlineVariant);
Ref<Texture2D> Texture(const String& Asset);
Dictionary Record(std::initializer_list<std::pair<const char*, Variant>> Pairs);

void ReleaseEditor(Control* Root, const Ref<InputEvent>& Event);
Label* Caption(Control* Parent, const String& Text, bool Expand = true, Color Ink = OnSurface, int Size = FontSizeBody);
MarginContainer* Inset(Control* Parent, int Horizontal, int Vertical);
template<class T>
T* Add(Node* Parent, const String& Name, bool Expand = false, bool Vertical = false)
{
    auto* Part = memnew(T);
    Part->set_name(Name);
    if (Expand) Part->set_h_size_flags(Control::SIZE_EXPAND_FILL);
    if (Vertical) Part->set_v_size_flags(Control::SIZE_EXPAND_FILL);
    Parent->add_child(Part);
    return Part;
}
enum class Curve
{
    EaseIn,
    EaseOut,
    EaseInOut,
    Spatial,
    FastSpatial,
    FastEffects
};
float Progress(float T, Curve Shape);
bool ReducedMotion();
template<class T>
struct Motion
{
    T Start{}, End{}, Current{};
    float Elapsed = 0;
    bool Initial = true;
    T Sample(T Target, float Delta, float Duration, Curve Shape = Curve::EaseOut)
    {
        if (Initial || ReducedMotion())
        {
            Initial = false;
            Start = End = Current = Target;
            Elapsed = Duration;
            return Current;
        }
        if (Target != End)
        {
            Start = Current;
            End = Target;
            Elapsed = 0;
        }
        Elapsed += Delta;
        Current = Elapsed >= Duration ? End : Start + (End - Start) * Progress(Elapsed / Duration, Shape);
        return Current;
    }
};
struct ButtonPaint
{
    Motion<Color> Background;
    Motion<float> Radius, Overlay;
    void Draw(BaseButton* Control, Rect2 Area, Color Fill, Color Ink, float Corner, int Border, bool Icon, bool Elevated);
};
std::pair<Color, Color> ButtonColors(const String& Style, bool Toggle, bool Selected, bool Disabled);
void CheckRole(Control* Target, DisplayServer::AccessibilityRole Role, bool Checked);
void EmptyButton(Button* Target);
void Ripple(Control* Target, Vector2 Center, Color Ink);

} // namespace CspDiscordRpcGdCpp::Ui
