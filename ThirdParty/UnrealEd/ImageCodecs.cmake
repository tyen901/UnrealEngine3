include(FetchContent)

function(add_unrealed_image_codecs)
    set(ZLIB_BUILD_TESTING OFF)
    set(ZLIB_BUILD_SHARED OFF)
    set(ZLIB_BUILD_STATIC ON)
    set(ZLIB_INSTALL OFF)
    FetchContent_Declare(ZLIB
        SOURCE_DIR "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../zlib/Source" OVERRIDE_FIND_PACKAGE)
    FetchContent_MakeAvailable(ZLIB)
    add_library(ZLIB::ZLIB ALIAS zlibstatic)
    FetchContent_GetProperties(ZLIB SOURCE_DIR zlib_headers BINARY_DIR zlib_generated_headers)
    set(ZLIB_INCLUDE_DIRS "${zlib_generated_headers};${zlib_headers}")

    set(PNG_SHARED OFF)
    set(PNG_STATIC ON)
    set(PNG_TESTS OFF)
    set(PNG_TOOLS OFF)
    set(SKIP_INSTALL_ALL ON)
    FetchContent_Declare(EditorPNG
        SOURCE_DIR "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../libpng/Source")
    FetchContent_MakeAvailable(EditorPNG)
endfunction()

add_unrealed_image_codecs()
