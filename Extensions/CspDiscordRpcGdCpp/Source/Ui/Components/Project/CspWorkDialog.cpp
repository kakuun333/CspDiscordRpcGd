#include "CspWorkDialog.h"

namespace CspDiscordRpcGdCpp
{

using namespace godot;

void CspWorkDialog::_bind_methods()
{
    BindContract();
}

void CspWorkDialog::_ready()
{
    if (Built) return;
    set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    set_mouse_filter(MOUSE_FILTER_IGNORE);
    PartDialog = Ui::Add<CfucDialog>(this, "WorkDialog");
    PartPicker = Ui::Add<CspWorkPicker>(PartDialog->GetContent(), "Picker", true, true);
    PartDialog->connect("resized", callable_mp(this, &CspWorkDialog::UpdateLayout));
    UpdateLayout();
    ConnectParts();
    Built = true;
    Refresh();
}

void CspWorkDialog::UpdateLayout()
{
    const auto Size = (PartDialog->get_size() * Vector2(0.8F, 0.86F)).round();
    PartDialog->SetPreferredPanelSize(Size.max({ 420, 440 }));
}

void CspWorkDialog::Refresh()
{
    ApplyInputs();
    if (!GetOpen())
    {
        Fade = {};
        Zoom = {};
    }
    Present(0);
}

void CspWorkDialog::Present(float Delta)
{
    const float Alpha = Fade.Sample(GetOpen() ? OpacityTo : OpacityFrom, Delta, OpacityDuration, OpacityCurve);
    const float Scale = Zoom.Sample(GetOpen() ? ScaleTo : ScaleFrom, Delta, ScaleDuration, ScaleCurve);
    // Keep the scrim and its input boundary full size throughout the transition.
    PartDialog->set_modulate(Ui::Alpha(Color(1, 1, 1), std::clamp(Alpha, 0.F, 1.F)));
    PartDialog->SetSurfaceScale(Scale);
    set_process(GetOpen() && (Alpha != OpacityTo || Scale != ScaleTo));
}

void CspWorkDialog::_process(double Delta)
{
    Present(static_cast<float>(Delta));
}

} // namespace CspDiscordRpcGdCpp
