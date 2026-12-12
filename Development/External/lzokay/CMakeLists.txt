add_library(UE3LZO STATIC lzokay.cpp)
target_include_directories(UE3LZO PUBLIC "${CMAKE_CURRENT_LIST_DIR}")
target_compile_features(UE3LZO PRIVATE cxx_std_17)
