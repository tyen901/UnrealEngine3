# The retail SDK exposes C++ interfaces built with the Microsoft x86 ABI.
function(ue3_find_retail_physx)
    set(physx "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../Development/External/PhysX")
    if(NOT EXISTS "${physx}/FC7-ORIGIN.json")
        message(FATAL_ERROR "Initialize the engine's pinned FC7 PhysX SDK with git submodule update --init --recursive")
    endif()
    set(UE3_RETAIL_INSTALL_ROOT "" CACHE PATH "Root of the installed retail game")
    if(NOT UE3_RETAIL_INSTALL_ROOT OR NOT IS_DIRECTORY "${UE3_RETAIL_INSTALL_ROOT}/Binaries")
        message(FATAL_ERROR "Set UE3_RETAIL_INSTALL_ROOT to the installed game's root containing Binaries/")
    endif()
    set(binaries "${UE3_RETAIL_INSTALL_ROOT}/Binaries")

    set(sdk "${physx}/SDKs")
    set(loader "${sdk}/lib/Win32/PhysXLoader.lib")
    set(extensions_include "${sdk}/PhysXExtensions/include")
    set(nxd_include "${physx}/Nxd/include")
    set(nxd_library "${physx}/Nxd/lib/win32/libnxdoublebuffered_release.lib")
    set(missing)
    foreach(path IN ITEMS
            "${sdk}/Foundation/include/NxVersionNumber.h"
            "${sdk}/Foundation/include/NxFoundation.h"
            "${sdk}/Physics/include/NxPhysics.h"
            "${sdk}/Cooking/include/NxCooking.h"
            "${sdk}/PhysXLoader/include/PhysXLoader.h"
            "${loader}"
            "${extensions_include}/NxExtensions.h"
            "${extensions_include}/NxExtensionQuickLoad.h"
            "${nxd_include}/NxdScene.h"
            "${nxd_library}")
        if(NOT EXISTS "${path}" OR IS_DIRECTORY "${path}")
            list(APPEND missing "${path}")
        endif()
    endforeach()

    set(runtime_dlls)
    foreach(dll IN ITEMS PhysXLoader.dll PhysXExtensions.dll PhysXCore.dll
            PhysXDevice.dll NxCooking.dll NxCharacter.dll)
        set(runtime_path "${binaries}/${dll}")
        if(dll STREQUAL "PhysXLoader.dll" AND NOT EXISTS "${runtime_path}")
            set(runtime_path "${binaries}/PhysXLocal/${dll}")
        endif()
        if(EXISTS "${runtime_path}" AND NOT IS_DIRECTORY "${runtime_path}")
            list(APPEND runtime_dlls "${runtime_path}")
        else()
            list(APPEND missing "${runtime_path}")
        endif()
    endforeach()

    if(missing)
        list(JOIN missing "\n  " missing_text)
        message(FATAL_ERROR "PhysX 2.8.0 Win32 inputs are missing:\n  ${missing_text}")
    endif()

    file(SHA256 "${loader}" loader_hash)
    if(NOT loader_hash STREQUAL "108e1cb25306d0cd514219816e1d1054aa1888e36e9fcab7fac64a54f0927183")
        message(FATAL_ERROR "Unexpected PhysXLoader.lib SHA-256: ${loader_hash}")
    endif()

    set(retail_physx_includes
        "${sdk}/Foundation/include" "${sdk}/Physics/include"
        "${sdk}/Cooking/include" "${sdk}/PhysXLoader/include"
        "${extensions_include}" "${nxd_include}" PARENT_SCOPE)
    set(retail_physx_loader "${loader}" PARENT_SCOPE)
    set(retail_physx_nxd_library "${nxd_library}" PARENT_SCOPE)
    set(retail_physx_extensions_dll "${binaries}/PhysXExtensions.dll" PARENT_SCOPE)
    set(retail_physx_runtime_dlls "${runtime_dlls}" PARENT_SCOPE)
endfunction()

function(ue3_link_retail_physx target)
    set(def "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/PhysXExtensions.def")
    set(extensions "${CMAKE_CURRENT_BINARY_DIR}/PhysXExtensions.lib")
    add_custom_command(OUTPUT "${extensions}"
        COMMAND "${CMAKE_AR}" /NOLOGO /MACHINE:X86 "/DEF:${def}" "/OUT:${extensions}"
        DEPENDS "${def}" "${retail_physx_extensions_dll}"
        VERBATIM)
    add_custom_target(RetailPhysXExtensionsImport DEPENDS "${extensions}")
    add_library(RetailPhysXExtensions STATIC IMPORTED)
    set_target_properties(RetailPhysXExtensions PROPERTIES IMPORTED_LOCATION "${extensions}")
    add_dependencies(RetailPhysXExtensions RetailPhysXExtensionsImport)

    target_include_directories(${target} SYSTEM PUBLIC ${retail_physx_includes})
    target_compile_definitions(${target} PUBLIC WITH_NOVODEX=1 UE3_RETAIL_EXPLICIT_PHYSX_LINK=1)
    target_link_libraries(${target} PUBLIC "${retail_physx_loader}" RetailPhysXExtensions
        "${retail_physx_nxd_library}" delayimp)
    target_link_options(${target} INTERFACE /DELAYLOAD:PhysXLoader.dll)
    set_property(TARGET ${target} APPEND PROPERTY UE3_RUNTIME_DLLS ${retail_physx_runtime_dlls})
endfunction()
