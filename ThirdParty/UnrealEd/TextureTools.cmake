include(FetchContent)
include(CheckIncludeFiles)
find_package(Git REQUIRED)

FetchContent_Declare(editor_nvtt
    URL https://codeload.github.com/castano/nvidia-texture-tools/tar.gz/de8f0153c0623d596644bad633150e83fb7d07ce
    URL_HASH SHA256=385570ddcc1b4f8a00879a80d7bee8494021bd4fa1c481ff83e22c42f2c6cfba
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR cmake/ue3-library)
# Build the memory-to-texture codec, not the upstream command-line tools or their image-file codecs.
FetchContent_MakeAvailable(editor_nvtt)

set(nvtt_patch "${CMAKE_CURRENT_LIST_DIR}/TextureToolsWin32.patch")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${nvtt_patch}")
get_filename_component(nvtt_source_parent "${editor_nvtt_SOURCE_DIR}" DIRECTORY)
set(nvtt_patch_command "${CMAKE_COMMAND}" -E env --unset=GIT_DIR --unset=GIT_WORK_TREE
    "GIT_CEILING_DIRECTORIES=${nvtt_source_parent}" "${GIT_EXECUTABLE}" apply --ignore-space-change)
execute_process(COMMAND ${nvtt_patch_command} --reverse --check "${nvtt_patch}"
    WORKING_DIRECTORY "${editor_nvtt_SOURCE_DIR}" RESULT_VARIABLE nvtt_patch_applied
    OUTPUT_QUIET ERROR_QUIET)
if(NOT nvtt_patch_applied EQUAL 0)
    execute_process(COMMAND ${nvtt_patch_command} "${nvtt_patch}"
        WORKING_DIRECTORY "${editor_nvtt_SOURCE_DIR}" COMMAND_ERROR_IS_FATAL ANY)
endif()

set(nvtt "${editor_nvtt_SOURCE_DIR}/src")
set(nvtt_config "${CMAKE_CURRENT_BINARY_DIR}/nvtt-config")
check_include_files("signal.h" NVTT_HAVE_SIGNAL_H)
check_include_files("execinfo.h" NVTT_HAVE_EXECINFO_H)
check_include_files("malloc.h" NVTT_HAVE_MALLOC_H)
block(SCOPE_FOR VARIABLES)
    set(HAVE_STDARG_H TRUE)
    set(HAVE_SIGNAL_H "${NVTT_HAVE_SIGNAL_H}")
    set(HAVE_EXECINFO_H "${NVTT_HAVE_EXECINFO_H}")
    set(HAVE_MALLOC_H "${NVTT_HAVE_MALLOC_H}")
    set(HAVE_PNG FALSE)
    set(HAVE_JPEG FALSE)
    set(HAVE_TIFF FALSE)
    set(HAVE_OPENEXR FALSE)
    configure_file("${nvtt}/nvconfig.h.in" "${nvtt_config}/nvconfig.h")
endblock()

set(nvtt_sources
    nvcore/Debug.cpp nvcore/Library.cpp nvcore/Memory.cpp nvcore/Radix.cpp
    nvcore/StrLib.cpp nvcore/TextReader.cpp nvcore/TextWriter.cpp nvcore/poshlib/posh.c
    nvmath/Basis.cpp nvmath/Montecarlo.cpp nvmath/Random.cpp nvmath/SphericalHarmonic.cpp
    nvmath/Triangle.cpp nvmath/TriBox.cpp
    nvimage/BlockDXT.cpp nvimage/ColorBlock.cpp nvimage/DirectDrawSurface.cpp
    nvimage/Filter.cpp nvimage/FloatImage.cpp nvimage/HoleFilling.cpp nvimage/Image.cpp
    nvimage/ImageIO.cpp nvimage/NormalMap.cpp nvimage/NormalMipmap.cpp nvimage/Quantize.cpp
    nvtt/CompressDXT.cpp nvtt/CompressRGB.cpp nvtt/CompressionOptions.cpp
    nvtt/Compressor.cpp nvtt/InputOptions.cpp nvtt/OptimalCompressDXT.cpp
    nvtt/OutputOptions.cpp nvtt/QuickCompressDXT.cpp nvtt/nvtt.cpp
    nvtt/cuda/CudaCompressDXT.cpp nvtt/cuda/CudaUtils.cpp
    nvtt/squish/colourblock.cpp nvtt/squish/colourfit.cpp nvtt/squish/colourset.cpp
    nvtt/squish/fastclusterfit.cpp nvtt/squish/maths.cpp nvtt/squish/weightedclusterfit.cpp)
