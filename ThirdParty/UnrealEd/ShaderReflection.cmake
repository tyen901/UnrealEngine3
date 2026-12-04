set(editor_mojoshader_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../MojoShader/Source")

# CTAB reflection uses MojoShader's bytecode reader; no translation backend is linked.
add_library(EditorShaderReflection STATIC
    "${editor_mojoshader_SOURCE_DIR}/mojoshader.c"
    "${editor_mojoshader_SOURCE_DIR}/mojoshader_common.c"
    "${editor_mojoshader_SOURCE_DIR}/profiles/mojoshader_profile_bytecode.c"
    "${editor_mojoshader_SOURCE_DIR}/profiles/mojoshader_profile_common.c")
target_compile_features(EditorShaderReflection PRIVATE c_std_11)
target_compile_definitions(EditorShaderReflection PRIVATE MOJOSHADER_NO_VERSION_INCLUDE DECLSPEC=)
foreach(profile D3D HLSL GLSL GLSL120 GLSLES GLSLES3 ARB1 ARB1_NV METAL SPIRV GLSPIRV)
    target_compile_definitions(EditorShaderReflection PRIVATE SUPPORT_PROFILE_${profile}=0)
endforeach()
configure_file("${editor_mojoshader_SOURCE_DIR}/mojoshader.h"
    "${CMAKE_BINARY_DIR}/include/mojoshader.h" COPYONLY)
