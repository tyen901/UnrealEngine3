include_guard(GLOBAL)

function(ue3_pin_source group name)
    set_property(GLOBAL PROPERTY "UE3_SOURCE_${name}" "${ARGN}")
    set_property(GLOBAL APPEND PROPERTY "UE3_SOURCES_${group}" "${name}")
    set_property(GLOBAL APPEND PROPERTY UE3_SOURCES_All "${name}")
endfunction()

ue3_pin_source(UnrealEd UE3D3DXSource microsoft.dxsdk.d3dx.9.29.952.8.zip
    "https://api.nuget.org/v3-flatcontainer/microsoft.dxsdk.d3dx/9.29.952.8/microsoft.dxsdk.d3dx.9.29.952.8.nupkg"
    ead0906ae8a26c18a7525da7490127a2110f7c58f18293738283e30e97c6ea4b SOURCE_SUBDIR build/native)
ue3_pin_source(UnrealEd UE3EasyHookNativePackage easyhooknativepackage-2.7.7097.zip
    "https://api.nuget.org/v3-flatcontainer/easyhooknativepackage/2.7.7097/easyhooknativepackage.2.7.7097.nupkg"
    3914deec5d1a24d38a2033682bcca4fc1750902009de7cf480b5e9a953a16dfe)
ue3_pin_source(UnrealEd UE3EasyHookRuntimePackage easyhook-2.7.7097.zip
    "https://api.nuget.org/v3-flatcontainer/easyhook/2.7.7097/easyhook.2.7.7097.nupkg"
    ffab0ef792775fcbc99e8bccb07466bfed2d35cfdd1f466dabad942a3cf10a06)
ue3_pin_source(UnrealEd UE3DirectShowSource windows-classic-samples-ac06e54.tar.gz
    "https://codeload.github.com/microsoft/Windows-classic-samples/tar.gz/ac06e54a15e9a62443e400fffff190fb978ea586"
    ca94891a35c269db21e0c49752e136cd714f6b16b6498be22d765db1757f9f2b)
ue3_pin_source(UnrealEd UE3OpenGLRegistry opengl-registry-6af574a.tar.gz
    "https://codeload.github.com/KhronosGroup/OpenGL-Registry/tar.gz/6af574a14089ccfee87efe230ebcdd8742859813"
    fa80b86e5c2d91c3088b67a128d4070f2520dac6bb823f0538f4870ec9e50942)
ue3_pin_source(UnrealEd UE3EGLRegistry egl-registry-aa39a34.tar.gz
    "https://codeload.github.com/KhronosGroup/EGL-Registry/tar.gz/aa39a34729e6d20b0b982e279c351976a5c91075"
    30de85cedb5be74632ac283c9a645705016e2779845fc4e15d8bea0dd0ad44c4)
ue3_pin_source(UnrealEd UE3KissFFTSource kiss_fft129.zip
    "https://downloads.sourceforge.net/project/kissfft/kissfft/v1_2_9/kiss_fft129.zip"
    0f8ff818a65a5407b92a693f8ff62de4a3355a85564408d86a3b158ad9b62c91)
ue3_pin_source(UnrealEd UE3RecastSource recast-b455454.tar.gz
    "https://codeload.github.com/recastnavigation/recastnavigation/tar.gz/b4554541b658630816dba41466eb1cefb624519e"
    c6b54c4da0f49e1ef262a663479c3416e18c979feb142c1e6430bc72fc93a581 SOURCE_SUBDIR Recast)
ue3_pin_source(UnrealEd UE3FliteSource flite-2.2.tar.gz
    "https://codeload.github.com/festvox/flite/tar.gz/refs/tags/v2.2"
    ab1555fe5adc3f99f1d4a1a0eb1596d329fd6d74f1464a0097c81f53c0cf9e5c)
ue3_pin_source(UnrealEd Ogg libogg-1.3.5.tar.xz
    "https://downloads.xiph.org/releases/ogg/libogg-1.3.5.tar.xz"
    c4d91be36fc8e54deae7575241e03f4211eb102afb3fc0775fbbc1b740016705 OVERRIDE_FIND_PACKAGE)
