include(FetchContent)
find_package(Git REQUIRED)
FetchContent_Declare(editor_easyhook
    URL https://codeload.github.com/EasyHook/EasyHook/tar.gz/16f641c8e2197b01095f548c94dcbe696a816a05
    URL_HASH SHA256=d167fda8ea8e1d4b95f4261a6d657e3860feb6a4ad02b53eb33f843d11f1d0bf
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    PATCH_COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${FETCHCONTENT_BASE_DIR}"
        "${GIT_EXECUTABLE}" apply --whitespace=nowarn "${CMAKE_CURRENT_SOURCE_DIR}/win32-sdk.patch")
FetchContent_MakeAvailable(editor_easyhook)

cmake_host_system_information(RESULT vs QUERY VS_17_DIR)
find_program(UE3_MSBUILD MSBuild HINTS "${vs}/MSBuild/Current/Bin" REQUIRED)
set(out "${CMAKE_CURRENT_BINARY_DIR}/bin")
set(native_project "${editor_easyhook_SOURCE_DIR}/EasyHookDll/EasyHookDll.vcxproj")
add_custom_command(OUTPUT "${out}/EasyHook32.dll" "${out}/EasyHook32.lib"
    COMMAND "${UE3_MSBUILD}" "${native_project}" /nologo /verbosity:minimal /m
        /p:Platform=Win32 /p:Configuration=netfx4-Release /p:PlatformToolset=v143
        /p:WindowsTargetPlatformVersion=10.0 /p:BuildProjectReferences=false /p:PostBuildEventUseInBuild=false
        "/p:SolutionDir=${editor_easyhook_SOURCE_DIR}/" "/p:OutDir=${out}/"
        "/p:IntDir=${CMAKE_CURRENT_BINARY_DIR}/obj/"
    DEPENDS "${native_project}" VERBATIM)
add_custom_target(BuildUnrealEdEasyHook DEPENDS "${out}/EasyHook32.dll" "${out}/EasyHook32.lib")
add_library(UnrealEdEasyHook SHARED IMPORTED GLOBAL)
set_target_properties(UnrealEdEasyHook PROPERTIES
    IMPORTED_IMPLIB "${out}/EasyHook32.lib" IMPORTED_LOCATION "${out}/EasyHook32.dll"
    INTERFACE_INCLUDE_DIRECTORIES "${editor_easyhook_SOURCE_DIR}/Public")
add_dependencies(UnrealEdEasyHook BuildUnrealEdEasyHook)
