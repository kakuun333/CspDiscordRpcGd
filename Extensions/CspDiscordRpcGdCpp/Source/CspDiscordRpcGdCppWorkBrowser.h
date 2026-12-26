#pragma once

#include "CspDiscordRpcGdCppWorkData.h"
#include "godot_cpp/classes/control.hpp"
#include <vector>

namespace CspDiscordRpcGdCpp
{

class CspWorkDialog;
class CspWorkPicker;

class CspDiscordRpcGdCppWorkBrowser final : public godot::Control
{
    GDCLASS(CspDiscordRpcGdCppWorkBrowser, godot::Control)

public:
    void _ready() override;
    void SetWorks(const std::vector<CspDiscordRpcGdCppWorkData>& InWorks);

protected:
    static void _bind_methods();

private:
    CspWorkDialog* Dialog = nullptr;
    void RebuildWorkItems();
    void SyncSelectionWithFilteredWorks();
    void UpdateChooseButtonState() const;
    [[nodiscard]] bool MatchesSearchText(const CspDiscordRpcGdCppWorkData& Work) const;
    void OnSearchTextChanged(const godot::String& NewText);
    void OnSelectionChanged(godot::Array Selection);
    void OnWorkItemPressed(const godot::String& WorkName, const godot::String& WorkPath);
    void OnCancelPressed();
    void OnChoosePressed();

private:
    std::vector<CspDiscordRpcGdCppWorkData> Works;
    CspWorkPicker* Picker{ nullptr };
    godot::String SearchText;
    godot::String SelectedWorkName;
    godot::String SelectedWorkPath;
};

} // namespace CspDiscordRpcGdCpp
