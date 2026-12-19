# Keep the upstream gitlinks intact. Compile patched copies in the build tree
# and fail at configure time if a dependency update invalidates a patch.
find_program(PATCH_EXECUTABLE patch REQUIRED)
function(linux_patch target source)
    get_target_property(base ${target} SOURCE_DIR)
    set(input "${base}/${source}")
    get_filename_component(name "${source}" NAME)
    set(diff "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/patches/${name}.patch")
    set(output "${CMAKE_CURRENT_BINARY_DIR}/linux/${name}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${input}" "${diff}")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/linux")
    execute_process(COMMAND "${PATCH_EXECUTABLE}" --silent --force --fuzz=0
            -o "${output}.tmp" "${input}" "${diff}"
        COMMAND_ERROR_IS_FATAL ANY)
    configure_file("${output}.tmp" "${output}" COPYONLY)
    file(REMOVE "${output}.tmp")
    set_source_files_properties("${input}" TARGET_DIRECTORY ${target} PROPERTIES HEADER_FILE_ONLY TRUE)
    get_filename_component(source_dir "${input}" DIRECTORY)
    set_source_files_properties("${output}" TARGET_DIRECTORY ${target} PROPERTIES
        INCLUDE_DIRECTORIES "${source_dir};${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    target_sources(${target} PRIVATE "${output}")
endfunction()

# GCC's standard library requires explicit function-pointer conversions.
linux_patch(librecomp src/mods.cpp)
linux_patch(librecomp src/recomp.cpp)
if (NFD_PORTAL)
    # A session bus isn't guaranteed in a container or in a minimal gamescope session.
    linux_patch(nfd nfd_portal.cpp)
endif()

# Vulkan can present scRGB on supporting compositors. DXR is Windows-only.
linux_patch(rt64 src/render/rt64_hdr_output.cpp)
linux_patch(recompui src/config/ui_config_tab_graphics.cpp)
