#include "CspDiscordRpcGdCppMainControl.h"

#include "CspDiscordRpcGdCppWorkData.h"
#include "CspDiscordRpcGdCppWorkBrowser.h"
#include "CspDiscordRpcService.h"
#include "Ui/Components/Project/CspHome.h"
#include "Ui/Components/Project/CspPropertyGroup.h"
#include "Ui/Components/Project/CspSettings.h"
#include "Ui/Components/Project/CspWorkspace.h"
#include "godot_cpp/classes/engine.hpp"
#if defined(MACOS_ENABLED)
    #include "Platform/MacOsWindowUtils.h"
#endif
#include "godot_cpp/classes/translation_server.hpp"
#if defined(MACOS_ENABLED)
    #include "godot_cpp/classes/dir_access.hpp"
#endif
#include "godot_cpp/classes/display_server.hpp"
#if defined(MACOS_ENABLED)
    #include "godot_cpp/classes/file_access.hpp"
#endif
#include "godot_cpp/classes/input_event.hpp"
#include "godot_cpp/classes/input_event_mouse_button.hpp"
#include "godot_cpp/classes/json.hpp"
#include "godot_cpp/classes/os.hpp"
#include "godot_cpp/classes/popup_menu.hpp"
#include "godot_cpp/classes/scene_tree.hpp"
#include "godot_cpp/classes/status_indicator.hpp"
#include "godot_cpp/classes/viewport.hpp"
#include "godot_cpp/classes/window.hpp"
#include "godot_cpp/classes/xml_parser.hpp"
#include "godot_cpp/core/class_db.hpp"
#include "godot_cpp/core/error_macros.hpp"
#include "godot_cpp/core/memory.hpp"
#include "godot_cpp/core/object.hpp"
#include "godot_cpp/variant/callable.hpp"
#include "godot_cpp/variant/color.hpp"
#include "godot_cpp/variant/dictionary.hpp"
#include "godot_cpp/variant/vector2.hpp"
#include <algorithm>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <string>
#include <unordered_set>
#include <vector>
#if defined(_WIN32)
    #define WIN32_LEAN_AND_MEAN
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #undef ERROR
    #undef GetMessage
#endif

