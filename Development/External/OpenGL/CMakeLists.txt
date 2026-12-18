include("${CMAKE_CURRENT_LIST_DIR}/../PinnedSources.cmake")
ue3_declare_pinned_sources()
FetchContent_MakeAvailable(UE3OpenGLRegistry UE3EGLRegistry)

add_library(UE3OpenGLHeaders INTERFACE)
target_include_directories(UE3OpenGLHeaders SYSTEM INTERFACE
    "${ue3openglregistry_SOURCE_DIR}/api"
    "${ue3eglregistry_SOURCE_DIR}/api")
