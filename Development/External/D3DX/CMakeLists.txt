include("${CMAKE_CURRENT_LIST_DIR}/../PinnedSources.cmake")
ue3_declare_pinned_sources()
FetchContent_MakeAvailable(UE3D3DXSource)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The stock editor uses the Win32 D3DX package.")
endif()

set(native "${ue3d3dxsource_SOURCE_DIR}/build/native")
set(lib "${native}/release/lib/x86")
set(bin "${native}/release/bin/x86")
set(runtime
    "${bin}/D3DX9_43.dll"
    "${bin}/d3dx10_43.dll"
    "${bin}/d3dx11_43.dll"
    "${bin}/D3DCompiler_43.dll")
foreach(input IN ITEMS "${native}/include/d3dx9.h" "${lib}/d3dx9.lib"
        "${lib}/d3dx10.lib" "${lib}/d3dx11.lib" ${runtime})
    if(NOT EXISTS "${input}")
        message(FATAL_ERROR "Missing D3DX package input: ${input}")
    endif()
endforeach()

add_library(UE3D3DX INTERFACE)
target_include_directories(UE3D3DX SYSTEM INTERFACE "${native}/include")
target_link_libraries(UE3D3DX INTERFACE
    "${lib}/d3dx9.lib" "${lib}/d3dx10.lib" "${lib}/d3dx11.lib")
set_property(TARGET UE3D3DX PROPERTY UE3_RUNTIME_DLLS "${runtime}")
add_library(UE3::D3DX ALIAS UE3D3DX)
