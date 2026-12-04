include_guard(GLOBAL)

function(ue3_for_each_source_pin callback)
    cmake_language(CALL "${callback}" Ogg libogg-1.3.5.tar.xz
        "https://downloads.xiph.org/releases/ogg/libogg-1.3.5.tar.xz"
        c4d91be36fc8e54deae7575241e03f4211eb102afb3fc0775fbbc1b740016705 OVERRIDE_FIND_PACKAGE)
    cmake_language(CALL "${callback}" UE3VorbisSource libvorbis-1.3.7.tar.xz
        "https://downloads.xiph.org/releases/vorbis/libvorbis-1.3.7.tar.xz"
        b33cc4934322bcbf6efcbacf49e3ca01aadbea4114ec9589d1b1e9d20f72954b)
    cmake_language(CALL "${callback}" UE3OpenALSource openal-soft-1.23.1.tar.gz
        "https://codeload.github.com/kcat/openal-soft/tar.gz/d3875f333fb6abe2f39d82caca329414871ae53b"
        395f7f3906455594e8d15df7f017d85d7f521d261c52a7756d85d6867182be51)
    cmake_language(CALL "${callback}" UE3MojoShaderSource mojoshader-ad5dff8.tar.gz
        "https://codeload.github.com/icculus/mojoshader/tar.gz/ad5dff84830c2863c841f4b1f4e3df78c705b383"
        728ff9098115059c4012895b7a85065688c857fdadf9fbc04484fec8c7be3081 SOURCE_SUBDIR profiles)
    cmake_language(CALL "${callback}" UE3LibXml2Source libxml2-2.15.4.tar.xz
        "https://download.gnome.org/sources/libxml2/2.15/libxml2-2.15.4.tar.xz"
        98087fd181d9070724f3fbc65c7377db03038eb92bd882374daff44940138821)
endfunction()

function(ue3_use_cached_source name archive url sha256)
    set(path "${UE3_DEPENDENCIES_DIR}/source/${archive}")
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "Missing ${archive}. Run dependency setup before configuring.")
    endif()
    FetchContent_Declare(${name} URL "${path}" URL_HASH "SHA256=${sha256}"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE ${ARGN})
endfunction()

function(ue3_declare_pinned_sources)
    include(FetchContent)
    if(NOT DEFINED UE3_DEPENDENCIES_DIR)
        set(UE3_DEPENDENCIES_DIR "${CMAKE_SOURCE_DIR}/out/dependencies")
    endif()
    ue3_for_each_source_pin(ue3_use_cached_source)
endfunction()