namespace
{

constexpr float ResizeBorderThickness = 3.0f;
constexpr float ResizeCornerExtent = 12.0f;
constexpr const char* SettingsFileName = "Settings.json";
#if defined(MACOS_ENABLED)
constexpr const char* MacOsSettingsDirectoryName = "CspDiscordRpcGd";
constexpr const char* MacOsSettingsFilePath = "user://Settings.json";
#endif
using CspDiscordRpcGdCpp::CspDiscordRpcGdCppWorkData;

enum class ERichPresenceTextType : uint8_t
{
    State,
    Details,
    LargeImageText,
};

[[nodiscard]] bool IsMacOs()
{
    const godot::OS* OperatingSystem{ godot::OS::get_singleton() };
    return OperatingSystem != nullptr && OperatingSystem->get_name() == godot::String("macOS");
}

[[nodiscard]] godot::String ToGodotString(const std::filesystem::path& Path)
{
    return godot::String(Path.wstring().c_str());
}

[[nodiscard]] std::filesystem::path ToPath(const godot::String& Value)
{
    if (Value.is_empty())
    {
        return {};
    }

    const godot::PackedByteArray Utf16Buffer = Value.to_utf16_buffer();
    if (Utf16Buffer.is_empty())
    {
        return {};
    }

    const char16_t* Utf16Chars = reinterpret_cast<const char16_t*>(Utf16Buffer.ptr());
    const std::size_t Utf16CharCount = static_cast<std::size_t>(Utf16Buffer.size()) / sizeof(char16_t);

    std::wstring WideString;
    WideString.reserve(Utf16CharCount);

    for (std::size_t CharIndex = 0; CharIndex < Utf16CharCount; ++CharIndex)
    {
        const char16_t Character = Utf16Chars[CharIndex];
        if (Character == u'\0')
        {
            break;
        }

        WideString.push_back(static_cast<wchar_t>(Character));
    }

    return std::filesystem::path(WideString);
}

[[nodiscard]] bool HasSupportedWorkExtension(const std::filesystem::path& Path)
{
    const std::wstring Extension = Path.extension().wstring();
    return Extension == L".clip" || Extension == L".cmc" || Extension == L".lip";
}

void SetWindowVisibility(godot::Window* Window, const bool bVisible)
{
    if (Window == nullptr)
    {
        return;
    }

#if defined(_WIN32)
    if (auto* Server = godot::DisplayServer::get_singleton())
    {
        const auto Handle = reinterpret_cast<HWND>(Server->window_get_native_handle(godot::DisplayServer::WINDOW_HANDLE, Window->get_window_id()));
        if (Handle)
        {
            // Minimizing leaves a taskbar button. Hide the HWND and preserve its maximized state.
            if (bVisible)
                ShowWindow(Handle, IsIconic(Handle) ? SW_RESTORE : SW_SHOW);
            else
                ShowWindow(Handle, SW_HIDE);
            return;
        }
    }
#elif defined(MACOS_ENABLED)
    if (IsMacOs())
    {
        if (godot::DisplayServer* DisplayServer = godot::DisplayServer::get_singleton())
        {
            const int64_t NativeWindowHandle{ DisplayServer->window_get_native_handle(godot::DisplayServer::WINDOW_HANDLE, Window->get_window_id()) };
            const bool bVisibilityChanged{ bVisible ? CspDiscordRpcGdCpp::MacOsWindowUtils::ShowWindow(NativeWindowHandle)
                                                    : CspDiscordRpcGdCpp::MacOsWindowUtils::HideWindow(NativeWindowHandle) };
            if (bVisibilityChanged)
            {
                return;
            }
        }
    }
#endif

    if (bVisible)
    {
        Window->set_mode(godot::Window::MODE_WINDOWED);
        Window->grab_focus();
        return;
    }

    Window->set_mode(godot::Window::MODE_MINIMIZED);
}

[[nodiscard]] std::filesystem::path GetPropertySettingsFilePath()
{
    return std::filesystem::current_path() / SettingsFileName;
}

[[nodiscard]] godot::String ReadPropertySettingsJson()
{
#if defined(MACOS_ENABLED)
    if (IsMacOs())
    {
        const godot::Ref<godot::FileAccess> PropertySettingsFile =
            godot::FileAccess::open(MacOsSettingsFilePath, godot::FileAccess::READ);
        return PropertySettingsFile.is_valid() ? PropertySettingsFile->get_as_text() : godot::String();
    }
#endif

    std::ifstream PropertySettingsStream(GetPropertySettingsFilePath(), std::ios::binary);
    if (!PropertySettingsStream.is_open())
    {
        return {};
    }

    const std::string PropertySettingsJson((std::istreambuf_iterator<char>(PropertySettingsStream)), std::istreambuf_iterator<char>());
    return godot::String::utf8(PropertySettingsJson.data(), static_cast<int64_t>(PropertySettingsJson.size()));
}

void WritePropertySettingsJson(const godot::String& PropertySettingsJson)
{
#if defined(MACOS_ENABLED)
    if (IsMacOs())
    {
        const godot::Ref<godot::DirAccess> UserDirectory = godot::DirAccess::open("user://");
        if (UserDirectory.is_null())
        {
            return;
        }

        const godot::Ref<godot::FileAccess> PropertySettingsFile =
            godot::FileAccess::open(MacOsSettingsFilePath, godot::FileAccess::WRITE);
        if (PropertySettingsFile.is_valid())
        {
            PropertySettingsFile->store_string(PropertySettingsJson);
        }

        return;
    }
#endif

    std::ofstream PropertySettingsStream(GetPropertySettingsFilePath(), std::ios::binary | std::ios::trunc);
    if (PropertySettingsStream.is_open())
    {
        PropertySettingsStream << PropertySettingsJson.utf8().get_data();
    }
}

[[nodiscard]] bool MatchesXmlPath(const std::vector<godot::String>& CurrentPath, std::initializer_list<const char*> ExpectedPath)
{
    if (CurrentPath.size() != ExpectedPath.size())
    {
        return false;
    }

    std::size_t PathIndex = 0;
    for (const char* ExpectedSegment : ExpectedPath)
    {
        if (CurrentPath[PathIndex] != godot::String(ExpectedSegment))
        {
            return false;
        }

        ++PathIndex;
    }

    return true;
}

[[nodiscard]] godot::String ReadXmlTextValue(const godot::Ref<godot::XMLParser>& XmlParser)
{
    if (!XmlParser.is_valid())
    {
        return {};
    }

    if (XmlParser->read() != godot::OK)
    {
        return {};
    }

    return XmlParser->get_node_type() == godot::XMLParser::NODE_TEXT ? XmlParser->get_node_data() : godot::String();
}

[[nodiscard]] godot::String ConvertMillisecondsToDHMS(int64_t Milliseconds)
{
    const int64_t TotalSeconds = Milliseconds / 1000;
    const int64_t Days = TotalSeconds / 86400;
    const int64_t Hours = (TotalSeconds % 86400) / 3600;
    const int64_t Minutes = (TotalSeconds % 3600) / 60;
    const int64_t Seconds = TotalSeconds % 60;
    return godot::vformat("%02d:%02d:%02d:%02d", Days, Hours, Minutes, Seconds);
}

[[nodiscard]] godot::String GetRichPresenceFormatText(CspDiscordRpcGdCpp::CspDiscordRpcGdCppMainControl::ERichPresenceTextLanguage RichPresenceTextLanguage,
                                                      ERichPresenceTextType RichPresenceTextType)
{
    using ERichPresenceTextLanguage = CspDiscordRpcGdCpp::CspDiscordRpcGdCppMainControl::ERichPresenceTextLanguage;

    switch (RichPresenceTextType)
    {
        case ERichPresenceTextType::State:
        {
            switch (RichPresenceTextLanguage)
            {
                case ERichPresenceTextLanguage::Japanese:
                    return godot::String::utf8("\"%s\" で作業している");
                case ERichPresenceTextLanguage::TraditionalChinese:
                    return godot::String::utf8("於 \"%s\" 中作業");
                case ERichPresenceTextLanguage::SimplifiedChinese:
                    return godot::String::utf8("于 \"%s\" 中作业");
                default:
                    return godot::String::utf8("Working on \"%s\"");
            }
        }
        case ERichPresenceTextType::Details:
        {
            switch (RichPresenceTextLanguage)
            {
                case ERichPresenceTextLanguage::Japanese:
                    return godot::String::utf8("総作業時間: %s");
                case ERichPresenceTextLanguage::TraditionalChinese:
                    return godot::String::utf8("總作業時長: %s");
                case ERichPresenceTextLanguage::SimplifiedChinese:
                    return godot::String::utf8("总作业时长: %s");
                default:
                    return godot::String::utf8("Total working time: %s");
            }
        }
        case ERichPresenceTextType::LargeImageText:
        {
            return "CLIP STUDIO PAINT Ver.%s";
        }
        default:
            return {};
    }
}

[[nodiscard]] CspDiscordRpcGdCppWorkData GetCspWorkCacheData(const std::filesystem::path& CspWorkCachePath)
{
    CspDiscordRpcGdCppWorkData WorkData;
    if (CspWorkCachePath.empty())
    {
        return WorkData;
    }

    const std::filesystem::path CatalogPath = CspWorkCachePath / "catalog.xml";
    if (std::filesystem::exists(CatalogPath))
    {
        godot::Ref<godot::XMLParser> XmlParser;
        XmlParser.instantiate();
        if (XmlParser->open(ToGodotString(CatalogPath)) == godot::OK)
        {
            std::vector<godot::String> CurrentXmlPath;
            bool bInsidePngFile = false;

            while (XmlParser->read() == godot::OK)
            {
                const godot::XMLParser::NodeType NodeType = XmlParser->get_node_type();
                if (NodeType == godot::XMLParser::NODE_ELEMENT)
                {
                    const godot::String NodeName = XmlParser->get_node_name();
                    CurrentXmlPath.push_back(NodeName);

                    if (MatchesXmlPath(CurrentXmlPath, { "archive", "catalog", "name" }) && WorkData.Name.is_empty())
                    {
                        WorkData.Name = ReadXmlTextValue(XmlParser);
                    }
                    else if (MatchesXmlPath(CurrentXmlPath, { "archive", "catalog", "groups", "group", "tool" }) && WorkData.CspVersion.is_empty())
                    {
                        WorkData.CspVersion = XmlParser->get_named_attribute_value_safe("version");
                    }
                    else if (MatchesXmlPath(CurrentXmlPath, { "archive", "files", "file" }))
                    {
                        bInsidePngFile = XmlParser->get_named_attribute_value_safe("mime").contains("image/png");
                    }
                    else if (bInsidePngFile && MatchesXmlPath(CurrentXmlPath, { "archive", "files", "file", "path" }) && WorkData.ThumbnailPath.is_empty())
                    {
                        const godot::String RelativeThumbnailPath = ReadXmlTextValue(XmlParser);
                        if (!RelativeThumbnailPath.is_empty())
                        {
                            WorkData.ThumbnailPath = ToGodotString(CspWorkCachePath / ToPath(RelativeThumbnailPath));
                        }
                    }

                    if (XmlParser->is_empty() && !CurrentXmlPath.empty())
                    {
                        CurrentXmlPath.pop_back();
                    }
                }
                else if (NodeType == godot::XMLParser::NODE_ELEMENT_END)
                {
                    if (XmlParser->get_node_name() == godot::String("file"))
                    {
                        bInsidePngFile = false;
                    }

                    if (!CurrentXmlPath.empty())
                    {
                        CurrentXmlPath.pop_back();
                    }
                }
            }
        }
    }

    const std::filesystem::path WorkingTimePath = CspWorkCachePath / "workingTime.json";
    if (std::filesystem::exists(WorkingTimePath))
    {
        std::ifstream WorkingTimeStream(WorkingTimePath, std::ios::binary);
        if (WorkingTimeStream.is_open())
        {
            const std::string WorkingTimeJson{ std::istreambuf_iterator<char>(WorkingTimeStream), std::istreambuf_iterator<char>() };
            const godot::Variant ParsedJson = godot::JSON::parse_string(godot::String(WorkingTimeJson.c_str()));
            if (ParsedJson.get_type() == godot::Variant::DICTIONARY)
            {
                const godot::Dictionary WorkingTimeDictionary = ParsedJson;
                if (WorkingTimeDictionary.has("totalworkingtime"))
                {
                    const int64_t TotalWorkingTimeMilliseconds = static_cast<int64_t>(WorkingTimeDictionary["totalworkingtime"]);
                    WorkData.TotalWorkingTime = ConvertMillisecondsToDHMS(TotalWorkingTimeMilliseconds);
                }
            }
        }
    }

    if (WorkData.Name.is_empty())
    {
        WorkData.Name = godot::String(CspWorkCachePath.filename().wstring().c_str());
    }

    if (WorkData.ThumbnailPath.is_empty())
    {
        const std::filesystem::path DefaultThumbnailPath = CspWorkCachePath / "thumbnail" / "thumbnail.png";
        if (std::filesystem::exists(DefaultThumbnailPath))
        {
            WorkData.ThumbnailPath = ToGodotString(DefaultThumbnailPath);
        }
    }

    WorkData.CacheDataPath = ToGodotString(CspWorkCachePath);
    return WorkData;
}

[[nodiscard]] std::vector<std::filesystem::path> GetPotentialRootPaths(const godot::String& ClipStudioCommonRootPath)
{
    std::vector<std::filesystem::path> CandidateRoots;

    const godot::OS* OperatingSystem = godot::OS::get_singleton();
    const godot::String LocalAppData = OperatingSystem->get_environment("LOCALAPPDATA");
    const godot::String AppData = OperatingSystem->get_environment("APPDATA");
    const godot::String UserProfile = OperatingSystem->get_environment("USERPROFILE");
    const godot::String DocumentsDir = OperatingSystem->get_system_dir(godot::OS::SYSTEM_DIR_DOCUMENTS);

    if (!LocalAppData.is_empty())
    {
        CandidateRoots.emplace_back(ToPath(LocalAppData) / "CELSYS");
        CandidateRoots.emplace_back(ToPath(LocalAppData) / "CELSYSUserData" / "CELSYS" / "CLIPStudioCommon" / "Document");
    }

    if (!AppData.is_empty())
    {
        CandidateRoots.emplace_back(ToPath(AppData) / "CELSYS");
        CandidateRoots.emplace_back(ToPath(AppData) / "CELSYSUserData" / "CELSYS" / "CLIPStudioCommon" / "Document");
    }

    if (!DocumentsDir.is_empty())
    {
        CandidateRoots.emplace_back(ToPath(DocumentsDir) / "CELSYS");
    }

    if (!ClipStudioCommonRootPath.is_empty())
    {
        const std::filesystem::path ConfiguredRootPath = ToPath(ClipStudioCommonRootPath);
        CandidateRoots.push_back(ConfiguredRootPath);

        if (ConfiguredRootPath.filename().wstring() != L"Document")
        {
            CandidateRoots.push_back(ConfiguredRootPath / "Document");
        }
    }

    if (!UserProfile.is_empty())
    {
        CandidateRoots.emplace_back(ToPath(UserProfile) / "Documents" / "CELSYS");
        CandidateRoots.emplace_back(ToPath(UserProfile) / "AppData" / "Roaming" / "CELSYSUserData" / "CELSYS" / "CLIPStudioCommon" / "Document");
    }

    return CandidateRoots;
}

[[nodiscard]] godot::String FindDetectedClipStudioCommonRootPath()
{
    for (const std::filesystem::path& CandidateRoot : GetPotentialRootPaths({}))
    {
        // The work search accepts both CELSYS directories and CLIPStudioCommon/Document.
        const std::filesystem::path ClipStudioCommonPath =
            CandidateRoot.filename() == "Document" ? CandidateRoot.parent_path() : CandidateRoot / "CLIPStudioCommon";

        std::error_code ErrorCode;
        if (!std::filesystem::is_directory(ClipStudioCommonPath, ErrorCode))
        {
            continue;
        }

        const std::filesystem::path NormalizedPath = std::filesystem::weakly_canonical(ClipStudioCommonPath, ErrorCode);
        return ToGodotString(ErrorCode ? ClipStudioCommonPath : NormalizedPath);
    }

    return {};
}

[[nodiscard]] std::vector<std::filesystem::path> GetCandidateRootPaths(const godot::String& ClipStudioCommonRootPath)
{
    const std::vector<std::filesystem::path> CandidateRoots = GetPotentialRootPaths(ClipStudioCommonRootPath);
    std::vector<std::filesystem::path> UniqueRoots;
    std::unordered_set<std::wstring> SeenPaths;

    for (const std::filesystem::path& CandidateRoot : CandidateRoots)
    {
        std::error_code ErrorCode;
        const std::filesystem::path NormalizedPath = std::filesystem::weakly_canonical(CandidateRoot, ErrorCode);
        const std::filesystem::path FinalPath = ErrorCode ? CandidateRoot : NormalizedPath;
        const std::wstring Key = FinalPath.lexically_normal().wstring();

        if (!SeenPaths.insert(Key).second)
        {
            continue;
        }

        if (std::filesystem::exists(FinalPath))
        {
            UniqueRoots.push_back(FinalPath);
        }
    }

    return UniqueRoots;
}

[[nodiscard]] std::vector<CspDiscordRpcGdCppWorkData> DiscoverCspWorks(const godot::String& ClipStudioCommonRootPath)
{
    std::vector<CspDiscordRpcGdCppWorkData> Works;
    std::unordered_set<std::wstring> SeenPaths;

    try
    {
        for (const std::filesystem::path& RootPath : GetCandidateRootPaths(ClipStudioCommonRootPath))
        {
            std::error_code ErrorCode;
            for (const std::filesystem::directory_entry& DirectoryEntry : std::filesystem::recursive_directory_iterator(RootPath, std::filesystem::directory_options::skip_permission_denied, ErrorCode))
            {
                if (ErrorCode || !DirectoryEntry.is_regular_file(ErrorCode))
                {
                    continue;
                }

                const std::filesystem::path EntryPath = DirectoryEntry.path();
                if (EntryPath.filename().wstring() == L"catalog.xml")
                {
                    const std::filesystem::path CacheDirectoryPath = EntryPath.parent_path();
                    const std::wstring EntryKey = CacheDirectoryPath.lexically_normal().wstring();
                    if (!SeenPaths.insert(EntryKey).second)
                    {
                        continue;
                    }

                    const CspDiscordRpcGdCppWorkData WorkData = GetCspWorkCacheData(CacheDirectoryPath);
                    if (!WorkData.CacheDataPath.is_empty())
                    {
                        Works.push_back(WorkData);
                    }

                    continue;
                }

                if (!HasSupportedWorkExtension(EntryPath))
                {
                    continue;
                }

                if (const std::wstring EntryKey = EntryPath.lexically_normal().wstring(); !SeenPaths.insert(EntryKey).second)
                {
                    continue;
                }

                CspDiscordRpcGdCppWorkData WorkData;
                WorkData.Name = godot::String(EntryPath.stem().wstring().c_str());
                WorkData.CacheDataPath = ToGodotString(EntryPath);
                WorkData.ThumbnailPath = "";
                WorkData.CspVersion = "";
                WorkData.TotalWorkingTime = "";
                Works.push_back(WorkData);
            }
        }

        std::sort(Works.begin(), Works.end(), [](const CspDiscordRpcGdCppWorkData& Left, const CspDiscordRpcGdCppWorkData& Right)
        {
            return Left.Name.naturalnocasecmp_to(Right.Name) < 0;
        });
    }
    catch (std::exception& e)
    {
        godot::UtilityFunctions::print("Exception: ", e.what());
    }


    return Works;
}

} // namespace

