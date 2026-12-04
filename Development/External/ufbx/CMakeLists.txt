add_library(UE3Ufbx STATIC ufbx.c)
add_library(UE3::Ufbx ALIAS UE3Ufbx)
target_include_directories(UE3Ufbx PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(UE3Ufbx PRIVATE c_std_11)
