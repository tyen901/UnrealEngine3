add_library(UE3UfbxWrite STATIC ufbx_write.c)
add_library(UE3::UfbxWrite ALIAS UE3UfbxWrite)
target_include_directories(UE3UfbxWrite PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(UE3UfbxWrite PRIVATE c_std_11)
