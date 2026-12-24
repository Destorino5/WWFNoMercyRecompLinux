# Keep the upstream gitlinks intact. Compile patched copies in the build tree
# and fail at configure time if a dependency update invalidates a patch.
find_program(PATCH_EXECUTABLE patch REQUIRED)
function(linux_patch_file target source result)
    get_target_property(base ${target} SOURCE_DIR)
    set(input "${base}/${source}")
    get_filename_component(name "${source}" NAME)
    set(diff "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/patches/${name}.patch")
    set(output "${CMAKE_CURRENT_BINARY_DIR}/linux/${name}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${input}" "${diff}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/linux")
    execute_process(COMMAND "${PATCH_EXECUTABLE}" -s -f -F 0
            -o "${output}.tmp" "${input}" "${diff}"
        COMMAND_ERROR_IS_FATAL ANY)
    set(extras "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/megamix/pyro_${name}.patch")
    if (APPLE)
        list(APPEND extras "${CMAKE_SOURCE_DIR}/macos/patches/${name}.patch")
    endif()
    foreach(extra IN LISTS extras)
        if (NOT EXISTS "${extra}")
            continue()
        endif()
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${extra}")
        execute_process(COMMAND "${PATCH_EXECUTABLE}" -s -f -F 0
            -o "${output}.pass" "${output}.tmp" "${extra}" COMMAND_ERROR_IS_FATAL ANY)
        file(RENAME "${output}.pass" "${output}.tmp")
    endforeach()
    configure_file("${output}.tmp" "${output}" COPYONLY)
    file(REMOVE "${output}.tmp")
    set(${result} "${output}" PARENT_SCOPE)
endfunction()

