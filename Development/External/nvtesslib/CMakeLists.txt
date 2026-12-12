add_library(UE3NvTess STATIC src/nvtess.cpp)
target_include_directories(UE3NvTess PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/inc")
add_library(UE3::NvTess ALIAS UE3NvTess)
