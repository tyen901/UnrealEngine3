include(ExternalProject)
find_program(EDITOR_NMAKE nmake REQUIRED)
set(UE3_EDITOR_OPEN_SOURCE "${CMAKE_BINARY_DIR}/_deps/ue3-tools-src" CACHE PATH "Pinned UE3 editor dependency source checkout")
include("${CMAKE_CURRENT_LIST_DIR}/FetchSources.cmake")
set(wx "${UE3_EDITOR_OPEN_SOURCE}/Development/External/wxWidgets")
set(wxlib "${wx}/lib/vc_dll")
set(modules wxbase28u wxbase28u_net wxbase28u_xml wxmsw28u_core wxmsw28u_adv wxmsw28u_html
    wxmsw28u_qa wxmsw28u_media wxmsw28u_aui wxmsw28u_richtext wxmsw28u_xrc)
foreach(module IN LISTS modules)
    list(APPEND byproducts "${wxlib}/${module}.lib" "${wxlib}/${module}_vc_custom.dll")
    string(APPEND wx_libraries "${wxlib}/${module}.lib\n")
    string(APPEND wx_dlls "${wxlib}/${module}_vc_custom.dll\n")
endforeach()
ExternalProject_Add(EditorWx SOURCE_DIR "${wx}" DOWNLOAD_COMMAND "" UPDATE_COMMAND ""
    CONFIGURE_COMMAND "" BUILD_IN_SOURCE TRUE
    BUILD_COMMAND "${CMAKE_COMMAND}" -E chdir "${wx}/build/msw" "${EDITOR_NMAKE}"
        /nologo /f makefile.vc BUILD=release SHARED=1 UNICODE=1 USE_OPENGL=1
    BUILD_BYPRODUCTS ${byproducts} INSTALL_COMMAND "")
set(wx_libraries "${wx_libraries}" PARENT_SCOPE)
set(wx_dlls "${wx_dlls}" PARENT_SCOPE)
set(wx_headers "${wx}/include\n${wxlib}/mswu" PARENT_SCOPE)