namespace CspDiscordRpcGdCpp
{

void CspDiscordRpcGdCppMainControl::_bind_methods()
{
    godot::ClassDB::bind_method(godot::D_METHOD("set_rich_presence_text_language", "rich_presence_text_language"), &CspDiscordRpcGdCppMainControl::SetRichPresenceTextLanguage);
    godot::ClassDB::bind_method(godot::D_METHOD("get_rich_presence_text_language"), &CspDiscordRpcGdCppMainControl::GetRichPresenceTextLanguage);
    godot::ClassDB::bind_method(godot::D_METHOD("sync_to_viewport_size"), &CspDiscordRpcGdCppMainControl::SyncToViewportSize);
    godot::ClassDB::bind_method(godot::D_METHOD("on_title_bar_gui_input", "event"), &CspDiscordRpcGdCppMainControl::OnTitleBarGuiInput);
    godot::ClassDB::bind_method(godot::D_METHOD("on_resize_handle_gui_input", "event", "resize_edge"), &CspDiscordRpcGdCppMainControl::OnResizeHandleGuiInput);
    godot::ClassDB::bind_method(godot::D_METHOD("on_choose_csp_work_pressed"), &CspDiscordRpcGdCppMainControl::OnChooseCspWorkPressed);
    godot::ClassDB::bind_method(godot::D_METHOD("on_csp_work_chosen", "work_name", "work_path"), &CspDiscordRpcGdCppMainControl::OnCspWorkChosen);
    godot::ClassDB::bind_method(godot::D_METHOD("on_close_status_indicator_menu_id_pressed", "id"),
                                &CspDiscordRpcGdCppMainControl::OnCloseStatusIndicatorMenuIdPressed);
    godot::ClassDB::bind_method(godot::D_METHOD("on_csp_icon_selected", "selected_index"), &CspDiscordRpcGdCppMainControl::OnCspIconSelected);
    godot::ClassDB::bind_method(godot::D_METHOD("on_rich_presence_text_language_selected", "selected_index"), &CspDiscordRpcGdCppMainControl::OnRichPresenceTextLanguageSelected);
    godot::ClassDB::bind_method(godot::D_METHOD("on_update_presence_pressed"), &CspDiscordRpcGdCppMainControl::OnUpdatePresencePressed);

    ADD_PROPERTY(godot::PropertyInfo(godot::Variant::INT,
                                     "Rich Presence Text Language",
                                     godot::PROPERTY_HINT_ENUM,
                                     godot::String::utf8("English,日本語,繁體中文,简体中文"),
                                     godot::PROPERTY_USAGE_DEFAULT),
                 "set_rich_presence_text_language",
                 "get_rich_presence_text_language");
}

void CspDiscordRpcGdCppMainControl::_ready()
{
    // Editor previews and test scenes do not own the installed application's session.
    const bool Exported = !godot::OS::get_singleton()->has_feature("editor");
    if (Exported)
    {
        const auto Result = Instance.Acquire();
        if (Result != SingleInstance::Result::Primary)
        {
            set_process(false);
            set_process_input(false);
            if (Result == SingleInstance::Result::Failed) ERR_PRINT("Could not acquire the application instance lock.");
            get_tree()->quit(Result == SingleInstance::Result::Failed ? 1 : 0);
            return;
        }
    }
    set_process(Exported);
    set_name("CspDiscordRpcGdCppMainControl");
    set_clip_contents(false);
    set_anchors_and_offsets_preset(godot::Control::PRESET_FULL_RECT);
    set_h_size_flags(godot::Control::SIZE_EXPAND_FILL);
    set_v_size_flags(godot::Control::SIZE_EXPAND_FILL);
    SyncToViewportSize();

    if (godot::Viewport* Viewport = get_viewport())
    {
        Viewport->connect("size_changed", callable_mp(this, &CspDiscordRpcGdCppMainControl::SyncToViewportSize));
    }

    if (godot::SceneTree* SceneTree = get_tree())
    {
        SceneTree->set_auto_accept_quit(false);
    }

    if (godot::Window* OwnerWindow = get_window())
    {
        OwnerWindow->connect("close_requested", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnClosePressed));
    }


