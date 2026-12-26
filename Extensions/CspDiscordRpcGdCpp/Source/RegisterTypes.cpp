#include "CspDiscordRpcGdCppMainControl.h"
#include "CspDiscordRpcGdCppWorkBrowser.h"
#include "Ui/Components/Project/CspHome.h"
#include "Ui/Components/Project/CspPropertyGroup.h"
#include "Ui/Components/Project/CspSettings.h"
#include "Ui/Components/Project/CspStatusBar.h"
#include "Ui/Components/Project/CspTitleBar.h"
#include "Ui/Components/Project/CspWorkDialog.h"
#include "Ui/Components/Project/CspWorkPicker.h"
#include "Ui/Components/Project/CspWorkTile.h"
#include "Ui/Components/Project/CspWorkspace.h"
#include "Ui/Components/Standard/CfucDialog.h"
#include "Ui/Components/Standard/CfucSearch.h"
#include "Ui/Components/Standard/CfucBadge.h"
#include "Ui/Components/Standard/CfucButton.h"
#include "Ui/Components/Standard/CfucExposedDropdownMenu.h"
#include "Ui/Components/Standard/CfucGridView.h"
#include "Ui/Components/Standard/CfucIconButton.h"
#include "Ui/Components/Standard/CfucImage.h"
#include "Ui/Components/Standard/CfucNavigationRail.h"
#include "Ui/Components/Standard/CfucRadioButton.h"
#include "Ui/Components/Standard/CfucScrollView.h"
#include "Ui/Components/Standard/CfucScrollbar.h"
#include "Ui/Components/Standard/CfucSwitch.h"
#include "Ui/Components/Standard/CfucTextField.h"
#include "Ui/Components/Standard/CfucTooltip.h"
#include "Ui/Components/Standard/CfucVerticalMenu.h"
#include "godot_cpp/core/class_db.hpp"
#include "godot_cpp/godot.hpp"

// Initialization function: register classes.
void InitializeModule(godot::ModuleInitializationLevel InitLevel)
{
    // Register scene-level classes.
    if (InitLevel == godot::MODULE_INITIALIZATION_LEVEL_SCENE)
    {
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucVerticalMenu);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucTextField);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucSwitch);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucTooltip);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucScrollView);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucScrollbar);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucRadioButton);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucNavigationRail);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucImage);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucIconButton);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucGridView);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucExposedDropdownMenu);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucButton);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucBadge);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucSearch);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CfucDialog);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CspWorkTile);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CspWorkspace);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CspWorkPicker);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CspWorkDialog);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CspTitleBar);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CspStatusBar);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CspSettings);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CspPropertyGroup);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CspHome);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CspDiscordRpcGdCppMainControl);
        GDREGISTER_CLASS(CspDiscordRpcGdCpp::CspDiscordRpcGdCppWorkBrowser);
    }

    // Register editor-level classes.
    if (InitLevel == godot::MODULE_INITIALIZATION_LEVEL_EDITOR)
    {
    }
}

// Shutdown function.
void UninitializeModule(godot::ModuleInitializationLevel InitLevel)
{
    // Intentionally empty.
}

// Entry point recognized by Godot when loading the extension DLL.
extern "C"
{
GDExtensionBool GDE_EXPORT CspDiscordRpcGdCppEntryPoint(
    GDExtensionInterfaceGetProcAddress p_get_proc_address,
    const GDExtensionClassLibraryPtr p_library,
    GDExtensionInitialization* r_initialization)
{
    // Initialize the binding object.
    godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

    // Hook up init and shutdown callbacks.
    init_obj.register_initializer(InitializeModule);
    init_obj.register_terminator(UninitializeModule);

    // Set the minimum initialization level.
    init_obj.set_minimum_library_initialization_level(godot::MODULE_INITIALIZATION_LEVEL_SCENE);

    return init_obj.init();
}
} // extern "C"
