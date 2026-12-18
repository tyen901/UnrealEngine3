include("${CMAKE_CURRENT_LIST_DIR}/../PinnedSources.cmake")
ue3_declare_pinned_sources()
FetchContent_MakeAvailable(UE3KissFFTSource)

add_library(UE3KissFFT STATIC
    "${ue3kissfftsource_SOURCE_DIR}/kiss_fft.c"
    "${ue3kissfftsource_SOURCE_DIR}/tools/kiss_fftnd.c")
target_include_directories(UE3KissFFT PUBLIC "${ue3kissfftsource_SOURCE_DIR}")
