# DirtySDK snapshot: https://github.com/kitsilanosoftware/DirtySDK
# Upstream revision: 7ffd9c43028a64829ba364c0bf01d010be7add11
set(dirtysdk "${CMAKE_CURRENT_SOURCE_DIR}/Source")
add_library(UE3DirtySDK STATIC
    "${dirtysdk}/core/source/crypt/cryptarc4.c"
    "${dirtysdk}/core/source/crypt/cryptmd2.c"
    "${dirtysdk}/core/source/crypt/cryptmd5.c"
    "${dirtysdk}/core/source/crypt/cryptrsa.c"
    "${dirtysdk}/core/source/crypt/cryptsha1.c"
    "${dirtysdk}/core/source/dirtysock/dirtylib.c"
    "${dirtysdk}/core/source/dirtysock/dirtymem.c"
    "${dirtysdk}/core/source/dirtysock/dirtynet.c"
    "${dirtysdk}/core/source/dirtysock/platformsocketapi.c"
    "${dirtysdk}/core/source/dirtysock/pc/dirtylibwin.c"
    "${dirtysdk}/core/source/dirtysock/pc/dirtynetwin.c"
    "${dirtysdk}/core/source/proto/protohttp.c"
    "${dirtysdk}/core/source/proto/protohttpmanager.c"
    "${dirtysdk}/core/source/proto/protossl.c"
    "${dirtysdk}/core/source/util/lobbybase64.c"
    "${dirtysdk}/platform/plat-str.c"
    "${dirtysdk}/platform/plat-time.c")
target_include_directories(UE3DirtySDK SYSTEM PUBLIC
    "${dirtysdk}/core/include" "${dirtysdk}/platform")
target_compile_definitions(UE3DirtySDK PRIVATE
    _CRT_SECURE_NO_WARNINGS _WIN32_WINNT=0x0502 _WIN32_IE=0x0502 WINVER=0x0502
    DIRTYCODE_PLATFORM=3 DS_PLATFORM WINSOCK_API_LINKAGE=)
target_link_libraries(UE3DirtySDK PRIVATE ws2_32 winmm)
add_library(UE3::DirtySDK ALIAS UE3DirtySDK)
