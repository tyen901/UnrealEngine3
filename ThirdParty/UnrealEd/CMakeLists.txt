cmake_minimum_required(VERSION 3.25)
project(UnrealEdDependencies LANGUAGES C CXX)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Configure the dependencies with the Win32 MSVC toolchain")
endif()
add_subdirectory(../wxWidgets wxWidgets)
add_subdirectory(../flite flite)
add_subdirectory(../EasyHook EasyHook)
include(FetchContent)
FetchContent_Declare(editor_nvapi
    URL https://codeload.github.com/NVIDIA/nvapi/tar.gz/51e5aae4bc40c3ccd3fb7d4dfd94256e7bfc496e
    URL_HASH SHA256=8231f0c4ddd2473e34d891bc4a627f02cb7d01a43c5e69ed8670c85e00a89cdc
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_Declare(Ogg
    URL https://downloads.xiph.org/releases/ogg/libogg-1.3.5.tar.xz
    URL_HASH SHA256=c4d91be36fc8e54deae7575241e03f4211eb102afb3fc0775fbbc1b740016705
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE OVERRIDE_FIND_PACKAGE)
FetchContent_Declare(editor_vorbis
    URL https://downloads.xiph.org/releases/vorbis/libvorbis-1.3.7.tar.xz
    URL_HASH SHA256=b33cc4934322bcbf6efcbacf49e3ca01aadbea4114ec9589d1b1e9d20f72954b
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(BUILD_SHARED_LIBS OFF)
FetchContent_Declare(editor_tinyxml
    URL https://deb.debian.org/debian/pool/main/t/tinyxml/tinyxml_2.6.2.orig.tar.gz
    URL_HASH SHA256=15bdfdcec58a7da30adc87ac2b078e4417dbe5392f3afb719f9ba6d062645593
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(editor_nvapi Ogg editor_vorbis editor_tinyxml)
add_library(EditorTinyXML STATIC)
foreach(source tinyxml.cpp tinyxmlerror.cpp tinyxmlparser.cpp tinystr.cpp)
    target_sources(EditorTinyXML PRIVATE "${editor_tinyxml_SOURCE_DIR}/${source}")
endforeach()
set(editor_external "${UE3_EDITOR_OPEN_SOURCE}/Development/External")
set(convex "${editor_external}/ConvexDecomposition/ConvexDecomposition")
file(GLOB convex_sources CONFIGURE_DEPENDS "${convex}/*.cpp")
add_library(ConvexDecomposition STATIC ${convex_sources})
set(nvtristrip "${CMAKE_CURRENT_LIST_DIR}/../../Development/External/nvTriStrip/Src")
add_library(EditorNvTriStrip STATIC "${nvtristrip}/NvTriStrip.cpp" "${nvtristrip}/NvTriStripObjects.cpp")
set(nvtess "${CMAKE_CURRENT_LIST_DIR}/../../Development/External/nvtesslib")
add_library(EditorNvTess STATIC "${nvtess}/src/nvtess.cpp")
target_include_directories(EditorNvTess PRIVATE "${nvtess}/inc")
set(kiss "${editor_external}/kiss_fft129")
add_library(KissFFT STATIC "${kiss}/kiss_fft.c" "${kiss}/tools/kiss_fftnd.c")
target_include_directories(KissFFT PRIVATE "${kiss}")
function(khronos_header path url digest)
    set(file "${CMAKE_BINARY_DIR}/include/${path}")
    if(EXISTS "${file}")
        file(SHA256 "${file}" actual)
        if(actual STREQUAL digest)
            return()
        endif()
    endif()
    file(DOWNLOAD "${url}" "${file}" EXPECTED_HASH "SHA256=${digest}" TLS_VERIFY ON)
endfunction()
set(gl https://raw.githubusercontent.com/KhronosGroup/OpenGL-Registry/6af574a14089ccfee87efe230ebcdd8742859813/api/GL)
khronos_header(GL/glext.h "${gl}/glext.h" d7b6f15b1bb209e08bd6ada36983f8bb40429e66c24083aa2474d55205d97047)
khronos_header(GL/wglext.h "${gl}/wglext.h" f6830dd670574c46dd58b119a21d857edc1dd161cba23e8644dffb6920999f68)
khronos_header(KHR/khrplatform.h https://raw.githubusercontent.com/KhronosGroup/EGL-Registry/aa39a34729e6d20b0b982e279c351976a5c91075/api/KHR/khrplatform.h 7b1e01aaa7ad8f6fc34b5c7bdf79ebf5189bb09e2c4d2e79fc5d350623d11e83)
include(ExternalProject)
set(physx_project "${CMAKE_CURRENT_LIST_DIR}/../../Development/Src/Engine/PhysX4")
set(px4 "${CMAKE_BINARY_DIR}/px4")
ExternalProject_Add(PhysX4CPU SOURCE_DIR "${CMAKE_BINARY_DIR}/_deps/physx4-src"
    BINARY_DIR "${px4}"
    DOWNLOAD_COMMAND "${CMAKE_COMMAND}" "-DPHYSX_SOURCE=<SOURCE_DIR>" -P "${physx_project}/FetchSources.cmake"
    UPDATE_COMMAND ""
    CONFIGURE_COMMAND "${CMAKE_COMMAND}" -S "${physx_project}" -B <BINARY_DIR>
        -G "Visual Studio 17 2022" -A Win32 "-DPHYSX_SOURCE=<SOURCE_DIR>"
    BUILD_COMMAND "${CMAKE_COMMAND}" --build <BINARY_DIR> --config release --target UE3PhysX4 --parallel 3
    BUILD_ALWAYS TRUE INSTALL_COMMAND "")
ExternalProject_Add_Step(PhysX4CPU source-inputs
    DEPENDEES patch DEPENDERS configure
    DEPENDS "${physx_project}/CMakeLists.txt"
        "${physx_project}/PhysX4ContactFriction.patch"
        "${physx_project}/PhysX4TerrainContacts.patch"
        "${physx_project}/PhysX4LandscapeDepth.patch")
set(RECASTNAVIGATION_DEMO OFF CACHE INTERNAL "Do not build Recast tools")
set(RECASTNAVIGATION_TESTS OFF CACHE INTERNAL "Do not build Recast tools")
set(RECASTNAVIGATION_EXAMPLES OFF CACHE INTERNAL "Do not build Recast tools")
FetchContent_Declare(editor_recast
    URL https://codeload.github.com/recastnavigation/recastnavigation/tar.gz/b4554541b658630816dba41466eb1cefb624519e
    URL_HASH SHA256=c6b54c4da0f49e1ef262a663479c3416e18c979feb142c1e6430bc72fc93a581
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(editor_recast)
target_compile_options(Recast PRIVATE /Zp8)
add_library(EditorLZO STATIC ../lzokay/lzokay.cpp)
target_include_directories(EditorLZO PUBLIC "${CMAKE_CURRENT_LIST_DIR}/../lzokay")
include(ImageCodecs.cmake)
include(DirectShow.cmake)
include(ShaderReflection.cmake)
add_subdirectory(MeshUV)
include(FbxCodec.cmake)
include(TextureTools.cmake)
set(libs "${wx_libraries}$<TARGET_FILE:EditorTinyXML>\n$<TARGET_FILE:ConvexDecomposition>\n$<TARGET_FILE:EditorNvTriStrip>\n$<TARGET_FILE:EditorNvTess>\n${editor_nvapi_SOURCE_DIR}/x86/nvapi.lib\n$<TARGET_FILE:KissFFT>\n$<TARGET_FILE:vorbisfile>\n$<TARGET_FILE:vorbisenc>\n$<TARGET_FILE:vorbis>\n$<TARGET_FILE:ogg>\n$<TARGET_FILE:Recast>\n$<TARGET_FILE:EditorLZO>\n$<TARGET_FILE:png_static>\n$<TARGET_FILE:zlibstatic>\n$<TARGET_FILE:EditorShaderReflection>\n$<TARGET_FILE:EditorMeshUV>\n$<TARGET_FILE:UVAtlas>\n$<TARGET_FILE:DirectXMesh>\n$<TARGET_FILE:EditorUfbx>\n$<TARGET_FILE:EditorFbxWriter>\n${px4}/bridge/UE3PhysX4.lib\n$<TARGET_FILE:RetailFlite>\n$<TARGET_LINKER_FILE:UnrealEdEasyHook>\n")
set(dlls "${wx_dlls}${px4}/bridge/UE3PhysX4.dll\n${px4}/bridge/PhysX-LICENSE.txt\n$<TARGET_FILE:UnrealEdEasyHook>\n")
string(APPEND libs "$<TARGET_FILE:EditorDirectShow>\n$<TARGET_LINKER_FILE:EditorNvtt>\n")
string(APPEND dlls "${CMAKE_CURRENT_BINARY_DIR}/DirectShow-LICENSE.txt\n$<TARGET_FILE:EditorNvtt>\n${editor_nvtt_SOURCE_DIR}/NVIDIA_Texture_Tools_LICENSE.txt\n${nvtess}/PN-AEN_License.txt\n${nvtess}/nvTessLib_License.txt\n")
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/libraries.txt" CONTENT "${libs}")
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/dlls.txt" CONTENT "${dlls}")
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/includes.txt" CONTENT "${CMAKE_BINARY_DIR}/include\n${editor_nvapi_SOURCE_DIR}\n${editor_vorbis_SOURCE_DIR}/include\n${ogg_SOURCE_DIR}/include\n${ogg_BINARY_DIR}/include\n${CMAKE_BINARY_DIR}/resources\n${CMAKE_CURRENT_LIST_DIR}/../lzokay\n${CMAKE_CURRENT_LIST_DIR}/MeshUV\n$<JOIN:$<TARGET_PROPERTY:png_static,INTERFACE_INCLUDE_DIRECTORIES>,\n>\n$<JOIN:$<TARGET_PROPERTY:zlibstatic,INTERFACE_INCLUDE_DIRECTORIES>,\n>\n$<JOIN:$<TARGET_PROPERTY:EditorUfbx,INTERFACE_INCLUDE_DIRECTORIES>,\n>\n$<JOIN:$<TARGET_PROPERTY:EditorFbxWriter,INTERFACE_INCLUDE_DIRECTORIES>,\n>\n${wx_headers}\n${editor_directshow_include}\n${editor_recast_SOURCE_DIR}/Recast/Include\n$<JOIN:$<TARGET_PROPERTY:EditorNvtt,INTERFACE_INCLUDE_DIRECTORIES>,\n>\n${editor_tinyxml_SOURCE_DIR}\n${convex}\n${kiss}\n$<JOIN:$<TARGET_PROPERTY:RetailFlite,INTERFACE_INCLUDE_DIRECTORIES>,\n>\n$<JOIN:$<TARGET_PROPERTY:UnrealEdEasyHook,INTERFACE_INCLUDE_DIRECTORIES>,\n>\n")
add_custom_target(UnrealEdDependencies DEPENDS vorbisfile vorbisenc PhysX4CPU EditorDirectShow EditorNvtt Recast EditorLZO png_static zlibstatic EditorShaderReflection EditorMeshUV EditorUfbx EditorFbxWriter EditorWx EditorTinyXML ConvexDecomposition EditorNvTriStrip EditorNvTess KissFFT RetailFlite BuildUnrealEdEasyHook)
