set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86)

find_program(RETAIL_ZIG_EXECUTABLE NAMES zig REQUIRED)
get_property(retail_zig_try_compile GLOBAL PROPERTY IN_TRY_COMPILE)
if(NOT retail_zig_try_compile)
    execute_process(COMMAND "${RETAIL_ZIG_EXECUTABLE}" version
        OUTPUT_VARIABLE retail_zig_version OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY)
    if(NOT retail_zig_version STREQUAL "0.15.2")
        message(FATAL_ERROR "The Win32 toolchain requires Zig 0.15.2; found ${retail_zig_version}")
    endif()
endif()
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES RETAIL_ZIG_EXECUTABLE)
set(CMAKE_CXX_COMPILER "${RETAIL_ZIG_EXECUTABLE}")
set(CMAKE_CXX_COMPILER_ARG1 c++)
set(CMAKE_CXX_COMPILER_TARGET x86-windows-gnu)
set(CMAKE_USER_MAKE_RULES_OVERRIDE_CXX "${CMAKE_CURRENT_LIST_DIR}/ZigArchiveRules.cmake")

set(CMAKE_C_COMPILER "${RETAIL_ZIG_EXECUTABLE}")
set(CMAKE_C_COMPILER_ARG1 cc)
set(CMAKE_C_COMPILER_TARGET x86-windows-gnu)
set(CMAKE_USER_MAKE_RULES_OVERRIDE_C "${CMAKE_CURRENT_LIST_DIR}/ZigArchiveRules.cmake")
