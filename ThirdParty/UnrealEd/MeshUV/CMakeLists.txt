if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(DIRECTX_ARCH x86)
endif()
set(BUILD_TOOLS OFF)
set(BUILD_SHARED_LIBS OFF)

include("${CMAKE_CURRENT_LIST_DIR}/../../WindowsGraphicsHeaders.cmake")
FetchContent_Declare(EditorDXMesh
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../DirectXMesh/Source")
FetchContent_Declare(EditorUVAtlasSource
    SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../UVAtlas/Source")
# Use the pinned headers and the Win32 SDK, not packages from a local vcpkg install.
set(CMAKE_DISABLE_FIND_PACKAGE_directxmath ON)
set(CMAKE_DISABLE_FIND_PACKAGE_directx-headers ON)
FetchContent_MakeAvailable(EditorDXMath EditorDXMesh EditorUVAtlasSource)
target_include_directories(DirectXMesh BEFORE PRIVATE "${editordxmath_SOURCE_DIR}/Inc")
target_include_directories(UVAtlas BEFORE PRIVATE "${editordxmath_SOURCE_DIR}/Inc")
add_library(EditorMeshUV STATIC EditorUVAtlas.cpp)
target_compile_features(EditorMeshUV PRIVATE cxx_std_17)
target_include_directories(EditorMeshUV PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" PRIVATE "${editordxmath_SOURCE_DIR}/Inc")
target_link_libraries(EditorMeshUV PRIVATE UVAtlas DirectXMesh)
