get_target_property(d3dx_headers UE3D3DX INTERFACE_INCLUDE_DIRECTORIES)
get_target_property(d3dx_libraries UE3D3DX INTERFACE_LINK_LIBRARIES)
list(GET d3dx_libraries 0 d3dx9_library)

find_program(msbuild MSBuild REQUIRED)
add_custom_target(ShaderCompileWorker
    COMMAND "${msbuild}" "${engine_root}/Development/Tools/ShaderCompileWorker/ShaderCompileWorker.vcxproj"
        /nologo /v:minimal /p:Configuration=Release /p:Platform=Win32 /p:PlatformToolset=v143
        /p:VCToolsVersion=$ENV{VCToolsVersion} /p:WindowsTargetPlatformVersion=10.0.26100.0
        "/p:UE3_D3DX_INCLUDE=${d3dx_headers}" "/p:UE3_D3DX9_LIB=${d3dx9_library}"
        "/p:OutDir=${CMAKE_CURRENT_BINARY_DIR}/bin/" "/p:IntDir=${CMAKE_CURRENT_BINARY_DIR}/obj/ShaderCompileWorker/"
    BYPRODUCTS
        "${CMAKE_CURRENT_BINARY_DIR}/bin/UE3ShaderCompileWorker.exe"
        "${CMAKE_CURRENT_BINARY_DIR}/bin/UE3ShaderCompileWorker.pdb"
    VERBATIM)
