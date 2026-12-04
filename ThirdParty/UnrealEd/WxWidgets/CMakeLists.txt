include(ExternalProject)

if(NOT RETAIL_ZIG_EXECUTABLE)
    message(FATAL_ERROR "Source-built retail wxWidgets requires the Zig Win32 toolchain")
endif()
find_package(Python3 3.12 REQUIRED COMPONENTS Interpreter)

set(RETAIL_WX_SOURCE_ARCHIVE "" CACHE FILEPATH "Local copy of the pinned wxWidgets source archive")
set(wx_archive "https://codeload.github.com/wxWidgets/wxWidgets/tar.gz/refs/tags/v2.8.9")
if(RETAIL_WX_SOURCE_ARCHIVE)
    set(wx_archive "${RETAIL_WX_SOURCE_ARCHIVE}")
endif()

set(wx_patch "${CMAKE_CURRENT_SOURCE_DIR}/SteamEventLoop.patch")
set(wx_builder "${CMAKE_CURRENT_SOURCE_DIR}/BuildWin32.py")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${wx_patch}" "${wx_builder}")
file(SHA256 "${wx_patch}" wx_patch_hash)
file(SHA256 "${wx_builder}" wx_builder_hash)
set(wx_backend_options)
if(CMAKE_HOST_WIN32)
    find_package(Git REQUIRED)
    if(CMAKE_GENERATOR MATCHES "^Ninja")
        set(wx_ninja "${CMAKE_MAKE_PROGRAM}")
    else()
        find_program(wx_ninja NAMES ninja REQUIRED)
    endif()
    set(wx_native "${CMAKE_CURRENT_SOURCE_DIR}/NativeWin32.py")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${wx_native}")
    file(SHA256 "${wx_native}" wx_native_hash)
    string(SHA256 wx_build_id "${wx_patch_hash}:${wx_builder_hash}:${wx_native_hash}")
    set(wx_builder "${wx_native}")
    list(APPEND wx_backend_options --ninja "${wx_ninja}" --git "${GIT_EXECUTABLE}")
elseif(CMAKE_HOST_UNIX)
    string(SHA256 wx_build_id "${wx_patch_hash}:${wx_builder_hash}")
else()
    message(FATAL_ERROR "Source-built retail wxWidgets requires a Windows or Unix build host")
endif()
string(SUBSTRING "${wx_build_id}" 0 12 wx_build_id)
set(wx_workspace "${CMAKE_CURRENT_BINARY_DIR}/${wx_build_id}")
set(wx_lib "${wx_workspace}/build/lib")
set(wx_import_libraries)
foreach(component mswu_core baseu mswu_xrc)
    list(APPEND wx_import_libraries "${wx_lib}/libwx_${component}-2.8-i686-w64-mingw32.dll.a")
endforeach()
set(wx_runtime_dlls)
foreach(component base xml core adv html xrc)
    if(component STREQUAL "base")
        set(wx_dll "${wx_lib}/wxbase28u_gcc_custom.dll")
    elseif(component STREQUAL "xml")
        set(wx_dll "${wx_lib}/wxbase28u_xml_gcc_custom.dll")
    else()
        set(wx_dll "${wx_lib}/wxmsw28u_${component}_gcc_custom.dll")
    endif()
    list(APPEND wx_runtime_dlls "${wx_dll}")
endforeach()

ExternalProject_Add(RetailWxWidgetsSource
    URL "${wx_archive}"
    URL_HASH SHA256=47cc799469c00fd86408a3805416385a4acb749107ef3d228533d17222d15ec7
    DOWNLOAD_NO_EXTRACT TRUE
    CONFIGURE_COMMAND ""
    BUILD_COMMAND "${Python3_EXECUTABLE}" -B "${wx_builder}"
        "<DOWNLOADED_FILE>" "${wx_workspace}" --zig "${RETAIL_ZIG_EXECUTABLE}" ${wx_backend_options}
    BUILD_BYPRODUCTS ${wx_import_libraries} ${wx_runtime_dlls}
    INSTALL_COMMAND "")

add_library(RetailWxWidgets INTERFACE)
add_dependencies(RetailWxWidgets RetailWxWidgetsSource)
target_include_directories(RetailWxWidgets SYSTEM INTERFACE
    "${wx_lib}/wx/include/i686-w64-mingw32-msw-unicode-release-2.8"
    "${wx_workspace}/wxWidgets-2.8.9/include")
target_compile_definitions(RetailWxWidgets INTERFACE
    __WXMSW__ WXUSINGDLL _FILE_OFFSET_BITS=64 _LARGE_FILES)
target_link_libraries(RetailWxWidgets INTERFACE ${wx_import_libraries})
set_property(TARGET RetailWxWidgets PROPERTY RETAIL_RUNTIME_DLLS "${wx_runtime_dlls}")