    if (!godot::Engine::get_singleton()->is_editor_hint())
    {
        auto* Server = godot::DisplayServer::get_singleton();
        Server->window_set_flag(godot::DisplayServer::WINDOW_FLAG_BORDERLESS, true);
        Server->window_set_flag(godot::DisplayServer::WINDOW_FLAG_RESIZE_DISABLED, false);
        Server->window_set_flag(godot::DisplayServer::WINDOW_FLAG_EXTEND_TO_TITLE, false);
        if (Server->get_name() != "headless")
            Server->window_set_vsync_mode(godot::DisplayServer::VSYNC_ENABLED);
    }
    godot::TranslationServer::get_singleton()->set_locale("en");
    Workspace = Ui::Add<CspWorkspace>(this, "Workspace");
    Workspace->set_anchors_and_offsets_preset(PRESET_FULL_RECT);
    auto* Title = Workspace->Title();
    Title->DragArea->connect("gui_input", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnTitleBarGuiInput));
    Title->connect("minimize_requested", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnMinimizePressed));
    Title->connect("maximize_requested", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnMaximizePressed));
    Title->connect("close_requested", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnClosePressed));
    Workspace->connect("expanded_changed", callable_mp(Workspace, &CspWorkspace::SetExpanded));
    Workspace->connect("page_changed", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnNavigationViewSelectedItemChanged));

    Home = Ui::Add<CspHome>(Workspace->Pages, "HomeContent", true);
    Home->SetLanguageId(godot::String::num_int64(static_cast<int32_t>(RichPresenceTextLanguage)));
    Home->connect("presence_changed", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnDiscordRichPresenceToggled));
    Home->connect("update_requested", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnUpdatePresencePressed));
    Home->connect("browse_requested", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnChooseCspWorkPressed));
    Home->connect("icon_changed", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnChoiceChanged).bind(true));
    Home->connect("language_changed", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnChoiceChanged).bind(false));

    Settings = Ui::Add<CspSettings>(Workspace->Pages, "SettingsContent", true);
    Settings->connect("locale_changed", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnLocaleChanged));
    Settings->connect("path_changed", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnPathChanged));
    Settings->connect("tray_requested", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnCloseActionToggled).bind(static_cast<int32_t>(ECloseAction::MinimizeToSystemTray)));
    Settings->connect("quit_requested", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnCloseActionToggled).bind(static_cast<int32_t>(ECloseAction::Close)));
    RefreshClipStudioCommonRootPathPlaceholder();

    SmallImage = CreateGroup("SmallImageGroup");
    Button1 = CreateGroup("Button1Group");
    Button2 = CreateGroup("Button2Group");
    for (auto* Group : { Button1, Button2 })
    {
        const bool First = Group == Button1;
        Group->SetTitle(First ? "Button 1" : "Button 2");
        Group->SetFirstLabel(First ? "Button1 Label" : "Button2 Label");
        Group->SetSecondLabel(First ? "Button1 URL" : "Button2 URL");
        Group->SetFirstHint(First ? "My Instagram" : "My X");
        Group->SetSecondHint(First ? "www.instagram.com" : "https://x.com");
        Group->SetWarning("Discord may not show activity buttons on your own profile.\nIt might be worth checking from another account to confirm whether they're visible.");
    }
    UpdateNavigationContentVisibility();

    AddResizeHandle("ResizeTopLeft",
                    godot::DisplayServer::WINDOW_EDGE_TOP_LEFT,
                    godot::Control::CURSOR_FDIAGSIZE,
                    0.0f,
                    0.0f,
                    0.0f,
                    0.0f,
                    0.0f,
                    0.0f,
                    ResizeCornerExtent,
                    ResizeCornerExtent);
    AddResizeHandle("ResizeTop",
                    godot::DisplayServer::WINDOW_EDGE_TOP,
                    godot::Control::CURSOR_VSIZE,
                    0.0f,
                    0.0f,
                    1.0f,
                    0.0f,
                    ResizeCornerExtent,
                    0.0f,
                    -ResizeCornerExtent,
                    ResizeBorderThickness);
    AddResizeHandle("ResizeTopRight",
                    godot::DisplayServer::WINDOW_EDGE_TOP_RIGHT,
                    godot::Control::CURSOR_BDIAGSIZE,
                    1.0f,
                    0.0f,
                    1.0f,
                    0.0f,
                    -ResizeCornerExtent,
                    0.0f,
                    0.0f,
                    ResizeCornerExtent);
    AddResizeHandle("ResizeLeft",
                    godot::DisplayServer::WINDOW_EDGE_LEFT,
                    godot::Control::CURSOR_HSIZE,
                    0.0f,
                    0.0f,
                    0.0f,
                    1.0f,
                    0.0f,
                    ResizeCornerExtent,
                    ResizeBorderThickness,
                    -ResizeCornerExtent);
    AddResizeHandle("ResizeRight",
                    godot::DisplayServer::WINDOW_EDGE_RIGHT,
                    godot::Control::CURSOR_HSIZE,
                    1.0f,
                    0.0f,
                    1.0F,
                    1.0F,
                    -ResizeBorderThickness,
                    ResizeCornerExtent,
                    0.0F,
                    -ResizeCornerExtent);
    AddResizeHandle("ResizeBottomLeft",
                    godot::DisplayServer::WINDOW_EDGE_BOTTOM_LEFT,
                    godot::Control::CURSOR_BDIAGSIZE,
                    0.0F,
                    1.0F,
                    0.0F,
                    1.0F,
                    0.0F,
                    -ResizeCornerExtent,
                    ResizeCornerExtent,
                    0.0F);
    AddResizeHandle("ResizeBottom",
                    godot::DisplayServer::WINDOW_EDGE_BOTTOM,
                    godot::Control::CURSOR_VSIZE,
                    0.0F,
                    1.0F,
                    1.0F,
                    1.0F,
                    ResizeCornerExtent,
                    -ResizeBorderThickness,
                    -ResizeCornerExtent,
                    0.0F);
    AddResizeHandle("ResizeBottomRight",
                    godot::DisplayServer::WINDOW_EDGE_BOTTOM_RIGHT,
                    godot::Control::CURSOR_FDIAGSIZE,
                    1.0F,
                    1.0F,
                    1.0F,
                    1.0F,
                    -ResizeCornerExtent,
                    -ResizeCornerExtent,
                    0.0F,
                    0.0F);

    UpdateMaximizeButtonIcon();
    LoadPropertySettings();
}

