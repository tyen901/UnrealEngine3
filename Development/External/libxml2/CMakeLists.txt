include("${CMAKE_CURRENT_LIST_DIR}/../PinnedSources.cmake")
ue3_declare_pinned_sources()
set(BUILD_SHARED_LIBS OFF)
set(LIBXML2_WITH_ICONV OFF)
set(LIBXML2_WITH_PROGRAMS OFF)
set(LIBXML2_WITH_TESTS OFF)
FetchContent_MakeAvailable(UE3LibXml2Source)
if(WIN32)
    # The static XML archive does not need DLL version resources.
    get_target_property(xml_sources LibXml2 SOURCES)
    list(FILTER xml_sources EXCLUDE REGEX "/?libxml2[.]rc$")
    set_property(TARGET LibXml2 PROPERTY SOURCES "${xml_sources}")
endif()

