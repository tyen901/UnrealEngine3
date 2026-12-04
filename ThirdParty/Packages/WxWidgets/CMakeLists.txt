find_program(EDITOR_NMAKE nmake REQUIRED)

set(wx_source "${CMAKE_CURRENT_SOURCE_DIR}/../../SourceRepos/wxWidgets")
if(NOT EXISTS "${wx_source}/build/msw/makefile.vc")
    message(FATAL_ERROR "Run git submodule update --init --recursive to prepare wxWidgets.")
endif()
set(wx_build "${CMAKE_CURRENT_BINARY_DIR}/work")
set(wxlib "${wx_build}/lib/vc_dll")
set(modules wxbase28u wxbase28u_net wxbase28u_xml wxmsw28u_core wxmsw28u_adv wxmsw28u_html
    wxmsw28u_qa wxmsw28u_media wxmsw28u_aui wxmsw28u_richtext wxmsw28u_xrc)
foreach(module IN LISTS modules)
    list(APPEND byproducts "${wxlib}/${module}.lib" "${wxlib}/${module}_vc_custom.dll")
    list(APPEND wx_libraries "${wxlib}/${module}.lib")
    list(APPEND wx_dlls "${wxlib}/${module}_vc_custom.dll")
endforeach()

file(GLOB_RECURSE wx_sources CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE "${wx_source}/*")
set(wx_manifest "${CMAKE_CURRENT_BINARY_DIR}/wx-sources.txt")
file(GENERATE OUTPUT "${wx_manifest}" CONTENT "$<JOIN:${wx_sources},\n>\n")
set(wx_stamp "${CMAKE_CURRENT_BINARY_DIR}/wx-built")
add_custom_command(OUTPUT "${wx_stamp}"
    BYPRODUCTS ${byproducts} "${wxlib}/mswu/wx/setup.h"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${wx_build}"
    COMMAND "${CMAKE_COMMAND}" "-Dsource=${wx_source}" "-Ddestination=${wx_build}" -P "${CMAKE_CURRENT_LIST_DIR}/StageSource.cmake"
    COMMAND "${CMAKE_COMMAND}" -E chdir "${wx_build}/build/msw" "${EDITOR_NMAKE}"
        /nologo /f makefile.vc BUILD=release SHARED=1 UNICODE=1 USE_OPENGL=1
    COMMAND "${CMAKE_COMMAND}" -E touch "${wx_stamp}"
    DEPENDS "${wx_manifest}" "${CMAKE_CURRENT_LIST_DIR}/StageSource.cmake" ${wx_sources}
    VERBATIM)
add_custom_target(UE3WxBuild DEPENDS "${wx_stamp}")

add_library(UE3WxWidgets INTERFACE)
add_dependencies(UE3WxWidgets UE3WxBuild)
target_include_directories(UE3WxWidgets SYSTEM INTERFACE "${wx_source}/include" "${wxlib}/mswu")
target_compile_definitions(UE3WxWidgets INTERFACE __WXMSW__ WXUSINGDLL)
target_link_libraries(UE3WxWidgets INTERFACE ${wx_libraries})
set_property(TARGET UE3WxWidgets PROPERTY UE3_RUNTIME_DLLS "${wx_dlls}")
add_library(UE3::WxWidgets ALIAS UE3WxWidgets)