void CspDiscordRpcGdCppMainControl::_input(const godot::Ref<godot::InputEvent>& Event)
{
    if (!WorkBrowser) Ui::ReleaseEditor(this, Event);
}

void CspDiscordRpcGdCppMainControl::_process(double Delta)
{
    ActivationDelay -= Delta;
    if (ActivationDelay > 0) return;
    ActivationDelay = 0.1;
#if defined(LINUXBSD_ENABLED)
    if (Tray.IsHidden())
    {
        const auto Action = Tray.Poll();
        if (Action == LinuxTray::Action::Quit)
        {
            ExecuteCloseAction(ECloseAction::Close);
            return;
        }
        if (Action == LinuxTray::Action::Restore || Instance.ConsumeActivation())
        {
            Tray.RestoreWindow();
            get_window()->grab_focus();
            UpdateStatusText("Window restored from the system tray.");
        }
        return;
    }
#endif
    if (!Instance.ConsumeActivation()) return;
    if (auto* Owner = get_window())
    {
        if (Owner->get_mode() == godot::Window::MODE_MINIMIZED || (CloseStatusIndicator && CloseStatusIndicator->is_visible()))
            SetWindowVisibility(Owner, true);
        else
            Owner->grab_focus();
        HideCloseStatusIndicator();
        godot::DisplayServer::get_singleton()->window_move_to_foreground(Owner->get_window_id());
    }
}

void CspDiscordRpcGdCppMainControl::_exit_tree()
{
#if defined(LINUXBSD_ENABLED)
    Tray.Close();
#endif
    if (!Workspace) return;
    SavePropertySettings();
    CspDiscordRpcService::Get().Shutdown();
    PresenceStartTimestamp = 0;
    Instance.Release();
}

void CspDiscordRpcGdCppMainControl::SetRichPresenceTextLanguage(int32_t NewRichPresenceTextLanguage)
{
    switch (static_cast<ERichPresenceTextLanguage>(NewRichPresenceTextLanguage))
    {
        case ERichPresenceTextLanguage::English:
        case ERichPresenceTextLanguage::Japanese:
        case ERichPresenceTextLanguage::TraditionalChinese:
        case ERichPresenceTextLanguage::SimplifiedChinese:
            RichPresenceTextLanguage = static_cast<ERichPresenceTextLanguage>(NewRichPresenceTextLanguage);
            break;
        default:
            RichPresenceTextLanguage = ERichPresenceTextLanguage::English;
            break;
    }


    if (Home) Home->SetLanguageId(godot::String::num_int64(static_cast<int32_t>(RichPresenceTextLanguage)));
}

int32_t CspDiscordRpcGdCppMainControl::GetRichPresenceTextLanguage() const
{
    return static_cast<int32_t>(RichPresenceTextLanguage);
}

void CspDiscordRpcGdCppMainControl::SetCspIcon(int32_t NewCspIcon)
{
    switch (static_cast<ECspIcon>(NewCspIcon))
    {
        case ECspIcon::Original:
        case ECspIcon::Version5:
            CspIcon = static_cast<ECspIcon>(NewCspIcon);
            break;
        default:
            CspIcon = ECspIcon::Version5;
            break;
    }


    if (Home) Home->SetIconId(godot::String::num_int64(static_cast<int32_t>(CspIcon)));
}

godot::String CspDiscordRpcGdCppMainControl::GetCspIconLargeImageKey() const
{
    switch (CspIcon)
    {
        case ECspIcon::Original:
            return "https://cdn.discordapp.com/app-icons/1351785436850163733/be7cdabb8b164c564f9e844ba209a2b6.png?size=256";
        case ECspIcon::Version5:
        default:
            return "https://cdn.discordapp.com/app-icons/1542670464470614146/d304a3b4a7fc92092a5c6f906fe85769.png?size=256";
    }
}

void CspDiscordRpcGdCppMainControl::LoadPropertySettings()
{
    const godot::String PropertySettingsJson = ReadPropertySettingsJson();
    if (PropertySettingsJson.is_empty())
    {
        return;
    }

    const godot::Variant ParsedJson = godot::JSON::parse_string(PropertySettingsJson);
    if (ParsedJson.get_type() != godot::Variant::DICTIONARY)
    {
        return;
    }

    const godot::Dictionary PropertySettings = ParsedJson;

    bIsApplyingPropertySettings = true;

    if (PropertySettings.get("InterfaceLocale", "").get_type() == godot::Variant::STRING)
        OnLocaleChanged(PropertySettings.get("InterfaceLocale", "en"));

    if (PropertySettings.has("RichPresenceTextLanguage"))
    {
        SetRichPresenceTextLanguage(static_cast<int32_t>(PropertySettings["RichPresenceTextLanguage"]));
    }

    if (PropertySettings.has("CspIcon"))
    {
        SetCspIcon(static_cast<int32_t>(PropertySettings["CspIcon"]));
    }

    if (PropertySettings.has("CloseAction"))
    {
        switch (static_cast<ECloseAction>(static_cast<int32_t>(PropertySettings["CloseAction"])))
        {
            case ECloseAction::MinimizeToSystemTray:
            case ECloseAction::Close:
                CloseAction = static_cast<ECloseAction>(static_cast<int32_t>(PropertySettings["CloseAction"]));
                break;
            default:
                CloseAction = ECloseAction::MinimizeToSystemTray;
                break;
        }
    }

    Settings->SetQuit(CloseAction == ECloseAction::Close);

    if (PropertySettings.has("SelectedCSPWorkPath"))
    {
        ApplySelectedCspWorkPath(static_cast<godot::String>(PropertySettings["SelectedCSPWorkPath"]), {});
    }

    if (PropertySettings.has("ClipStudioCommonRootPath") && Settings != nullptr)
    {
        Settings->SetPath(static_cast<godot::String>(PropertySettings["ClipStudioCommonRootPath"]));
    }

    if (PropertySettings.has("SmallImageKey") && SmallImage != nullptr)
    {
        SmallImage->SetFirst(static_cast<godot::String>(PropertySettings["SmallImageKey"]));
    }

    if (PropertySettings.has("SmallImageText") && SmallImage != nullptr)
    {
        SmallImage->SetSecond(static_cast<godot::String>(PropertySettings["SmallImageText"]));
    }

    if (PropertySettings.has("Button1Label") && Button1 != nullptr)
    {
        Button1->SetFirst(static_cast<godot::String>(PropertySettings["Button1Label"]));
    }

    if (PropertySettings.has("Button1Url") && Button1 != nullptr)
    {
        Button1->SetSecond(static_cast<godot::String>(PropertySettings["Button1Url"]));
    }

    if (PropertySettings.has("Button2Label") && Button2 != nullptr)
    {
        Button2->SetFirst(static_cast<godot::String>(PropertySettings["Button2Label"]));
    }

    if (PropertySettings.has("Button2Url") && Button2 != nullptr)
    {
        Button2->SetSecond(static_cast<godot::String>(PropertySettings["Button2Url"]));
    }

    const bool bDiscordRichPresenceEnabled =
        PropertySettings.has("DiscordRichPresenceEnabled") ? static_cast<bool>(PropertySettings["DiscordRichPresenceEnabled"]) : false;

    bIsApplyingPropertySettings = false;

    if (Home != nullptr)
    {
        if (bDiscordRichPresenceEnabled) OnDiscordRichPresenceToggled(true);
    }
}