function(linux_patch target source)
    linux_patch_file(${target} "${source}" output)
    get_target_property(base ${target} SOURCE_DIR)
    set(input "${base}/${source}")
    set_source_files_properties("${input}" TARGET_DIRECTORY ${target} PROPERTIES HEADER_FILE_ONLY TRUE)
    get_filename_component(source_dir "${input}" DIRECTORY)
    set_source_files_properties("${output}" TARGET_DIRECTORY ${target} PROPERTIES
        INCLUDE_DIRECTORIES "${source_dir};${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    target_sources(${target} PRIVATE "${output}")
endfunction()

# Present the newly latched framebuffer during one-retrace match draws.
linux_patch(ultramodern src/events.cpp)

# GCC's standard library requires explicit function-pointer conversions.
linux_patch(librecomp src/mods.cpp)
linux_patch(librecomp src/recomp.cpp)
linux_patch(librecomp src/pi.cpp)
if (APPLE)
    linux_patch(librecomp src/save_backups.cpp)
    linux_patch(recompui src/config/graphics_presets.cpp)
endif()
if (NFD_PORTAL)
    # A session bus isn't guaranteed in a container or in a minimal gamescope session.
    linux_patch(nfd nfd_portal.cpp)
endif()

if (NOT APPLE)
    # Vulkan can present scRGB on supporting compositors.
    linux_patch(rt64 src/render/rt64_hdr_output.cpp)
endif()
linux_patch(recompui src/config/ui_config.cpp)
linux_patch(recompui src/config/ui_config_page_controls.cpp)
linux_patch(recompui src/config/ui_config_tab_graphics.cpp)
if (TARGET recompui_wcw_tests)
    target_sources(recompui_wcw_tests PRIVATE "${CMAKE_CURRENT_LIST_DIR}/test_frame_rate.cpp")
endif()
linux_patch(recompui src/config/ui_config_option.cpp)
linux_patch(recompui src/config/ui_config_page_options_menu.cpp)
linux_patch(recompui src/elements/ui_radio.cpp)
linux_patch(recompui src/elements/ui_modal.cpp)

if (NOT APPLE)
    # Use a single Vulkan backend header for Plume and both direct RT64 consumers.
    linux_patch_file(plume plume_vulkan.h vk_header)
    linux_patch(plume plume_vulkan.cpp)
    set_source_files_properties(
        "${RT64DIR}/src/gui/rt64_inspector.cpp" "${RT64DIR}/src/render/rt64_crt_filter.cpp"
        TARGET_DIRECTORY rt64 PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}/linux")
endif()
linux_patch(rt64 src/hle/rt64_state.cpp)
linux_patch(rt64 src/gbi/rt64_gbi_rdp.cpp)
linux_patch(rt64 src/hle/rt64_workload.cpp)
linux_patch(rt64 src/hle/rt64_workload_queue.cpp)
linux_patch(rt64 src/hle/rt64_present_queue.cpp)
linux_patch(rt64 src/render/rt64_framebuffer_renderer.cpp)
if (TARGET rt64_wcw_tests)
    target_sources(rt64_wcw_tests PRIVATE "${CMAKE_CURRENT_LIST_DIR}/test_match_hud.cpp")
endif()
linux_patch(rt64 src/render/rt64_transform_processor.cpp)
if (NOT APPLE)
    linux_patch(rt64 src/render/rt64_wcw_raytracer.cpp)
    linux_patch(rt64 src/render/rt64_shader_library.cpp)

    # Only the two AKI compute passes need Shader Model 6.5. The rest of RT64
    # keeps its original SPIR-V target. Reuse the pinned DXC and file_to_c.
    function(linux_rt_shader name)
        linux_patch_file(rt64 "src/shaders/${name}.hlsl" input)
        set(DXC_SPV_OPTS -spirv -fspv-target-env=vulkan1.2 -fvk-use-dx-layout)
        set(output "${CMAKE_CURRENT_BINARY_DIR}/src/shaders/${name}.hlsl")
        build_shader_spirv_impl(rt64 "${input}" "${name}" "${output}"
            ${DXC_COMMON_OPTS} -E CSMain -T cs_6_5)
    endfunction()
    linux_rt_shader(WcwRtTraceCS)
    linux_rt_shader(WcwRtResolveCS)
    # Match the two framebuffer views RT64 binds to a single pixel texture.
    # Keep the upstream -O0 workaround for the N64 endian conversion.
    function(linux_fb_shader name)
        linux_patch_file(rt64 "src/shaders/${name}.hlsl" input)
        set(output "${CMAKE_CURRENT_BINARY_DIR}/src/shaders/Linux${name}.hlsl")
        build_shader_spirv_impl(rt64 "${input}" "Linux${name}" "${output}"
            ${DXC_COMMON_OPTS} "-I${RT64DIR}/src/shaders" -E CSMain -T cs_6_0 -O0)
    endfunction()
    linux_fb_shader(FbReadAnyFullCS)
    linux_fb_shader(FbReadAnyChangesCS)
    # The custom commands live in this directory, whereas rt64 is a subdirectory target.
    add_custom_target(linux_rt_shaders DEPENDS
        "${CMAKE_CURRENT_BINARY_DIR}/src/shaders/LinuxFbReadAnyFullCS.hlsl.spirv.c"
        "${CMAKE_CURRENT_BINARY_DIR}/src/shaders/LinuxFbReadAnyChangesCS.hlsl.spirv.c"
        "${CMAKE_CURRENT_BINARY_DIR}/src/shaders/WcwRtTraceCS.hlsl.spirv.c"
        "${CMAKE_CURRENT_BINARY_DIR}/src/shaders/WcwRtResolveCS.hlsl.spirv.c")
    add_dependencies(rt64 linux_rt_shaders)
endif()
# Version-specific game hooks always target clean, generated USA Rev 1 units.
# Regenerating a ROM or changing an injector rechecks every anchor.
find_package(Python3 COMPONENTS Interpreter REQUIRED)
set(mm "${CMAKE_CURRENT_LIST_DIR}/megamix")
set(mm_out "${CMAKE_CURRENT_BINARY_DIR}/megamix")
set(mm_src "${NOMERCY_GENERATED_DIR}/RecompiledFuncs")
file(GLOB mm_hooks "${mm}/*_patch.py")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${mm}/install_hooks.py" ${mm_hooks} ${FUNC_C_SOURCES})
execute_process(COMMAND "${Python3_EXECUTABLE}" -B "${mm}/install_hooks.py" "${mm_src}" "${mm_out}"
    COMMAND_ERROR_IS_FATAL ANY)
include("${mm_out}/units.cmake")
if (APPLE)
    # Instrument the final game units, including the Megamix replacements.
    set(mac "${CMAKE_SOURCE_DIR}/macos")
    set(mac_units "${CMAKE_CURRENT_BINARY_DIR}/mac-game")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${mac}/dispatch.py")
    execute_process(COMMAND "${Python3_EXECUTABLE}" -B "${mac}/dispatch.py"
        "${mm_src}" "${mm_out}" "${mac_units}" ${MEGAMIX_UNITS} COMMAND_ERROR_IS_FATAL ANY)
    set_source_files_properties(${FUNC_C_SOURCES} PROPERTIES HEADER_FILE_ONLY TRUE)
    target_include_directories(RecompiledFuncs PRIVATE "${mac}" "${mac_units}" "${mm_src}" "${CMAKE_CURRENT_LIST_DIR}")
    target_sources(RecompiledFuncs PRIVATE "${mac}/dispatch.c")
    foreach(source IN LISTS FUNC_C_SOURCES)
        get_filename_component(unit "${source}" NAME)
        target_sources(RecompiledFuncs PRIVATE "${mac_units}/${unit}")
    endforeach()
    target_include_directories(librecomp PRIVATE "${mac}")
else()
    foreach(unit IN LISTS MEGAMIX_UNITS)
        set_source_files_properties("${mm_src}/${unit}" PROPERTIES HEADER_FILE_ONLY TRUE)
        set_source_files_properties("${mm_out}/${unit}" PROPERTIES
            INCLUDE_DIRECTORIES "${mm_src};${CMAKE_CURRENT_LIST_DIR}")
        target_sources(RecompiledFuncs PRIVATE "${mm_out}/${unit}")
    endforeach()
endif()

target_include_directories(NoMercyRecompiled PRIVATE "${CMAKE_CURRENT_LIST_DIR}")
target_sources(NoMercyRecompiled PRIVATE
    "${mm}/prompts.cpp" "${mm}/screens.cpp" "${mm}/roster.cpp" "${mm}/venue.cpp" "${mm}/portrait.cpp" "${mm}/library.cpp" "${mm}/registry.cpp" "${mm}/cue.cpp" "${mm}/media.cpp" "${mm}/walk.cpp" "${mm}/revenge.cpp" "${mm}/nitro.cpp")
linux_patch(recompui src/base/ui_state.cpp)
linux_patch(recompinput src/input_events.cpp)
linux_patch(rt64 src/render/rt64_texture_cache.cpp)
linux_patch(rt64 src/hle/rt64_rdp_tmem.cpp)
if (TARGET rt64_wcw_tests)
    target_sources(rt64_wcw_tests PRIVATE "${mm}/hud_test.cpp")
endif()
include("${mm}/pyro.cmake")
