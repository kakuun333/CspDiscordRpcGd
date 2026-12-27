cmake_minimum_required(VERSION 3.25)

# Build a Universal 2 library by default so the same GDExtension can be loaded
# by both Intel and Apple Silicon Macs.  macOS 10.15 is the oldest deployment
# target supported by the C++ standard library features used by Glaze; Apple
# Silicon itself requires macOS 11.0 or newer.
# Both values remain normal CMake cache variables and can be overridden with
# -DCMAKE_OSX_ARCHITECTURES=... and -DCMAKE_OSX_DEPLOYMENT_TARGET=....
if(APPLE)
    if(NOT DEFINED CMAKE_OSX_ARCHITECTURES OR CMAKE_OSX_ARCHITECTURES STREQUAL "")
        set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS target architectures")
    endif()

    if(NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET OR CMAKE_OSX_DEPLOYMENT_TARGET STREQUAL "")
        if(DEFINED ENV{MACOSX_DEPLOYMENT_TARGET} AND NOT "$ENV{MACOSX_DEPLOYMENT_TARGET}" STREQUAL "")
            set(CMAKE_OSX_DEPLOYMENT_TARGET "$ENV{MACOSX_DEPLOYMENT_TARGET}" CACHE STRING "Minimum macOS version")
        else()
            set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")
        endif()
    endif()
endif()

project(CspDiscordRpcGdCpp LANGUAGES CXX)

if(APPLE)
    enable_language(OBJCXX)
endif()

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/CMake")
include(BuildDefaults)
include(EmbeddedBinaryResources)
include(EmbeddedSvgResources)
include(GodotExtension)

configure_cpp_defaults(STANDARD 23)
detect_godot_platform(PLATFORM ARCH)

