include(FetchContent)
if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(DIRECTX_ARCH x86)
endif()
set(BUILD_TOOLS OFF)
set(BUILD_SHARED_LIBS OFF)

FetchContent_Declare(EditorDXMath
    URL https://codeload.github.com/microsoft/DirectXMath/tar.gz/refs/tags/jun2026
    URL_HASH SHA256=cb46002679b16a25fd11d0a2a13f6a7c7bf9c51bf04258fb5485e5b839da8474
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR Inc)
FetchContent_Declare(EditorDXMesh
    URL https://codeload.github.com/microsoft/DirectXMesh/tar.gz/refs/tags/may2026
    URL_HASH SHA256=f2fe15dbf59ea0b612a76b95e9cd3aa8542e42e67901c84fe23b88de09deca05
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_Declare(EditorUVAtlasSource
    URL https://codeload.github.com/microsoft/UVAtlas/tar.gz/refs/tags/oct2025
    URL_HASH SHA256=13c2d0d1cbff2924a2aa1e24748ef10c161a6e54ac8eb0e5a3f42b8d54e471af
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(EditorDXMath EditorDXMesh EditorUVAtlasSource)
target_include_directories(DirectXMesh BEFORE PRIVATE "${editordxmath_SOURCE_DIR}/Inc")
target_include_directories(UVAtlas BEFORE PRIVATE "${editordxmath_SOURCE_DIR}/Inc")
add_library(EditorMeshUV STATIC EditorUVAtlas.cpp)
target_compile_features(EditorMeshUV PRIVATE cxx_std_17)
target_include_directories(EditorMeshUV PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" PRIVATE "${editordxmath_SOURCE_DIR}/Inc")
target_link_libraries(EditorMeshUV PRIVATE UVAtlas DirectXMesh)