void CspDiscordRpcGdCppMainControl::SavePropertySettings() const
{
    if (bIsApplyingPropertySettings)
    {
        return;
    }

    godot::Dictionary PropertySettings;
    PropertySettings["InterfaceLocale"] = Settings->GetLocale();
    PropertySettings["CspIcon"] = static_cast<int32_t>(CspIcon);
    PropertySettings["RichPresenceTextLanguage"] = static_cast<int32_t>(RichPresenceTextLanguage);
    PropertySettings["CloseAction"] = static_cast<int32_t>(CloseAction);
    PropertySettings["DiscordRichPresenceEnabled"] =
        Home != nullptr ? Home->GetEnabled() : false;
    PropertySettings["SelectedCSPWorkPath"] = SelectedCSPWorkPath;
    PropertySettings["ClipStudioCommonRootPath"] =
        Settings != nullptr ? Settings->GetPath().strip_edges() : godot::String();
    PropertySettings["SmallImageKey"] = SmallImage != nullptr ? SmallImage->GetFirst() : godot::String();
    PropertySettings["SmallImageText"] = SmallImage != nullptr ? SmallImage->GetSecond() : godot::String();
    PropertySettings["Button1Label"] = Button1 != nullptr ? Button1->GetFirst() : godot::String();
    PropertySettings["Button1Url"] = Button1 != nullptr ? Button1->GetSecond() : godot::String();
    PropertySettings["Button2Label"] = Button2 != nullptr ? Button2->GetFirst() : godot::String();
    PropertySettings["Button2Url"] = Button2 != nullptr ? Button2->GetSecond() : godot::String();

    const godot::String PropertySettingsJson = godot::JSON::stringify(PropertySettings, "  ");
    WritePropertySettingsJson(PropertySettingsJson);
}

void CspDiscordRpcGdCppMainControl::ApplySelectedCspWorkPath(const godot::String& WorkPath, const godot::String& FallbackWorkName)
{
    SelectedCSPWorkPath = WorkPath;
    SelectedCspWorkData = {};

    godot::String DisplayWorkName = FallbackWorkName;

    if (!WorkPath.is_empty())
    {
        SelectedCspWorkData = GetCspWorkCacheData(ToPath(WorkPath));
        if (SelectedCspWorkData.Name.is_empty())
        {
            SelectedCspWorkData.Name = FallbackWorkName;
        }

        if (DisplayWorkName.is_empty())
        {
            DisplayWorkName = SelectedCspWorkData.Name;
        }

        if (DisplayWorkName.is_empty())
        {
            DisplayWorkName = ToGodotString(ToPath(WorkPath).stem());
        }
    }

    if (Home != nullptr)
    {
        Home->SetWorkLabel(DisplayWorkName.is_empty() ? godot::String("Browse") : DisplayWorkName);
        Home->SetWorkTooltip(WorkPath);
    }

    if (!WorkPath.is_empty())
    {
        StatusWorkName = DisplayWorkName;
        UpdateStatusText(godot::vformat(tr("Selected CSP work: %s"), DisplayWorkName), EStatusTone::SUCCESS);
    }
}

void CspDiscordRpcGdCppMainControl::RefreshClipStudioCommonRootPathPlaceholder() const
{
    if (Settings == nullptr)
    {
        return;
    }

    const godot::String DetectedPath = FindDetectedClipStudioCommonRootPath();
    Settings->SetHint(DetectedPath.is_empty() ? godot::String("No CLIPStudioCommon folder detected") : DetectedPath);
    godot::String TooltipText = tr("Optional. Set this if you moved the CLIPStudioCommon folder away from the default CELSYS locations.");
    if (!DetectedPath.is_empty())
    {
        TooltipText += "\n" + godot::vformat(tr("Detected path: %s"), DetectedPath);
    }

    Settings->SetPathTooltip(TooltipText);
}

void CspDiscordRpcGdCppMainControl::OnCloseActionToggled(bool bToggled, int32_t NewCloseAction)
{
    if (!bToggled || bIsApplyingPropertySettings)
    {
        return;
    }

    CloseAction = static_cast<ECloseAction>(NewCloseAction);
    Settings->SetQuit(CloseAction == ECloseAction::Close);
    SavePropertySettings();
}


CspPropertyGroup* CspDiscordRpcGdCppMainControl::CreateGroup(const godot::String& Name)
{
    auto* Group = Ui::Add<CspPropertyGroup>(Home->Groups, Name, true);
    Group->connect("warning_requested", callable_mp(Workspace, &CspWorkspace::ToggleHint).bind(Group->WarningButton()));
    Group->connect("toggle_requested", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnCollapsiblePropertyGroupToggled).bind(Group));
    Group->connect("first_changed", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnFieldChanged).bind(Group, true));
    Group->connect("second_changed", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnFieldChanged).bind(Group, false));
    return Group;
}

void CspDiscordRpcGdCppMainControl::OnCollapsiblePropertyGroupToggled(CspPropertyGroup* Group)
{
    Group->SetExpanded(!Group->GetExpanded());
}

void CspDiscordRpcGdCppMainControl::OnFieldChanged(godot::String Value, CspPropertyGroup* Group, bool First)
{
    if (First)
        Group->SetFirst(Value);
    else
        Group->SetSecond(Value);
    SavePropertySettings();
}

void CspDiscordRpcGdCppMainControl::OnLocaleChanged(godot::String Locale)
{
    const auto Locales = Settings->GetLocales();
    for (int I = 0; I < Locales.size(); ++I)
    {
        if (godot::String(godot::Dictionary(Locales[I])["id"]) != Locale) continue;
        const bool WorkStatus = !StatusWorkName.is_empty() &&
            Workspace->Status()->GetMessage() == godot::vformat(tr("Selected CSP work: %s"), StatusWorkName);
        Settings->SetLocale(Locale);
        godot::TranslationServer::get_singleton()->set_locale(Locale);
        if (WorkStatus) Workspace->Status()->SetMessage(godot::vformat(tr("Selected CSP work: %s"), StatusWorkName));
        RefreshClipStudioCommonRootPathPlaceholder();
        SavePropertySettings();
        break;
    }
}

void CspDiscordRpcGdCppMainControl::OnPathChanged(godot::String Value)
{
    Settings->SetPath(Value);
    SavePropertySettings();
}

void CspDiscordRpcGdCppMainControl::OnChoiceChanged(godot::String Id, bool Icon)
{
    if (Icon)
        OnCspIconSelected(Id.to_int());
    else
        OnRichPresenceTextLanguageSelected(Id.to_int());
    SavePropertySettings();
}

void CspDiscordRpcGdCppMainControl::EnsureCloseStatusIndicator()
{
    if (CloseStatusIndicator != nullptr)
    {
        return;
    }

    godot::DisplayServer* DisplayServer = godot::DisplayServer::get_singleton();
    if (DisplayServer == nullptr || !DisplayServer->has_feature(godot::DisplayServer::FEATURE_STATUS_INDICATOR))
    {
        return;
    }

    CloseStatusIndicator = memnew(godot::StatusIndicator);
    CloseStatusIndicator->set_name("CloseStatusIndicator");
    CloseStatusIndicator->set_visible(false);
    CloseStatusIndicator->set_tooltip("CspDiscordRpcGd");
    CloseStatusIndicator->set_icon(Ui::Texture("@project/icons/Icon.svg"));
    CloseStatusIndicator->connect("pressed", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnCloseStatusIndicatorPressed));

    CloseStatusIndicatorMenu = memnew(godot::PopupMenu);
    CloseStatusIndicatorMenu->set_name("CloseStatusIndicatorMenu");
    CloseStatusIndicatorMenu->add_item("Show", 0);
    CloseStatusIndicatorMenu->add_item("Exit", 1);
    CloseStatusIndicatorMenu->connect("id_pressed", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnCloseStatusIndicatorMenuIdPressed));
    add_child(CloseStatusIndicatorMenu);
    add_child(CloseStatusIndicator);
    CloseStatusIndicator->set_menu(CloseStatusIndicatorMenu->get_path());
}

void CspDiscordRpcGdCppMainControl::HideCloseStatusIndicator()
{
    if (CloseStatusIndicator != nullptr)
    {
        CloseStatusIndicator->set_visible(false);
    }
}

