if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The stock editor uses the Win32 EasyHook package.")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/../PinnedSources.cmake")
ue3_declare_pinned_sources()
FetchContent_MakeAvailable(UE3EasyHookNativePackage UE3EasyHookRuntimePackage)

set(native "${ue3easyhooknativepackage_SOURCE_DIR}/build/native")
set(import_library "${native}/lib/Win32/v141/Release/EasyHook32.lib")
set(runtime_library "${ue3easyhookruntimepackage_SOURCE_DIR}/content/net40/EasyHook32.dll")
foreach(input IN ITEMS "${native}/include/easyhook.h" "${import_library}" "${runtime_library}")
    if(NOT EXISTS "${input}")
        message(FATAL_ERROR "Missing EasyHook package input: ${input}")
    endif()
endforeach()

add_library(UE3EasyHook SHARED IMPORTED GLOBAL)
set_target_properties(UE3EasyHook PROPERTIES
    IMPORTED_IMPLIB "${import_library}"
    IMPORTED_LOCATION "${runtime_library}"
    INTERFACE_INCLUDE_DIRECTORIES "${native}/include")