ue3_pin_source(UnrealEd UE3VorbisSource libvorbis-1.3.7.tar.xz
    "https://downloads.xiph.org/releases/vorbis/libvorbis-1.3.7.tar.xz"
    b33cc4934322bcbf6efcbacf49e3ca01aadbea4114ec9589d1b1e9d20f72954b)
ue3_pin_source(OpenAL UE3OpenALSource openal-soft-1.23.1.tar.gz
    "https://codeload.github.com/kcat/openal-soft/tar.gz/d3875f333fb6abe2f39d82caca329414871ae53b"
    395f7f3906455594e8d15df7f017d85d7f521d261c52a7756d85d6867182be51)
ue3_pin_source(UnrealEd ZLIB zlib-1.4.tar.gz
    "https://zlib.net/fossils/zlib-1.4.tar.gz"
    02dd159783677a749c04adbdd02b55b8a2bcc7e054f51b76b549199a916ad584 OVERRIDE_FIND_PACKAGE)
ue3_pin_source(UnrealEd UE3PNGSource libpng-1.6.59.tar.gz
    "https://codeload.github.com/pnggroup/libpng/tar.gz/refs/tags/v1.6.59"
    2540302a1844ad2b2b501977abecfa850f265f97b78f065a712ab4074a89f5b5)
ue3_pin_source(UnrealEd UE3DirectXMathSource directxmath-jun2026.tar.gz
    "https://codeload.github.com/microsoft/DirectXMath/tar.gz/refs/tags/jun2026"
    cb46002679b16a25fd11d0a2a13f6a7c7bf9c51bf04258fb5485e5b839da8474 SOURCE_SUBDIR Inc)
ue3_pin_source(UnrealEd UE3NVAPISource nvapi-51e5aae.tar.gz
    "https://codeload.github.com/NVIDIA/nvapi/tar.gz/51e5aae4bc40c3ccd3fb7d4dfd94256e7bfc496e"
    8231f0c4ddd2473e34d891bc4a627f02cb7d01a43c5e69ed8670c85e00a89cdc)
ue3_pin_source(UnrealEd UE3TinyXMLSource tinyxml-2.6.2.tar.gz
    "https://deb.debian.org/debian/pool/main/t/tinyxml/tinyxml_2.6.2.orig.tar.gz"
    15bdfdcec58a7da30adc87ac2b078e4417dbe5392f3afb719f9ba6d062645593)
ue3_pin_source(UnrealEd UE3MojoShaderSource mojoshader-ad5dff8.tar.gz
    "https://codeload.github.com/icculus/mojoshader/tar.gz/ad5dff84830c2863c841f4b1f4e3df78c705b383"
    728ff9098115059c4012895b7a85065688c857fdadf9fbc04484fec8c7be3081 SOURCE_SUBDIR profiles)
ue3_pin_source(UnrealEd UE3LibXml2Source libxml2-2.15.4.tar.xz
    "https://download.gnome.org/sources/libxml2/2.15/libxml2-2.15.4.tar.xz"
    98087fd181d9070724f3fbc65c7377db03038eb92bd882374daff44940138821)

function(ue3_visit_sources callback)
    foreach(name IN LISTS ARGN)
        get_property(pin GLOBAL PROPERTY "UE3_SOURCE_${name}")
        if(NOT pin)
            message(FATAL_ERROR "Unknown pinned source: ${name}")
        endif()
        cmake_language(CALL "${callback}" "${name}" ${pin})
    endforeach()
endfunction()

function(ue3_use_cached_source name archive url sha256)
    if(NOT DEFINED UE3_DEPENDENCIES_DIR)
        set(UE3_DEPENDENCIES_DIR "${CMAKE_SOURCE_DIR}/out/dependencies")
    endif()
    set(path "${UE3_DEPENDENCIES_DIR}/source/${archive}")
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "Missing ${archive}. Run dependency setup before configuring.")
    endif()
    FetchContent_Declare(${name} URL "${path}" URL_HASH "SHA256=${sha256}"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE ${ARGN})
endfunction()

macro(ue3_make_sources_available)
    include(FetchContent)
    ue3_visit_sources(ue3_use_cached_source ${ARGV})
    FetchContent_MakeAvailable(${ARGV})
endmacro()
