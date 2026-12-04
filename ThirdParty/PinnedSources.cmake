include_guard(GLOBAL)
include(FetchContent)

# Build the full, unmodified release archives stored beside this file.
function(ue3_declare_pinned_sources)
    # https://downloads.xiph.org/releases/ogg/ and /vorbis/
    FetchContent_Declare(Ogg
        URL "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/SourceArchives/libogg-1.3.5.tar.xz"
        URL_HASH SHA256=c4d91be36fc8e54deae7575241e03f4211eb102afb3fc0775fbbc1b740016705
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE OVERRIDE_FIND_PACKAGE)
    FetchContent_Declare(UE3VorbisSource
        URL "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/SourceArchives/libvorbis-1.3.7.tar.xz"
        URL_HASH SHA256=b33cc4934322bcbf6efcbacf49e3ca01aadbea4114ec9589d1b1e9d20f72954b
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    # https://github.com/kcat/openal-soft/releases/tag/1.23.1
    FetchContent_Declare(UE3OpenALSource
        URL "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/SourceArchives/openal-soft-1.23.1.tar.gz"
        URL_HASH SHA256=395f7f3906455594e8d15df7f017d85d7f521d261c52a7756d85d6867182be51
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    # https://download.gnome.org/sources/libxml2/2.15/
    FetchContent_Declare(UE3LibXml2Source
        URL "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/SourceArchives/libxml2-2.15.4.tar.xz"
        URL_HASH SHA256=98087fd181d9070724f3fbc65c7377db03038eb92bd882374daff44940138821
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
endfunction()
