find_program(EDITOR_NMAKE nmake REQUIRED)

set(wx_source "${CMAKE_CURRENT_SOURCE_DIR}/Source")
set(wx_build "${CMAKE_CURRENT_BINARY_DIR}/work")
set(wxlib "${wx_build}/lib/vc_dll")
set(modules wxbase28u wxbase28u_net wxbase28u_xml wxmsw28u_core wxmsw28u_adv wxmsw28u_html
    wxmsw28u_qa wxmsw28u_media wxmsw28u_aui wxmsw28u_richtext wxmsw28u_xrc)
foreach(module IN LISTS modules)
    list(APPEND byproducts "${wxlib}/${module}.lib" "${wxlib}/${module}_vc_custom.dll")
    string(APPEND wx_libraries "${wxlib}/${module}.lib\n")
    string(APPEND wx_dlls "${wxlib}/${module}_vc_custom.dll\n")
endforeach()

file(GLOB_RECURSE wx_sources CONFIGURE_DEPENDS LIST_DIRECTORIES FALSE "${wx_source}/*")
set(wx_manifest "${CMAKE_CURRENT_BINARY_DIR}/wx-sources.txt")
file(GENERATE OUTPUT "${wx_manifest}" CONTENT "$<JOIN:${wx_sources},\n>\n")
set(wx_stamp "${CMAKE_CURRENT_BINARY_DIR}/wx-built")
add_custom_command(OUTPUT "${wx_stamp}"
    BYPRODUCTS ${byproducts} "${wxlib}/mswu/wx/setup.h"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${wx_build}"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${wx_source}" "${wx_build}"
    COMMAND "${CMAKE_COMMAND}" -E chdir "${wx_build}/build/msw" "${EDITOR_NMAKE}"
        /nologo /f makefile.vc BUILD=release SHARED=1 UNICODE=1 USE_OPENGL=1
    COMMAND "${CMAKE_COMMAND}" -E touch "${wx_stamp}"
    DEPENDS "${wx_manifest}" ${wx_sources}
    VERBATIM)
add_custom_target(EditorWx DEPENDS "${wx_stamp}")

set(wx_libraries "${wx_libraries}" PARENT_SCOPE)
set(wx_dlls "${wx_dlls}" PARENT_SCOPE)
set(wx_headers "${wx_source}/include\n${wxlib}/mswu" PARENT_SCOPE)
