include(CheckIncludeFiles)

set(nvtt_source "${CMAKE_CURRENT_LIST_DIR}/src/src")
check_include_files(stdarg.h HAVE_STDARG_H)
check_include_files(signal.h HAVE_SIGNAL_H)
check_include_files(malloc.h HAVE_MALLOC_H)
check_include_files(unistd.h HAVE_UNISTD_H)
check_include_files(execinfo.h HAVE_EXECINFO_H)
configure_file("${nvtt_source}/nvconfig.h.in" "${CMAKE_CURRENT_BINARY_DIR}/nvconfig.h")

set(sources
    nvcore/Debug.cpp nvcore/Memory.cpp nvcore/StrLib.cpp nvcore/TextReader.cpp
    nvcore/TextWriter.cpp nvcore/Radix.cpp nvcore/poshlib/posh.c
    nvmath/Montecarlo.cpp nvmath/Random.cpp nvmath/SphericalHarmonic.cpp
    nvmath/Basis.cpp nvmath/Triangle.cpp nvmath/TriBox.cpp
    nvimage/FloatImage.cpp nvimage/Filter.cpp nvimage/Image.cpp nvimage/ImageIO.cpp
    nvimage/ColorBlock.cpp nvimage/BlockDXT.cpp nvimage/HoleFilling.cpp
    nvimage/DirectDrawSurface.cpp nvimage/Quantize.cpp nvimage/NormalMap.cpp nvimage/NormalMipmap.cpp
    nvtt/CompressDXT.cpp nvtt/CompressRGB.cpp nvtt/CompressionOptions.cpp
    nvtt/Compressor.cpp nvtt/InputOptions.cpp nvtt/OptimalCompressDXT.cpp
    nvtt/OutputOptions.cpp nvtt/QuickCompressDXT.cpp nvtt/nvtt.cpp nvtt/nvtt_wrapper.cpp
    nvtt/cuda/CudaCompressDXT.cpp nvtt/cuda/CudaUtils.cpp
    nvtt/squish/colourblock.cpp nvtt/squish/colourfit.cpp nvtt/squish/colourset.cpp
    nvtt/squish/fastclusterfit.cpp nvtt/squish/maths.cpp nvtt/squish/weightedclusterfit.cpp)
list(TRANSFORM sources PREPEND "${nvtt_source}/")
add_library(UE3Nvtt STATIC ${sources})
target_include_directories(UE3Nvtt SYSTEM PUBLIC "${nvtt_source}")
target_include_directories(UE3Nvtt PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${nvtt_source}/nvtt" "${nvtt_source}/nvtt/squish")
target_compile_definitions(UE3Nvtt PRIVATE NVTT_EXPORTS SQUISH_USE_SSE=2 SQUISH_USE_ALTIVEC=0)
if(MSVC)
    target_compile_definitions(UE3Nvtt PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
endif()
add_library(UE3::Nvtt ALIAS UE3Nvtt)