void CspDiscordRpcGdCppMainControl::ExecuteCloseAction(ECloseAction InCloseAction)
{
    switch (InCloseAction)
    {
        case ECloseAction::MinimizeToSystemTray:
#if defined(LINUXBSD_ENABLED)
            if (Tray.HideWindow(Ui::Texture("@project/icons/Icon.svg")))
            {
                set_process(true);
                UpdateStatusText("Window minimized to the system tray.");
                break;
            }
#endif
            EnsureCloseStatusIndicator();

            if (CloseStatusIndicator != nullptr)
            {
                if (godot::Window* OwnerWindow = get_window())
                {
                    SetWindowVisibility(OwnerWindow, false);
                }

                CloseStatusIndicator->set_visible(true);
                UpdateStatusText("Window minimized to the system tray.");
            }
            else
            {
                if (godot::DisplayServer* DisplayServer = godot::DisplayServer::get_singleton())
                {
                    DisplayServer->window_set_mode(godot::DisplayServer::WINDOW_MODE_MINIMIZED);
                }
                else if (godot::Window* OwnerWindow = get_window())
                {
                    OwnerWindow->set_mode(godot::Window::MODE_MINIMIZED);
                }

                UpdateStatusText("Status indicator is unavailable, so the window was minimized instead.");
            }

            break;
        case ECloseAction::Close:
            if (godot::SceneTree* SceneTree = get_tree())
            {
                SceneTree->quit();
            }

            break;
        default:
            break;
    }
}

void CspDiscordRpcGdCppMainControl::UpdateStatusText(const godot::String& StatusText, EStatusTone StatusTone) const
{

    if (!Workspace) return;
    Workspace->Status()->SetTone(StatusTone == EStatusTone::SUCCESS ? "success" : StatusTone == EStatusTone::ERROR ? "error"
                                                                                                                   : "info");
    Workspace->Status()->SetMessage(StatusText);
}

void CspDiscordRpcGdCppMainControl::SyncToViewportSize()
{
    set_size(get_viewport_rect().size);

    UpdateMaximizeButtonIcon();
}

void CspDiscordRpcGdCppMainControl::CaptureRestoreWindowState()
{
    godot::DisplayServer* DisplayServer = godot::DisplayServer::get_singleton();
    RestoreWindowPosition = DisplayServer->window_get_position();
    RestoreWindowSize = DisplayServer->window_get_size();
    bHasRestoreWindowState = true;
}

void CspDiscordRpcGdCppMainControl::RestoreWindowState(bool bRestorePosition) const
{
    if (!bHasRestoreWindowState)
    {
        return;
    }

    godot::DisplayServer* DisplayServer = godot::DisplayServer::get_singleton();
    DisplayServer->window_set_mode(godot::DisplayServer::WINDOW_MODE_WINDOWED);
    DisplayServer->window_set_size(RestoreWindowSize);

    if (bRestorePosition)
    {
        DisplayServer->window_set_position(RestoreWindowPosition);
    }
}

void CspDiscordRpcGdCppMainControl::RestoreWindowStateForTitleBarDrag(const godot::Vector2& LocalMousePosition) const
{
    if (!bHasRestoreWindowState)
    {
        return;
    }

    godot::DisplayServer* DisplayServer = godot::DisplayServer::get_singleton();
    const godot::Vector2i MaximizedWindowSize = DisplayServer->window_get_size();
    const godot::Vector2i MouseScreenPosition = DisplayServer->mouse_get_position();

    DisplayServer->window_set_mode(godot::DisplayServer::WINDOW_MODE_WINDOWED);
    DisplayServer->window_set_size(RestoreWindowSize);

    const float TitleBarXRatio = MaximizedWindowSize.x > 0 ? LocalMousePosition.x / static_cast<float>(MaximizedWindowSize.x) : 0.0F;
    const int32_t RestoredOffsetX = std::clamp(static_cast<int32_t>(TitleBarXRatio * static_cast<float>(RestoreWindowSize.x)),
                                               0,
                                               std::max(RestoreWindowSize.x - 1, 0));
    const int32_t RestoredOffsetY = std::clamp(static_cast<int32_t>(LocalMousePosition.y),
                                               0,
                                               std::max(RestoreWindowSize.y - 1, 0));

    DisplayServer->window_set_position(godot::Vector2i(MouseScreenPosition.x - RestoredOffsetX, MouseScreenPosition.y - RestoredOffsetY));
}

void CspDiscordRpcGdCppMainControl::UpdateMaximizeButtonIcon()
{

    if (Workspace) Workspace->Title()->SetMaximized(bIsWindowMaximized);
}

void CspDiscordRpcGdCppMainControl::UpdateNavigationContentVisibility() const
{
    bool ShowSettings = Workspace->GetPage() == "settings";
    Home->set_visible(!ShowSettings);
    Settings->set_visible(ShowSettings);
    Workspace->ResetScroll();
}

void CspDiscordRpcGdCppMainControl::OnNavigationViewSelectedItemChanged(godot::String Id)
{
    Workspace->SetPage(Id);
    if (Id == "settings") RefreshClipStudioCommonRootPathPlaceholder();
    UpdateNavigationContentVisibility();
}

void CspDiscordRpcGdCppMainControl::AddResizeHandle(const godot::String& Name,
                                                    godot::DisplayServer::WindowResizeEdge ResizeEdge,
                                                    godot::Control::CursorShape CursorShape,
                                                    float AnchorLeft,
                                                    float AnchorTop,
                                                    float AnchorRight,
                                                    float AnchorBottom,
                                                    float OffsetLeft,
                                                    float OffsetTop,
                                                    float OffsetRight,
                                                    float OffsetBottom)
{
    godot::Control* ResizeHandle = memnew(godot::Control);
    ResizeHandle->set_name(Name);
    ResizeHandle->set_mouse_filter(godot::Control::MOUSE_FILTER_STOP);
    ResizeHandle->set_default_cursor_shape(CursorShape);
    ResizeHandle->set_anchors_preset(godot::Control::PRESET_TOP_LEFT);
    ResizeHandle->set_anchor(godot::SIDE_LEFT, AnchorLeft);
    ResizeHandle->set_anchor(godot::SIDE_TOP, AnchorTop);
    ResizeHandle->set_anchor(godot::SIDE_RIGHT, AnchorRight);
    ResizeHandle->set_anchor(godot::SIDE_BOTTOM, AnchorBottom);
    ResizeHandle->set_offset(godot::SIDE_LEFT, OffsetLeft);
    ResizeHandle->set_offset(godot::SIDE_TOP, OffsetTop);
    ResizeHandle->set_offset(godot::SIDE_RIGHT, OffsetRight);
    ResizeHandle->set_offset(godot::SIDE_BOTTOM, OffsetBottom);
    ResizeHandle->connect("gui_input", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnResizeHandleGuiInput).bind(static_cast<int32_t>(ResizeEdge)));
    add_child(ResizeHandle);
}

void CspDiscordRpcGdCppMainControl::OnTitleBarGuiInput(const godot::Ref<godot::InputEvent>& Event)
{
    const godot::InputEventMouseButton* MouseButtonEvent = godot::Object::cast_to<const godot::InputEventMouseButton>(*Event);
    if (MouseButtonEvent == nullptr || MouseButtonEvent->get_button_index() != godot::MOUSE_BUTTON_LEFT || !MouseButtonEvent->is_pressed())
    {
        return;
    }

    if (MouseButtonEvent->is_double_click())
    {
        if (!bIsWindowMaximized)
        {
            OnMaximizePressed();
        }

        return;
    }

    if (bIsWindowMaximized)
    {
        bIsWindowMaximized = false;
        RestoreWindowStateForTitleBarDrag(MouseButtonEvent->get_position());
        UpdateMaximizeButtonIcon();
    }

    godot::DisplayServer::get_singleton()->window_start_drag();
}

