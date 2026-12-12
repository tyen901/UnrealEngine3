include(GNUInstallDirs)
include("${CMAKE_CURRENT_LIST_DIR}/../PinnedSources.cmake")
ue3_declare_pinned_sources()
FetchContent_MakeAvailable(UE3RecastSource)
