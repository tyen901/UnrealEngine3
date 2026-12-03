include(FetchContent)

add_library(RetailOpenALHeaders INTERFACE)
if(RETAIL_OPENAL_INCLUDE_DIR)
    if(NOT EXISTS "${RETAIL_OPENAL_INCLUDE_DIR}/AL/efx.h")
        message(FATAL_ERROR "RETAIL_OPENAL_INCLUDE_DIR must contain AL/efx.h")
    endif()
    target_include_directories(RetailOpenALHeaders SYSTEM INTERFACE "${RETAIL_OPENAL_INCLUDE_DIR}")
else()
    FetchContent_Declare(retail_openal_headers
        URL https://codeload.github.com/kcat/openal-soft/tar.gz/d3875f333fb6abe2f39d82caca329414871ae53b
        URL_HASH SHA256=395f7f3906455594e8d15df7f017d85d7f521d261c52a7756d85d6867182be51
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SOURCE_SUBDIR headers-only)
    FetchContent_MakeAvailable(retail_openal_headers)
    target_include_directories(RetailOpenALHeaders SYSTEM INTERFACE "${retail_openal_headers_SOURCE_DIR}/include")
endif()

# Xiph releases use legacy CMake policy versions. Scope the override to these sources.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(BUILD_SHARED_LIBS OFF)
set(BUILD_TESTING OFF)
FetchContent_Declare(Ogg
    URL https://downloads.xiph.org/releases/ogg/libogg-1.3.5.tar.xz
    URL_HASH SHA256=c4d91be36fc8e54deae7575241e03f4211eb102afb3fc0775fbbc1b740016705
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE OVERRIDE_FIND_PACKAGE)
FetchContent_Declare(retail_vorbis
    URL https://downloads.xiph.org/releases/vorbis/libvorbis-1.3.7.tar.xz
    URL_HASH SHA256=b33cc4934322bcbf6efcbacf49e3ca01aadbea4114ec9589d1b1e9d20f72954b
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(Ogg retail_vorbis)
