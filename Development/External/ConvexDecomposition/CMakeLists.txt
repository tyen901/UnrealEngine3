# Native library from ros/convex_decomposition at 277fa09146fe498308f03487931de9377ba6bdba.
add_library(UE3ConvexDecomposition STATIC
    Source/ConvexDecomposition.cpp
    Source/bestfit.cpp
    Source/bestfitobb.cpp
    Source/cd_hull.cpp
    Source/cd_wavefront.cpp
    Source/concavity.cpp
    Source/fitsphere.cpp
    Source/float_math.cpp
    Source/meshvolume.cpp
    Source/planetri.cpp
    Source/raytri.cpp
    Source/splitplane.cpp
    Source/triangulate.cpp
    Source/vlookup.cpp)
target_include_directories(UE3ConvexDecomposition PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_compile_options(UE3ConvexDecomposition PRIVATE /Zp8)