void CspDiscordRpcGdCppMainControl::OnResizeHandleGuiInput(const godot::Ref<godot::InputEvent>& Event, int32_t ResizeEdge)
{
    const godot::InputEventMouseButton* MouseButtonEvent = godot::Object::cast_to<const godot::InputEventMouseButton>(*Event);
    if (MouseButtonEvent == nullptr || MouseButtonEvent->get_button_index() != godot::MOUSE_BUTTON_LEFT || !MouseButtonEvent->is_pressed())
    {
        return;
    }

    godot::DisplayServer::get_singleton()->window_start_resize(static_cast<godot::DisplayServer::WindowResizeEdge>(ResizeEdge));
}

void CspDiscordRpcGdCppMainControl::OnMinimizePressed()
{
#if defined(MACOS_ENABLED)
    if (IsMacOs() && MacOsWindowUtils::MinimizeActiveWindow())
    {
        return;
    }
#endif

    if (godot::DisplayServer* DisplayServer = godot::DisplayServer::get_singleton())
    {
        DisplayServer->window_set_mode(godot::DisplayServer::WINDOW_MODE_MINIMIZED);
    }
}

void CspDiscordRpcGdCppMainControl::OnMaximizePressed()
{
    godot::DisplayServer* DisplayServer = godot::DisplayServer::get_singleton();

    if (bIsWindowMaximized)
    {
        bIsWindowMaximized = false;
        RestoreWindowState(true);
    }
    else
    {
        CaptureRestoreWindowState();
        bIsWindowMaximized = true;
        DisplayServer->window_set_mode(godot::DisplayServer::WINDOW_MODE_MAXIMIZED);
    }

    UpdateMaximizeButtonIcon();
}

void CspDiscordRpcGdCppMainControl::OnClosePressed()
{
    ExecuteCloseAction(CloseAction);
}

void CspDiscordRpcGdCppMainControl::OnChooseCspWorkPressed()
{
    const godot::String ClipStudioCommonRootPath =
        Settings != nullptr ? Settings->GetPath().strip_edges() : godot::String();
    const std::vector<CspDiscordRpcGdCppWorkData> Works = DiscoverCspWorks(ClipStudioCommonRootPath);
    if (Works.empty())
    {
        UpdateStatusText(ClipStudioCommonRootPath.is_empty() ? "No CSP work files were found under the CELSYS folders."
                                                             : "No CSP work files were found. Check the CLIPStudioCommon Root Path setting.");
        return;
    }

    if (WorkBrowser) return;
    Workspace->set_focus_behavior_recursive(FOCUS_BEHAVIOR_DISABLED);
    WorkBrowser = Ui::Add<CspDiscordRpcGdCppWorkBrowser>(this, "WorkBrowser");
    WorkBrowser->connect("work_chosen", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnCspWorkChosen));
    WorkBrowser->connect("tree_exited", callable_mp(this, &CspDiscordRpcGdCppMainControl::OnWorkBrowserTreeExited));
    WorkBrowser->SetWorks(Works);
}

void CspDiscordRpcGdCppMainControl::OnCspWorkChosen(const godot::String& WorkName, const godot::String& WorkPath)
{
    ApplySelectedCspWorkPath(WorkPath, WorkName);
    SavePropertySettings();
}

void CspDiscordRpcGdCppMainControl::OnWorkBrowserTreeExited()
{
    WorkBrowser = nullptr;
    if (is_inside_tree() && !is_queued_for_deletion())
    {
        Workspace->set_focus_behavior_recursive(FOCUS_BEHAVIOR_INHERITED);
        if (Home->is_visible_in_tree()) Home->FocusBrowse();
    }
}

void CspDiscordRpcGdCppMainControl::OnCloseStatusIndicatorPressed(int32_t MouseButton, const godot::Vector2i& MousePosition)
{
    static_cast<void>(MousePosition);

    if (MouseButton != godot::MOUSE_BUTTON_LEFT)
    {
        return;
    }

    if (godot::Window* OwnerWindow = get_window())
    {
        SetWindowVisibility(OwnerWindow, true);
    }

    callable_mp(this, &CspDiscordRpcGdCppMainControl::HideCloseStatusIndicator).call_deferred();
    UpdateStatusText("Window restored from the system tray.");
}

void CspDiscordRpcGdCppMainControl::OnCloseStatusIndicatorMenuIdPressed(int32_t Id)
{
    switch (Id)
    {
        case 0:
            OnCloseStatusIndicatorPressed(godot::MOUSE_BUTTON_LEFT, {});
            break;
        case 1:
            ExecuteCloseAction(ECloseAction::Close);
            break;
        default:
            break;
    }
}

void CspDiscordRpcGdCppMainControl::OnDiscordRichPresenceToggled(bool bToggled)
{
    Home->SetEnabled(bToggled);
    if (bToggled)
    {
        static const godot::String DiscordApplicationId = "1351785436850163733";

        if (!CspDiscordRpcService::Get().Initialize(DiscordApplicationId))
        {
            if (Home != nullptr)
            {
                Home->SetEnabled(false);
                SavePropertySettings();
            }

            UpdateStatusText("Failed to initialize Discord RPC.", EStatusTone::ERROR);
            return;
        }

        PresenceStartTimestamp = static_cast<int64_t>(std::time(nullptr));
        UpdateStatusText("Discord RPC enabled. Press Update Presence to send the latest values.", EStatusTone::SUCCESS);
        OnUpdatePresencePressed();
    }
    else
    {
        CspDiscordRpcService::Get().ClearPresence();
        CspDiscordRpcService::Get().Shutdown();
        PresenceStartTimestamp = 0;
        UpdateStatusText("Discord RPC is disabled.");
    }
    SavePropertySettings();
}

void CspDiscordRpcGdCppMainControl::OnCspIconSelected(int32_t SelectedIndex)
{
    SetCspIcon(SelectedIndex);

    if (CspDiscordRpcService::Get().IsInitialized())
    {
        OnUpdatePresencePressed();
    }
}

void CspDiscordRpcGdCppMainControl::OnRichPresenceTextLanguageSelected(int32_t SelectedIndex)
{
    SetRichPresenceTextLanguage(SelectedIndex);

    if (CspDiscordRpcService::Get().IsInitialized())
    {
        OnUpdatePresencePressed();
    }
}

void CspDiscordRpcGdCppMainControl::OnUpdatePresencePressed()
{
    if (!CspDiscordRpcService::Get().IsInitialized())
    {
        UpdateStatusText("Please enable Discord RPC first.");
        return;
    }

    DiscordRichPresenceData PresenceData;
    PresenceData.State = SelectedCspWorkData.Name.is_empty()
                             ? godot::String()
                             : godot::vformat(GetRichPresenceFormatText(RichPresenceTextLanguage, ERichPresenceTextType::State), SelectedCspWorkData.Name);
    PresenceData.Details = SelectedCspWorkData.TotalWorkingTime.is_empty()
                               ? godot::String()
                               : godot::vformat(GetRichPresenceFormatText(RichPresenceTextLanguage, ERichPresenceTextType::Details), SelectedCspWorkData.TotalWorkingTime);
    PresenceData.LargeImageKey = GetCspIconLargeImageKey();
    PresenceData.LargeImageText = SelectedCspWorkData.CspVersion.is_empty()
                                      ? godot::String()
                                      : godot::vformat(GetRichPresenceFormatText(RichPresenceTextLanguage, ERichPresenceTextType::LargeImageText), SelectedCspWorkData.CspVersion);
    PresenceData.SmallImageKey = SmallImage != nullptr ? SmallImage->GetFirst() : godot::String();
    PresenceData.SmallImageText = SmallImage != nullptr ? SmallImage->GetSecond() : godot::String();
    PresenceData.Button1Label = Button1 != nullptr ? Button1->GetFirst() : godot::String();
    PresenceData.Button1Url = Button1 != nullptr ? Button1->GetSecond() : godot::String();
    PresenceData.Button2Label = Button2 != nullptr ? Button2->GetFirst() : godot::String();
    PresenceData.Button2Url = Button2 != nullptr ? Button2->GetSecond() : godot::String();
    PresenceData.StartTimestamp = PresenceStartTimestamp;

    CspDiscordRpcService::Get().UpdatePresence(PresenceData);
    UpdateStatusText("Presence update sent. Discord must be running locally for it to appear.");
}

} // namespace CspDiscordRpcGdCpp
