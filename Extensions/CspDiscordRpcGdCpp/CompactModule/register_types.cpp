#include "register_types.h"
#include "core/extension/gdextension_manager.h"

// Keep godot-cpp headers separate from the engine's own class definitions.
extern "C" GDExtensionBool CspDiscordRpcGdCppEntryPoint(
    GDExtensionInterfaceGetProcAddress, GDExtensionClassLibraryPtr, GDExtensionInitialization*);

void initialize_static_gdextension_module(ModuleInitializationLevel Level)
{
    if (Level != MODULE_INITIALIZATION_LEVEL_SCENE) return;

    const GDExtensionInitializationFunction Entry = CspDiscordRpcGdCppEntryPoint;
    const auto Status = GDExtensionManager::get_singleton()->load_extension_from_function(
        "libgodot://CspDiscordRpcGdCpp", &Entry);
    ERR_FAIL_COND_MSG(Status != GDExtensionManager::LOAD_STATUS_OK, "Failed to initialize CspDiscordRpcGdCpp.");
}

void uninitialize_static_gdextension_module(ModuleInitializationLevel)
{
    // GDExtensionManager owns shutdown and deinitialization for all levels.
}
