include("${CMAKE_CURRENT_LIST_DIR}/../PinnedSources.cmake")
ue3_declare_pinned_sources()
FetchContent_MakeAvailable(UE3MojoShaderSource)

add_library(UE3ShaderReflection STATIC
    "${ue3mojoshadersource_SOURCE_DIR}/mojoshader.c"
    "${ue3mojoshadersource_SOURCE_DIR}/mojoshader_common.c"
    "${ue3mojoshadersource_SOURCE_DIR}/profiles/mojoshader_profile_bytecode.c"
    "${ue3mojoshadersource_SOURCE_DIR}/profiles/mojoshader_profile_common.c")
target_compile_features(UE3ShaderReflection PRIVATE c_std_11)
target_compile_definitions(UE3ShaderReflection PRIVATE MOJOSHADER_NO_VERSION_INCLUDE DECLSPEC=)
foreach(profile D3D HLSL GLSL GLSL120 GLSLES GLSLES3 ARB1 ARB1_NV METAL SPIRV GLSPIRV)
    target_compile_definitions(UE3ShaderReflection PRIVATE SUPPORT_PROFILE_${profile}=0)
endforeach()
target_include_directories(UE3ShaderReflection SYSTEM INTERFACE "${ue3mojoshadersource_SOURCE_DIR}")
add_library(UE3::ShaderReflection ALIAS UE3ShaderReflection)
