cmake_minimum_required(VERSION 3.25)
project(UE3ShaderWorker LANGUAGES C)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Configure these dependencies in the Win32 MSVC environment.")
endif()

get_filename_component(engine_root "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
if(NOT DEFINED UE3_DEPENDENCIES_DIR)
    set(UE3_DEPENDENCIES_DIR "${engine_root}/out/dependencies")
endif()
add_subdirectory(../../External/MojoShader MojoShader)
get_target_property(shader_headers UE3ShaderReflection INTERFACE_INCLUDE_DIRECTORIES)
configure_file("${shader_headers}/mojoshader.h" "${CMAKE_CURRENT_BINARY_DIR}/include/mojoshader.h" COPYONLY)
set_target_properties(UE3ShaderReflection PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

find_program(msbuild MSBuild REQUIRED)
add_custom_target(ShaderCompileWorker
    COMMAND "${msbuild}" "${engine_root}/Development/Tools/ShaderCompileWorker/ShaderCompileWorker.vcxproj"
        /nologo /v:minimal /p:Configuration=Release /p:Platform=Win32 /p:PlatformToolset=v143
        /p:VCToolsVersion=$ENV{VCToolsVersion} /p:WindowsTargetPlatformVersion=10.0.26100.0
        "/p:UE3_EDITOR_DEPS=${CMAKE_CURRENT_BINARY_DIR}"
        "/p:OutDir=${CMAKE_CURRENT_BINARY_DIR}/bin/" "/p:IntDir=${CMAKE_CURRENT_BINARY_DIR}/obj/ShaderCompileWorker/"
    BYPRODUCTS
        "${CMAKE_CURRENT_BINARY_DIR}/bin/UE3ShaderCompileWorker.exe"
        "${CMAKE_CURRENT_BINARY_DIR}/bin/UE3ShaderCompileWorker.pdb"
    VERBATIM)
add_dependencies(ShaderCompileWorker UE3ShaderReflection)
