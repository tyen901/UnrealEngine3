cmake_host_system_information(RESULT vs QUERY VS_17_DIR)
find_program(UE3_MSBUILD MSBuild HINTS "${vs}/MSBuild/Current/Bin" REQUIRED)

# Aux_ulib's implementation belongs to the Windows SDK, not EasyHook.
file(TO_CMAKE_PATH "$ENV{WindowsSdkDir}" sdk_root)
file(TO_CMAKE_PATH "$ENV{WindowsSDKVersion}" sdk_version)
if(CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION)
    set(sdk_version "${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
endif()
find_path(UE3_EASYHOOK_AUX_INCLUDE NAMES aux_ulib.h
    HINTS "${sdk_root}/Include/${sdk_version}/um" NO_DEFAULT_PATH)
find_library(UE3_EASYHOOK_AUX_LIBRARY NAMES aux_ulib
    HINTS "${sdk_root}/Lib/${sdk_version}/um/x86" NO_DEFAULT_PATH)
if(NOT EXISTS "${UE3_EASYHOOK_AUX_INCLUDE}/aux_ulib.h" OR NOT EXISTS "${UE3_EASYHOOK_AUX_LIBRARY}")
    message(FATAL_ERROR
        "EasyHook requires aux_ulib.h and Win32 aux_ulib.lib from the Windows SDK. "
        "Run from the VS Win32 developer environment or set UE3_EASYHOOK_AUX_INCLUDE "
        "and UE3_EASYHOOK_AUX_LIBRARY to the installed SDK paths.")
endif()

set(easyhook_source "${CMAKE_CURRENT_SOURCE_DIR}/Source")
set(out "${CMAKE_CURRENT_BINARY_DIR}/bin")
set(native_project "${easyhook_source}/EasyHookDll/EasyHookDll.vcxproj")
file(GLOB_RECURSE native_sources CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE "${easyhook_source}/*")
add_custom_command(OUTPUT "${out}/EasyHook32.dll" "${out}/EasyHook32.lib"
    COMMAND "${UE3_MSBUILD}" "${native_project}" /nologo /verbosity:minimal /m
        /p:Platform=Win32 /p:Configuration=netfx4-Release /p:PlatformToolset=v143
        /p:WindowsTargetPlatformVersion=10.0 /p:BuildProjectReferences=false /p:PostBuildEventUseInBuild=false
        "/p:EasyHookAuxInclude=${UE3_EASYHOOK_AUX_INCLUDE}"
        "/p:EasyHookAuxLibrary=${UE3_EASYHOOK_AUX_LIBRARY}"
        "/p:SolutionDir=${easyhook_source}/" "/p:OutDir=${out}/"
        "/p:IntDir=${CMAKE_CURRENT_BINARY_DIR}/obj/"
    DEPENDS ${native_sources} "${UE3_EASYHOOK_AUX_INCLUDE}/aux_ulib.h" "${UE3_EASYHOOK_AUX_LIBRARY}"
    VERBATIM)
add_custom_target(BuildUnrealEdEasyHook DEPENDS "${out}/EasyHook32.dll" "${out}/EasyHook32.lib")
add_library(UnrealEdEasyHook SHARED IMPORTED GLOBAL)
set_target_properties(UnrealEdEasyHook PROPERTIES
    IMPORTED_IMPLIB "${out}/EasyHook32.lib" IMPORTED_LOCATION "${out}/EasyHook32.dll"
    INTERFACE_INCLUDE_DIRECTORIES "${easyhook_source}/Public")
add_dependencies(UnrealEdEasyHook BuildUnrealEdEasyHook)
