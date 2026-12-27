include_guard(GLOBAL)

# Add godot-cpp include paths, link the matching debug/release library, and define Godot debug macros.
function(target_godot_cpp target)
    set(options)
    set(one_value_args GODOT_CPP_DIR PLATFORM ARCH)
    set(multi_value_args)
    cmake_parse_arguments(GODOT "${options}" "${one_value_args}" "${multi_value_args}" ${ARGN})

    if(NOT GODOT_GODOT_CPP_DIR)
        set(GODOT_GODOT_CPP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Dependencies/godot-cpp")
    endif()

    if(NOT GODOT_PLATFORM)
        message(FATAL_ERROR "target_godot_cpp requires PLATFORM")
    endif()

    if(NOT GODOT_ARCH)
        message(FATAL_ERROR "target_godot_cpp requires ARCH")
    endif()

    set(godot_cpp_include "${GODOT_GODOT_CPP_DIR}/include")
    set(godot_cpp_lib_dir "${GODOT_GODOT_CPP_DIR}/bin")

    target_include_directories(${target} PUBLIC
            "${GODOT_GODOT_CPP_DIR}"
            "${godot_cpp_include}"
            "${GODOT_GODOT_CPP_DIR}/gdextension"
            "${GODOT_GODOT_CPP_DIR}/gen/include"
    )

    find_library(GODOT_CPP_LIB_DEBUG
            NAMES
            godot-cpp.${GODOT_PLATFORM}.template_debug.${GODOT_ARCH}
            godot-cpp.${GODOT_PLATFORM}.template_debug.dev.${GODOT_ARCH}
            PATHS "${godot_cpp_lib_dir}"
            NO_DEFAULT_PATH
    )

    find_library(GODOT_CPP_LIB_RELEASE
            NAMES
            godot-cpp.${GODOT_PLATFORM}.template_release.${GODOT_ARCH}
            godot-cpp.${GODOT_PLATFORM}.template_release.dev.${GODOT_ARCH}
            PATHS "${godot_cpp_lib_dir}"
            NO_DEFAULT_PATH
    )

    if(CMAKE_CONFIGURATION_TYPES)
        if(NOT GODOT_CPP_LIB_DEBUG)
            message(FATAL_ERROR "godot-cpp debug library not found in: ${godot_cpp_lib_dir}")
        endif()
        if(NOT GODOT_CPP_LIB_RELEASE)
            message(FATAL_ERROR "godot-cpp release library not found in: ${godot_cpp_lib_dir}")
        endif()
    elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
        if(NOT GODOT_CPP_LIB_RELEASE)
            message(FATAL_ERROR "godot-cpp release library not found in: ${godot_cpp_lib_dir}")
        endif()
    else()
        if(NOT GODOT_CPP_LIB_DEBUG)
            message(FATAL_ERROR "godot-cpp debug library not found in: ${godot_cpp_lib_dir}")
        endif()
    endif()

    target_link_libraries(${target} PRIVATE
            $<$<CONFIG:Debug>:${GODOT_CPP_LIB_DEBUG}>
            $<$<CONFIG:RelWithDebInfo>:${GODOT_CPP_LIB_DEBUG}>
            $<$<CONFIG:Release>:${GODOT_CPP_LIB_RELEASE}>
    )

    target_compile_definitions(${target} PUBLIC
            $<$<CONFIG:Debug>:
            DEBUG_ENABLED
            HOT_RELOAD_ENABLED
            TOOLS_ENABLED
            >
            $<$<CONFIG:RelWithDebInfo>:
            DEBUG_ENABLED
            HOT_RELOAD_ENABLED
            TOOLS_ENABLED
            >
            $<$<CXX_COMPILER_ID:MSVC>:
            TYPED_METHOD_BIND
            >
    )

    if(GODOT_PLATFORM STREQUAL "macos")
        target_compile_definitions(${target} PUBLIC MACOS_ENABLED UNIX_ENABLED)
    elseif(GODOT_PLATFORM STREQUAL "linux")
        target_compile_definitions(${target} PUBLIC LINUXBSD_ENABLED UNIX_ENABLED)
    elseif(GODOT_PLATFORM STREQUAL "windows")
        target_compile_definitions(${target} PUBLIC WINDOWS_ENABLED)
    endif()
endfunction()

# Link in the private CMake build tree and publish the shared platform/architecture/configuration artifact.
function(set_gdextension_output target)
    set(options)
    set(one_value_args PLATFORM ARCH BUILD_TYPE OUTPUT_DIR PROJECT_BIN_DIR)
    set(multi_value_args)
    cmake_parse_arguments(OUTPUT "${options}" "${one_value_args}" "${multi_value_args}" ${ARGN})

    if(NOT OUTPUT_PLATFORM)
        message(FATAL_ERROR "set_gdextension_output requires PLATFORM")
    endif()

    if(NOT OUTPUT_ARCH)
        message(FATAL_ERROR "set_gdextension_output requires ARCH")
    endif()

    if(NOT OUTPUT_OUTPUT_DIR)
        if(OUTPUT_PLATFORM STREQUAL "windows")
            set(platform_directory "Windows")
        elseif(OUTPUT_PLATFORM STREQUAL "linux")
            set(platform_directory "Linux")
        elseif(OUTPUT_PLATFORM STREQUAL "macos")
            set(platform_directory "macOS")
        else()
            set(platform_directory "${OUTPUT_PLATFORM}")
        endif()

        get_filename_component(build_root "${CMAKE_CURRENT_SOURCE_DIR}/Build" ABSOLUTE)
        set(OUTPUT_OUTPUT_DIR "${build_root}/${platform_directory}/${OUTPUT_ARCH}")
    endif()
    set(output_directory "${OUTPUT_OUTPUT_DIR}/$<CONFIG>")
    # Each CMake tree owns its link outputs, including import libraries and
    # debug symbols. A different generator cannot overwrite these files.
    set(link_directory "${CMAKE_CURRENT_BINARY_DIR}/Artifacts/$<CONFIG>")

    if(NOT OUTPUT_BUILD_TYPE)
        set(OUTPUT_BUILD_TYPE "$<IF:$<CONFIG:Release>,release,debug>")
    endif()

    set(output_name "${target}.${OUTPUT_PLATFORM}.${OUTPUT_BUILD_TYPE}.${OUTPUT_ARCH}")

    set_target_properties(${target} PROPERTIES
            PREFIX ""
            OUTPUT_NAME "${output_name}"

            RUNTIME_OUTPUT_DIRECTORY "${link_directory}"
            LIBRARY_OUTPUT_DIRECTORY "${link_directory}"
            ARCHIVE_OUTPUT_DIRECTORY "${link_directory}"
            PDB_OUTPUT_DIRECTORY "${link_directory}"
    )

    set(deploy_commands
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${output_directory}"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "$<TARGET_FILE:${target}>"
                    "${output_directory}/$<TARGET_FILE_NAME:${target}>"
    )
    if(OUTPUT_PROJECT_BIN_DIR AND NOT GODOT_COMPACT_STATIC)
        cmake_path(CONVERT "${OUTPUT_PROJECT_BIN_DIR}" TO_CMAKE_PATH_LIST project_bin_directory NORMALIZE)
        list(APPEND deploy_commands
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${project_bin_directory}"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                        "$<TARGET_FILE:${target}>"
                        "${project_bin_directory}/$<TARGET_FILE_NAME:${target}>"
        )
    endif()

    # Publish when the library is linked directly. The always-run artifacts
    # target additionally restores the correct library on generator switches
    # or when the shared output has been removed, without forcing a relink.
    add_custom_command(TARGET ${target} POST_BUILD
            ${deploy_commands}
            COMMENT "Publishing $<TARGET_FILE_NAME:${target}>"
            VERBATIM
    )
    add_custom_target(${target}Artifacts ALL
            ${deploy_commands}
            COMMENT "Publishing GDExtension artifacts"
            VERBATIM
    )
    add_dependencies(${target}Artifacts ${target})

    if(MSVC)
        target_link_options(${target} PRIVATE
                $<$<CONFIG:Debug,RelWithDebInfo>:/DEBUG:FULL>
        )
    endif()
endfunction()