list(TRANSFORM nvtt_sources PREPEND "${nvtt}/")
add_library(EditorNvtt SHARED ${nvtt_sources})
set_target_properties(EditorNvtt PROPERTIES OUTPUT_NAME nvtt)
target_compile_definitions(EditorNvtt PRIVATE NVTT_EXPORTS NVTT_SHARED=1)
target_include_directories(EditorNvtt
    PUBLIC "${nvtt}"
    PRIVATE "${nvtt_config}" "${nvtt}/nvtt" "${nvtt}/nvtt/squish")
target_compile_definitions(EditorNvtt PRIVATE SQUISH_USE_SSE=2 SQUISH_USE_ALTIVEC=0)
if(MSVC)
    target_compile_definitions(EditorNvtt PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
    target_compile_options(EditorNvtt PRIVATE /Zp8)
else()
    target_compile_options(EditorNvtt PRIVATE -msse2)
endif()
target_link_libraries(EditorNvtt PRIVATE ${CMAKE_DL_LIBS})

# Stock UE3 uses the CPU encoder. A Win32 CUDA toolkit can also build NVTT's authentic kernels.
set(UE3_NVTT_CUDA_TOOLKIT "$ENV{UE3_NVTT_CUDA_TOOLKIT}" CACHE PATH "CUDA 11.8 Windows Toolkit for optional Win32 NVTT acceleration")
if(UE3_NVTT_CUDA_TOOLKIT)
    set(nvcc "${UE3_NVTT_CUDA_TOOLKIT}/bin/nvcc.exe")
    set(cuda_headers "${UE3_NVTT_CUDA_TOOLKIT}/include")
    set(cudart "${UE3_NVTT_CUDA_TOOLKIT}/lib/Win32/cudart_static.lib")
    if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4 OR
       NOT EXISTS "${nvcc}" OR NOT EXISTS "${cuda_headers}/cuda_runtime.h" OR NOT EXISTS "${cudart}")
        message(FATAL_ERROR "UE3_NVTT_CUDA_TOOLKIT must contain a Win32 CUDA 11.8 compiler, headers and runtime")
    endif()
    execute_process(COMMAND "${nvcc}" --version
        OUTPUT_VARIABLE nvcc_version COMMAND_ERROR_IS_FATAL ANY)
    if(NOT nvcc_version MATCHES "release 11\\.8,")
        message(FATAL_ERROR "NVTT's Win32 CUDA build requires CUDA 11.8")
    endif()
    set(cuda_host "${CMAKE_CXX_COMPILER}")
    if(DEFINED ENV{CUDAHOSTCXX} AND NOT "$ENV{CUDAHOSTCXX}" STREQUAL "")
        set(cuda_host "$ENV{CUDAHOSTCXX}")
    endif()
    set(cuda_kernel "${nvtt}/nvtt/cuda/CompressKernel.cu")
    set(cuda_object "${CMAKE_CURRENT_BINARY_DIR}/NvttCompressKernel.obj")
    add_custom_command(OUTPUT "${cuda_object}"
        COMMAND "${nvcc}" -m32 -ccbin "${cuda_host}" -Xcompiler=/MD
            -gencode arch=compute_52,code=compute_52 -c "${cuda_kernel}" -o "${cuda_object}"
        DEPENDS "${cuda_kernel}" "${nvtt}/nvtt/cuda/CudaMath.h"
            "${nvtt}/nvtt/SingleColorLookup.h" "${nvcc}"
        VERBATIM)
    set_source_files_properties("${cuda_object}" PROPERTIES EXTERNAL_OBJECT TRUE)
    target_sources(EditorNvtt PRIVATE "${cuda_object}")
    target_compile_definitions(EditorNvtt PRIVATE HAVE_CUDA)
    target_include_directories(EditorNvtt PRIVATE "${cuda_headers}")
    target_link_libraries(EditorNvtt PRIVATE "${cudart}")
endif()
