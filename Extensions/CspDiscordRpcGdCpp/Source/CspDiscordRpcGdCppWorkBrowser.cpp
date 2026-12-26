#include "CspDiscordRpcGdCppWorkBrowser.h"

#include "Ui/Components/Project/CspWorkDialog.h"

namespace
{

[[nodiscard]] godot::String NormalizeSearchString(const godot::String& Text)
{
    const godot::String LowerText{ Text.strip_edges().to_lower() };
    godot::String NormalizedText;

    for (int64_t CharacterIndex{}; CharacterIndex < LowerText.length(); ++CharacterIndex)
    {
        int64_t CodePoint{ LowerText.unicode_at(CharacterIndex) };

        if (CodePoint >= 0x30A1 && CodePoint <= 0x30F6)
        {
            CodePoint -= 0x60;
        }

        NormalizedText += godot::String::chr(CodePoint);
    }

    return NormalizedText;
}

} // namespace

namespace CspDiscordRpcGdCpp
{

void CspDiscordRpcGdCppWorkBrowser::_bind_methods()
{
    ADD_SIGNAL(godot::MethodInfo("work_chosen",
                                 godot::PropertyInfo(godot::Variant::STRING, "work_name"),
                                 godot::PropertyInfo(godot::Variant::STRING, "work_path")));
}

void CspDiscordRpcGdCppWorkBrowser::_ready()
{
    set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    Dialog = Ui::Add<CspWorkDialog>(this, "Chooser");
    Dialog->connect("dismissed", callable_mp(this, &CspDiscordRpcGdCppWorkBrowser::OnCancelPressed));
    Dialog->connect("confirmed", callable_mp(this, &CspDiscordRpcGdCppWorkBrowser::OnChoosePressed));
    Picker = Dialog->Picker();
    Picker->connect("query_changed", callable_mp(this, &CspDiscordRpcGdCppWorkBrowser::OnSearchTextChanged));
    Picker->connect("selected_ids_changed", callable_mp(this, &CspDiscordRpcGdCppWorkBrowser::OnSelectionChanged));
}

void CspDiscordRpcGdCppWorkBrowser::SetWorks(const std::vector<CspDiscordRpcGdCppWorkData>& InWorks)
{
    Works = InWorks;
    godot::Array Names;
    for (const auto& Work : Works)
        if (!Work.Name.is_empty()) Names.push_back(Work.Name);
    Picker->SetSuggestions(Names);
    RebuildWorkItems();
    Dialog->SetOpen(true);
}

void CspDiscordRpcGdCppWorkBrowser::RebuildWorkItems()
{
    if (!Picker) return;
    SyncSelectionWithFilteredWorks();
    godot::Array Records;
    for (const auto& Work : Works)
    {
        if (!MatchesSearchText(Work)) continue;
        Records.push_back(Ui::Record({
            { "id",        Work.CacheDataPath                                                },
            { "label",     Work.Name.is_empty() ? godot::String("Untitled Work") : Work.Name },
            { "thumbnail", Work.ThumbnailPath                                                }
        }));
    }
    Picker->SetWorks(Records);
    Picker->SetEmpty(Records.is_empty());
    UpdateChooseButtonState();
}

void CspDiscordRpcGdCppWorkBrowser::OnSelectionChanged(godot::Array Selection)
{
    if (Selection.is_empty()) return;
    for (const auto& Work : Works)
        if (Work.CacheDataPath == godot::String(Selection[0]))
        {
            OnWorkItemPressed(Work.Name, Work.CacheDataPath);
            return;
        }
}

void CspDiscordRpcGdCppWorkBrowser::SyncSelectionWithFilteredWorks()
{
    if (SelectedWorkPath.is_empty())
    {
        return;
    }

    for (const CspDiscordRpcGdCppWorkData& Work : Works)
    {
        if (Work.CacheDataPath == SelectedWorkPath && MatchesSearchText(Work))
        {
            return;
        }
    }

    SelectedWorkName = "";
    SelectedWorkPath = "";
}

void CspDiscordRpcGdCppWorkBrowser::UpdateChooseButtonState() const
{
    if (!Picker) return;
    Picker->SetSelectedIds(SelectedWorkPath.is_empty() ? godot::Array() : godot::Array::make(SelectedWorkPath));
    Dialog->SetConfirmDisabled(SelectedWorkPath.is_empty());
}

bool CspDiscordRpcGdCppWorkBrowser::MatchesSearchText(const CspDiscordRpcGdCppWorkData& Work) const
{
    const godot::String NormalizedSearchText = NormalizeSearchString(SearchText);
    if (NormalizedSearchText.is_empty())
    {
        return true;
    }

    return NormalizeSearchString(Work.Name).contains(NormalizedSearchText);
}

void CspDiscordRpcGdCppWorkBrowser::OnSearchTextChanged(const godot::String& NewText)
{
    SearchText = NewText;
    Picker->SetQuery(NewText);
    RebuildWorkItems();
}

void CspDiscordRpcGdCppWorkBrowser::OnWorkItemPressed(const godot::String& WorkName, const godot::String& WorkPath)
{
    SelectedWorkName = WorkName;
    SelectedWorkPath = WorkPath;

    UpdateChooseButtonState();
}

void CspDiscordRpcGdCppWorkBrowser::OnCancelPressed()
{
    Dialog->SetOpen(false);
    queue_free();
}

void CspDiscordRpcGdCppWorkBrowser::OnChoosePressed()
{
    if (SelectedWorkPath.is_empty())
    {
        return;
    }

    emit_signal("work_chosen", SelectedWorkName, SelectedWorkPath);
    Dialog->SetOpen(false);
    queue_free();
}

} // namespace CspDiscordRpcGdCpp
