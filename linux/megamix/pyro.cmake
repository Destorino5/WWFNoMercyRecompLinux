linux_patch(rt64 src/hle/rt64_rsp.cpp)

# RT64 uses the same DXC toolchain as its other Linux passes. The compute
# shader copied into build/linux also sees the same emitter definitions.
foreach(inc IN ITEMS pyro_emitters.hlsli pyro_rt.hlsli)
    configure_file("${CMAKE_CURRENT_LIST_DIR}/${inc}" "${CMAKE_CURRENT_BINARY_DIR}/linux/${inc}" COPYONLY)
endforeach()

function(compile_megamix_pyro stage entry model)
    set(output "${CMAKE_CURRENT_BINARY_DIR}/src/shaders/${stage}.hlsl")
    set(DXC_SPV_OPTS -spirv -fspv-target-env=vulkan1.0 -fvk-use-dx-layout)
    build_shader_spirv_impl(rt64 "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/pyro.hlsl" "${stage}" "${output}"
        ${DXC_COMMON_OPTS} -E ${entry} -T ${model} ${ARGN})
    if (APPLE)
        build_shader_msl_impl(rt64 "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/pyro.hlsl" "${stage}" "${output}"
            ${DXC_COMMON_OPTS} -E ${entry} -T ${model} ${ARGN})
    endif()
endfunction()
compile_megamix_pyro(PyroVS VSMain vs_6_0 -fvk-invert-y)
compile_megamix_pyro(PyroPS PSMain ps_6_0)
if (APPLE)
    set(pyro_metal_outputs
        "${CMAKE_CURRENT_BINARY_DIR}/src/shaders/PyroVS.hlsl.metal.c"
        "${CMAKE_CURRENT_BINARY_DIR}/src/shaders/PyroPS.hlsl.metal.c")
endif()
add_custom_target(megamix_pyro_shaders DEPENDS ${pyro_metal_outputs}
    "${CMAKE_CURRENT_BINARY_DIR}/src/shaders/PyroVS.hlsl.spirv.c"
    "${CMAKE_CURRENT_BINARY_DIR}/src/shaders/PyroPS.hlsl.spirv.c")
add_dependencies(rt64 megamix_pyro_shaders)

if(TARGET rt64_wcw_tests)
    target_sources(rt64_wcw_tests PRIVATE "${CMAKE_CURRENT_LIST_DIR}/pyro_test.cpp")
endif()
