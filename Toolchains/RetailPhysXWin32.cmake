# The retail SDK exposes C++ interfaces built with the Microsoft x86 ABI.
function(ue3_find_retail_physx)
    set(RETAIL_PHYSX_SDK_ROOT "" CACHE PATH "Root of the 2.8.0 developer SDK containing SDKs/")
    set(RETAIL_PHYSX_EXTENSIONS_INCLUDE "" CACHE PATH "Directory containing NxExtensions.h and NxExtensionQuickLoad.h")
    set(RETAIL_PHYSX_NXD_INCLUDE "" CACHE PATH "Directory containing NxdScene.h")
    set(RETAIL_PHYSX_NXD_LIBRARY "" CACHE FILEPATH "Win32 libnxdoublebuffered_release.lib")
    set(RETAIL_PHYSX_RUNTIME_DIR "" CACHE PATH "Directory containing the local retail middleware DLLs")

    set(missing)
    set(sdk "${RETAIL_PHYSX_SDK_ROOT}/SDKs")
    set(loader "${sdk}/lib/Win32/PhysXLoader.lib")
    foreach(spec IN ITEMS
            "RETAIL_PHYSX_SDK_ROOT|${sdk}/Foundation/include/NxVersionNumber.h"
            "RETAIL_PHYSX_SDK_ROOT|${sdk}/Foundation/include/NxFoundation.h"
            "RETAIL_PHYSX_SDK_ROOT|${sdk}/Physics/include/NxPhysics.h"
            "RETAIL_PHYSX_SDK_ROOT|${sdk}/Cooking/include/NxCooking.h"
            "RETAIL_PHYSX_SDK_ROOT|${sdk}/PhysXLoader/include/PhysXLoader.h"
            "RETAIL_PHYSX_SDK_ROOT|${loader}"
            "RETAIL_PHYSX_EXTENSIONS_INCLUDE|${RETAIL_PHYSX_EXTENSIONS_INCLUDE}/NxExtensions.h"
            "RETAIL_PHYSX_EXTENSIONS_INCLUDE|${RETAIL_PHYSX_EXTENSIONS_INCLUDE}/NxExtensionQuickLoad.h"
            "RETAIL_PHYSX_NXD_INCLUDE|${RETAIL_PHYSX_NXD_INCLUDE}/NxdScene.h"
            "RETAIL_PHYSX_NXD_LIBRARY|${RETAIL_PHYSX_NXD_LIBRARY}")
        string(REGEX MATCH "^[^|]+" setting "${spec}")
        string(REGEX REPLACE "^[^|]+[|]" "" path "${spec}")
        if(NOT ${setting} OR NOT EXISTS "${path}" OR IS_DIRECTORY "${path}")
            if(path)
                get_filename_component(name "${path}" NAME)
            else()
                set(name "libnxdoublebuffered_release.lib")
            endif()
            list(APPEND missing "${setting}: ${name}")
        endif()
    endforeach()

    set(runtime_dlls)
    foreach(dll IN ITEMS PhysXLoader.dll PhysXExtensions.dll PhysXCore.dll
            PhysXDevice.dll NxCooking.dll NxCharacter.dll)
        if(RETAIL_PHYSX_RUNTIME_DIR AND EXISTS "${RETAIL_PHYSX_RUNTIME_DIR}/${dll}")
            list(APPEND runtime_dlls "${RETAIL_PHYSX_RUNTIME_DIR}/${dll}")
        elseif(dll STREQUAL "PhysXLoader.dll" AND RETAIL_PHYSX_RUNTIME_DIR
                AND EXISTS "${RETAIL_PHYSX_RUNTIME_DIR}/PhysXLocal/${dll}")
            list(APPEND runtime_dlls "${RETAIL_PHYSX_RUNTIME_DIR}/PhysXLocal/${dll}")
        else()
            list(APPEND missing "RETAIL_PHYSX_RUNTIME_DIR: ${dll}")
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
        "${RETAIL_PHYSX_EXTENSIONS_INCLUDE}" "${RETAIL_PHYSX_NXD_INCLUDE}" PARENT_SCOPE)
    set(retail_physx_loader "${loader}" PARENT_SCOPE)
    set(retail_physx_runtime_dlls "${runtime_dlls}" PARENT_SCOPE)
endfunction()

function(ue3_link_retail_physx target)
    set(def "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/PhysXExtensions.def")
    set(extensions "${CMAKE_CURRENT_BINARY_DIR}/PhysXExtensions.lib")
    add_custom_command(OUTPUT "${extensions}"
        COMMAND "${CMAKE_AR}" /NOLOGO /MACHINE:X86 "/DEF:${def}" "/OUT:${extensions}"
        DEPENDS "${def}" "${RETAIL_PHYSX_RUNTIME_DIR}/PhysXExtensions.dll"
        VERBATIM)
    add_custom_target(RetailPhysXExtensionsImport DEPENDS "${extensions}")
    add_library(RetailPhysXExtensions STATIC IMPORTED)
    set_target_properties(RetailPhysXExtensions PROPERTIES IMPORTED_LOCATION "${extensions}")
    add_dependencies(RetailPhysXExtensions RetailPhysXExtensionsImport)

    target_include_directories(${target} SYSTEM PUBLIC ${retail_physx_includes})
    target_compile_definitions(${target} PUBLIC WITH_NOVODEX=1 UE3_RETAIL_EXPLICIT_PHYSX_LINK=1)
    target_link_libraries(${target} PUBLIC "${retail_physx_loader}" RetailPhysXExtensions
        "${RETAIL_PHYSX_NXD_LIBRARY}" delayimp)
    target_link_options(${target} INTERFACE /DELAYLOAD:PhysXLoader.dll)
    set_property(TARGET ${target} APPEND PROPERTY UE3_RUNTIME_DLLS ${retail_physx_runtime_dlls})
endfunction()
