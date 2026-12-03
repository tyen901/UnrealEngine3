include(FetchContent)

function(add_unrealed_image_codecs)
    set(ZLIB_BUILD_TESTING OFF)
    set(ZLIB_BUILD_SHARED OFF)
    set(ZLIB_BUILD_STATIC ON)
    set(ZLIB_INSTALL OFF)
    FetchContent_Declare(ZLIB
        URL https://zlib.net/fossils/zlib-1.4.tar.gz
        URL_HASH SHA256=02dd159783677a749c04adbdd02b55b8a2bcc7e054f51b76b549199a916ad584
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE OVERRIDE_FIND_PACKAGE)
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
        URL https://codeload.github.com/pnggroup/libpng/tar.gz/refs/tags/v1.6.59
        URL_HASH SHA256=2540302a1844ad2b2b501977abecfa850f265f97b78f065a712ab4074a89f5b5
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(EditorPNG)
endfunction()

add_unrealed_image_codecs()
