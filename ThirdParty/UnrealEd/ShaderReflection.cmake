include(FetchContent)
FetchContent_Declare(editor_mojoshader
    URL https://codeload.github.com/icculus/mojoshader/tar.gz/ad5dff84830c2863c841f4b1f4e3df78c705b383
    URL_HASH SHA256=728ff9098115059c4012895b7a85065688c857fdadf9fbc04484fec8c7be3081
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR profiles)
FetchContent_MakeAvailable(editor_mojoshader)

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
