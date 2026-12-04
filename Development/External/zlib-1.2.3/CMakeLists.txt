add_library(RetailZlib STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/adler32.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/compress.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/crc32.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/gzio.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/uncompr.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/deflate.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/trees.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/zutil.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/inflate.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/infback.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/inftrees.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/inffast.c")
target_include_directories(RetailZlib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
set_target_properties(RetailZlib PROPERTIES C_STANDARD 90 C_STANDARD_REQUIRED ON)