set(DISCORD_PRESENCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Dependencies/discord-presence")
set(FMT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Dependencies/fmt")
set(GLAZE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Dependencies/glaze")

# Generate Resource SVG
set(RESOURCE_SVG_FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Icon.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Collapse.svg"
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/Warning.svg"
)

file(GLOB CFUC_ICONS CONFIGURE_DEPENDS "Resources/Icons/Standard/*.svg")
list(APPEND RESOURCE_SVG_FILES ${CFUC_ICONS})

generate_embedded_svg_header(GENERATED_SVG_HEADER
        NAMESPACE "${PROJECT_NAME}::EmbeddedSvgResources"
        FILES ${RESOURCE_SVG_FILES}
)

set(RESOURCE_BINARY_FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/CspIconOriginal.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/CspIconVersion5.png"
)

generate_embedded_binary_header(GENERATED_BINARY_HEADER
        NAMESPACE "${PROJECT_NAME}::EmbeddedBinaryResources"
        FILES ${RESOURCE_BINARY_FILES}
)


if(UNIX)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()

set(DISCORD_RPC_BUILD_TESTS OFF CACHE BOOL "Build discord-presence tests" FORCE)
set(FMT_DOC OFF CACHE BOOL "Generate fmt documentation" FORCE)
set(FMT_INSTALL OFF CACHE BOOL "Generate fmt install target" FORCE)
set(FMT_TEST OFF CACHE BOOL "Build fmt tests" FORCE)
add_subdirectory("${FMT_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/Dependencies/fmt")
add_subdirectory("${GLAZE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/Dependencies/glaze")
add_subdirectory("${DISCORD_PRESENCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/Dependencies/discord-presence")

option(GODOT_COMPACT_STATIC "Link the extension into the Compact export template" OFF)
if(GODOT_COMPACT_STATIC)
    if(NOT PLATFORM MATCHES "^(windows|linux)$")
        message(FATAL_ERROR "Compact static linking supports Windows and Linux only")
    endif()
    set(extension_type STATIC)
else()
    set(extension_type SHARED)
endif()
file(GLOB_RECURSE UI_SOURCES CONFIGURE_DEPENDS "Source/Ui/*.cpp" "Source/Ui/*.h")
add_library(${PROJECT_NAME} ${extension_type}
        ${UI_SOURCES}
        Source/RegisterTypes.cpp
        Source/Platform/SingleInstance.cpp
        Source/Platform/SingleInstance.h
        Source/CspDiscordRpcService.cpp
        Source/CspDiscordRpcService.h
        Source/CspDiscordRpcGdCppMainControl.cpp
        Source/CspDiscordRpcGdCppMainControl.h
        Source/CspDiscordRpcGdCppWorkData.h
        Source/CspDiscordRpcGdCppWorkBrowser.cpp
        Source/CspDiscordRpcGdCppWorkBrowser.h
        ${GENERATED_BINARY_HEADER}
        ${GENERATED_SVG_HEADER}
)

# Include Directories
target_include_directories(${PROJECT_NAME} PUBLIC
        Source
        ${CMAKE_CURRENT_BINARY_DIR}
        ${GODOT_CPP_DIR}
        ${GODOT_CPP_INCLUDE}
        ${GODOT_CPP_DIR}/gdextension
        ${GODOT_CPP_DIR}/gen/include
)

target_godot_cpp(${PROJECT_NAME}
        PLATFORM "${PLATFORM}"
        ARCH "${ARCH}"
)

set_gdextension_output(${PROJECT_NAME}
        PLATFORM "${PLATFORM}"
        ARCH "${ARCH}"
        PROJECT_BIN_DIR "${GODOT_PROJECT_BIN_DIR}"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
        discord-rpc
        fmt::fmt
        glaze::glaze
)

if(PLATFORM STREQUAL "linux")
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(LINUX_TRAY REQUIRED IMPORTED_TARGET libsystemd x11)
    target_sources(${PROJECT_NAME} PRIVATE Source/Platform/LinuxTray.cpp)
    target_link_libraries(${PROJECT_NAME} PRIVATE PkgConfig::LINUX_TRAY)
endif()

if(GODOT_COMPACT_STATIC)
    # Godot loads the extension through its initialization function at scene startup.
    set(module_dir "${CMAKE_CURRENT_BINARY_DIR}/CompactModules/static_gdextension")
    foreach(file IN ITEMS config.py SCsub register_types.h register_types.cpp)
        configure_file("CompactModule/${file}" "${module_dir}/${file}" COPYONLY)
    endforeach()
    # Static archives do not carry their transitive link inputs to SCons.
    file(GENERATE OUTPUT "${module_dir}/libraries.txt"
        CONTENT "$<TARGET_FILE:${PROJECT_NAME}>\n$<TARGET_FILE:discord-rpc>\n$<TARGET_FILE:fmt>\n${GODOT_CPP_LIB_RELEASE}\n"
        CONDITION "$<CONFIG:Release>")
elseif(PLATFORM STREQUAL "linux" AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # Godot can export its own libstdc++ symbols. Keep the extension's C++
    # runtime private so streams and locales use the same allocator throughout.
    target_link_options(${PROJECT_NAME} PRIVATE
            -static-libstdc++ -static-libgcc "LINKER:--exclude-libs,ALL"
    )
endif()

if(APPLE)
    target_sources(${PROJECT_NAME} PRIVATE
            Source/Platform/MacOsWindowUtils.h
            Source/Platform/MacOsWindowUtils.mm
    )

    find_library(APPKIT_FRAMEWORK AppKit REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE "${APPKIT_FRAMEWORK}")

    set_target_properties(${PROJECT_NAME} PROPERTIES
            OBJCXX_STANDARD 23
            OBJCXX_STANDARD_REQUIRED ON
            OBJCXX_EXTENSIONS OFF
            MACOSX_RPATH ON
            BUILD_RPATH "@loader_path"
            INSTALL_RPATH "@loader_path"
            INSTALL_NAME_DIR "@rpath"
    )
endif()

if(NOT GODOT_PROJECT_BIN_DIR)
    message(WARNING "GODOT_PROJECT_BIN_DIR is not defined. Please set it as a CMake Cache Variable, otherwise automatic deployment of dynamic libraries will be skipped.")
endif()
