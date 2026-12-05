cmake_minimum_required(VERSION 3.25)
project(UnrealEdDependencies LANGUAGES C CXX)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Configure these dependencies in the Win32 MSVC environment.")
endif()

get_filename_component(engine_root "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
if(NOT DEFINED UE3_DEPENDENCIES_DIR)
    set(UE3_DEPENDENCIES_DIR "${engine_root}/out/dependencies")
endif()

set(external "${engine_root}/Development/External")
foreach(dependency Ogg Vorbis wxWidgets FCollada PNG D3DX EasyHook DirectShow OpenGL KissFFT ConvexDecomposition lzokay Recast Flite nvtt ufbx ufbx-write nvtesslib)
    add_subdirectory("${external}/${dependency}" "${dependency}")
endforeach()

include("${external}/PinnedSources.cmake")
ue3_make_sources_available(UE3NVAPISource UE3TinyXMLSource UE3DirectXMathSource)
add_library(UE3NVAPI STATIC IMPORTED)
set_target_properties(UE3NVAPI PROPERTIES
    IMPORTED_LOCATION "${ue3nvapisource_SOURCE_DIR}/x86/nvapi.lib"
    INTERFACE_INCLUDE_DIRECTORIES "${ue3nvapisource_SOURCE_DIR}")
add_library(UnrealEdTinyXML STATIC)
foreach(source tinyxml.cpp tinyxmlerror.cpp tinyxmlparser.cpp tinystr.cpp)
    target_sources(UnrealEdTinyXML PRIVATE "${ue3tinyxmlsource_SOURCE_DIR}/${source}")
endforeach()
target_include_directories(UnrealEdTinyXML PUBLIC "${ue3tinyxmlsource_SOURCE_DIR}")

add_library(UE3NvTriStrip STATIC
    "${external}/nvTriStrip/Src/NvTriStrip.cpp"
    "${external}/nvTriStrip/Src/NvTriStripObjects.cpp")
target_include_directories(UE3NvTriStrip PUBLIC "${external}/nvTriStrip/Inc")

add_custom_target(UnrealEdDependencies)
add_dependencies(UnrealEdDependencies UE3WxBuild UE3FCollada vorbisfile vorbisenc png_static zlibstatic UnrealEdTinyXML UE3Nvtt UE3NvTriStrip UE3Ufbx UE3UfbxWrite UE3NvTess UE3DirectShow UE3KissFFT UE3ConvexDecomposition UE3LZO UE3PylonRecast UE3SpeechSynthesis)
add_library(UE3PylonRecast STATIC ../Engine/Src/PylonRecast.cpp)
target_compile_features(UE3PylonRecast PRIVATE cxx_std_20)
target_link_libraries(UE3PylonRecast PRIVATE RecastNavigation::Recast)
find_library(sapi_library NAMES sapi REQUIRED)
add_library(UE3SpeechSynthesis STATIC ../Engine/Src/FliteSpeech.cpp ../Engine/Src/WindowsSpeech.cpp)
target_include_directories(UE3SpeechSynthesis PRIVATE ../Engine/Inc)
target_compile_features(UE3SpeechSynthesis PRIVATE cxx_std_17)
target_link_libraries(UE3SpeechSynthesis PRIVATE UE3Flite "${sapi_library}" ole32)
get_target_property(wx_libraries UE3WxWidgets INTERFACE_LINK_LIBRARIES)
get_target_property(wx_dlls UE3WxWidgets UE3_RUNTIME_DLLS)
get_target_property(d3dx_libraries UE3D3DX INTERFACE_LINK_LIBRARIES)
get_target_property(d3dx_dlls UE3D3DX UE3_RUNTIME_DLLS)
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/includes.txt" CONTENT
"$<TARGET_PROPERTY:UE3D3DX,INTERFACE_INCLUDE_DIRECTORIES>
$<TARGET_PROPERTY:UE3EasyHook,INTERFACE_INCLUDE_DIRECTORIES>
$<TARGET_PROPERTY:UE3DirectShow,INTERFACE_INCLUDE_DIRECTORIES>
$<TARGET_PROPERTY:UE3KissFFT,INTERFACE_INCLUDE_DIRECTORIES>
$<TARGET_PROPERTY:UE3ConvexDecomposition,INTERFACE_INCLUDE_DIRECTORIES>
$<TARGET_PROPERTY:UE3LZO,INTERFACE_INCLUDE_DIRECTORIES>
$<JOIN:$<TARGET_PROPERTY:UE3OpenGLHeaders,INTERFACE_INCLUDE_DIRECTORIES>,\n>
$<JOIN:$<TARGET_PROPERTY:UE3WxWidgets,INTERFACE_INCLUDE_DIRECTORIES>,\n>
$<JOIN:$<TARGET_PROPERTY:UE3FCollada,INTERFACE_INCLUDE_DIRECTORIES>,\n>
$<JOIN:$<TARGET_PROPERTY:LibXml2,INTERFACE_INCLUDE_DIRECTORIES>,\n>
$<JOIN:$<TARGET_PROPERTY:vorbis,INTERFACE_INCLUDE_DIRECTORIES>,\n>
$<JOIN:$<TARGET_PROPERTY:ogg,INTERFACE_INCLUDE_DIRECTORIES>,\n>
$<JOIN:$<TARGET_PROPERTY:png_static,INTERFACE_INCLUDE_DIRECTORIES>,\n>
$<JOIN:$<TARGET_PROPERTY:zlibstatic,INTERFACE_INCLUDE_DIRECTORIES>,\n>
$<TARGET_PROPERTY:UE3NVAPI,INTERFACE_INCLUDE_DIRECTORIES>
$<TARGET_PROPERTY:UnrealEdTinyXML,INTERFACE_INCLUDE_DIRECTORIES>
${ue3directxmathsource_SOURCE_DIR}/Inc
${external}/libJPG
$<TARGET_PROPERTY:UE3Nvtt,INTERFACE_INCLUDE_DIRECTORIES>
$<TARGET_PROPERTY:UE3Ufbx,INTERFACE_INCLUDE_DIRECTORIES>
$<TARGET_PROPERTY:UE3UfbxWrite,INTERFACE_INCLUDE_DIRECTORIES>
$<TARGET_PROPERTY:UE3NvTess,INTERFACE_INCLUDE_DIRECTORIES>
${CMAKE_CURRENT_BINARY_DIR}/resources
")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/libraries.txt" CONTENT
"$<JOIN:${d3dx_libraries},\n>
$<TARGET_LINKER_FILE:UE3EasyHook>
$<TARGET_FILE:UE3DirectShow>
$<TARGET_FILE:UE3KissFFT>
$<TARGET_FILE:UE3ConvexDecomposition>
$<TARGET_FILE:UE3LZO>
$<TARGET_FILE:UE3PylonRecast>
$<TARGET_FILE:RecastNavigation::Recast>
$<TARGET_FILE:UE3SpeechSynthesis>
$<TARGET_FILE:UE3Flite>
${sapi_library}
$<JOIN:${wx_libraries},\n>
$<TARGET_FILE:UE3FCollada>
$<TARGET_FILE:LibXml2>
$<TARGET_FILE:vorbisfile>
$<TARGET_FILE:vorbisenc>
$<TARGET_FILE:vorbis>
$<TARGET_FILE:ogg>
$<TARGET_FILE:png_static>
$<TARGET_FILE:zlibstatic>
$<TARGET_FILE:UE3NVAPI>
$<TARGET_FILE:UnrealEdTinyXML>
$<TARGET_FILE:UE3Nvtt>
$<TARGET_FILE:UE3NvTriStrip>
$<TARGET_FILE:UE3Ufbx>
$<TARGET_FILE:UE3UfbxWrite>
$<TARGET_FILE:UE3NvTess>
")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/dlls.txt" CONTENT "$<JOIN:${wx_dlls};${d3dx_dlls};$<TARGET_FILE:UE3EasyHook>,\n>\n")
