# Linux-hosted clang-cl using an x86 MSVC CRT and Windows SDK (xwin layout).
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86)

if(CMAKE_BUILD_TYPE AND NOT DEFINED CMAKE_TRY_COMPILE_CONFIGURATION)
    set(CMAKE_TRY_COMPILE_CONFIGURATION "${CMAKE_BUILD_TYPE}")
endif()

set(CMAKE_C_COMPILER clang-cl CACHE FILEPATH "Win32 C compiler")
set(CMAKE_CXX_COMPILER clang-cl CACHE FILEPATH "Win32 C++ compiler")
set(CMAKE_C_COMPILER_TARGET i686-pc-windows-msvc)
set(CMAKE_CXX_COMPILER_TARGET i686-pc-windows-msvc)
set(CMAKE_LINKER lld-link CACHE FILEPATH "Win32 linker")
set(CMAKE_AR llvm-lib CACHE FILEPATH "Win32 librarian")
set(CMAKE_RC_COMPILER llvm-rc CACHE FILEPATH "Win32 resource compiler")
set(CMAKE_MT llvm-mt CACHE FILEPATH "Win32 manifest tool")

set(UE3_WIN32_SDK_ROOT "$ENV{UE3_WIN32_SDK_ROOT}" CACHE PATH "x86 MSVC CRT and Windows SDK root")
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES UE3_WIN32_SDK_ROOT)
if(NOT UE3_WIN32_SDK_ROOT)
    message(FATAL_ERROR "Set UE3_WIN32_SDK_ROOT to the prepared x86 MSVC CRT and Windows SDK.")
endif()
cmake_path(ABSOLUTE_PATH UE3_WIN32_SDK_ROOT NORMALIZE OUTPUT_VARIABLE sdk_root)

set(compile_flags "/arch:SSE2")
foreach(dir IN ITEMS crt/include sdk/include/ucrt sdk/include/shared sdk/include/um sdk/include/winrt)
    if(NOT IS_DIRECTORY "${sdk_root}/${dir}")
        message(FATAL_ERROR "Missing Win32 SDK directory: ${sdk_root}/${dir}")
    endif()
    string(APPEND compile_flags " -imsvc\"${sdk_root}/${dir}\"")
endforeach()

# The Windows SDK must supply shared headers such as rpcsal.h before legacy DirectX.
cmake_path(SET legacy_directx NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../Development/External/DirectX9/Include")
string(APPEND compile_flags " -imsvc\"${legacy_directx}\"")

set(link_flags)
foreach(dir IN ITEMS crt/lib/x86 sdk/lib/ucrt/x86 sdk/lib/um/x86)
    if(NOT IS_DIRECTORY "${sdk_root}/${dir}")
        message(FATAL_ERROR "Missing Win32 SDK directory: ${sdk_root}/${dir}")
    endif()
    string(APPEND link_flags " /libpath:\"${sdk_root}/${dir}\"")
endforeach()

set(CMAKE_C_FLAGS_INIT "${compile_flags}")
set(CMAKE_CXX_FLAGS_INIT "${compile_flags}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${link_flags}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${link_flags}")
