include(FetchContent)

FetchContent_Declare(
    flite_source
    URL https://codeload.github.com/festvox/flite/tar.gz/refs/tags/v2.2
    URL_HASH SHA256=ab1555fe5adc3f99f1d4a1a0eb1596d329fd6d74f1464a0097c81f53c0cf9e5c
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
)
FetchContent_MakeAvailable(flite_source)

set(flite "${flite_source_SOURCE_DIR}")
set(flite_sources)
foreach(part cg hrg lexicon regex speech stats synth wavesynth)
    file(GLOB part_sources "${flite}/src/${part}/*.c")
    list(APPEND flite_sources ${part_sources})
endforeach()
foreach(voice cmu_us_kal16 cmu_us_awb cmu_us_rms cmu_us_slt usenglish)
    file(GLOB voice_sources "${flite}/lang/${voice}/*.c")
    list(APPEND flite_sources ${voice_sources})
endforeach()
foreach(source cmu_lts_rules cmu_lts_model cmu_lex cmu_lex_entries cmu_lex_data cmu_postlex)
    list(APPEND flite_sources "${flite}/lang/cmulex/${source}.c")
endforeach()
foreach(source auclient auserver audio au_streaming au_none)
    list(APPEND flite_sources "${flite}/src/audio/${source}.c")
endforeach()
foreach(source cst_alloc cst_error cst_string cst_wchar cst_tokenstream cst_val cst_features
        cst_endian cst_socket cst_val_const cst_val_user cst_args cst_url cst_file_stdio)
    list(APPEND flite_sources "${flite}/src/utils/${source}.c")
endforeach()

if(WIN32)
    list(APPEND flite_sources "${flite}/src/utils/cst_mmap_win32.c")
else()
    list(APPEND flite_sources "${flite}/src/utils/cst_mmap_posix.c")
endif()

add_library(RetailFlite STATIC ${flite_sources})
target_include_directories(RetailFlite SYSTEM PUBLIC "${flite}/include")
target_include_directories(RetailFlite PRIVATE "${flite}/lang/usenglish" "${flite}/lang/cmulex")
target_compile_definitions(RetailFlite PRIVATE CST_AUDIO_NONE)
if(WIN32)
    target_compile_definitions(RetailFlite PRIVATE UNDER_WINDOWS WIN32 CST_NO_SOCKETS)
    if(NOT MSVC AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        # Emit Flite's Windows C99 stdio helpers once with GNU inline linkage.
        set_source_files_properties("${flite}/src/utils/cst_val.c"
            PROPERTIES COMPILE_OPTIONS -fgnu89-inline)
    endif()
else()
    target_link_libraries(RetailFlite PUBLIC m)
endif()
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
    target_compile_options(RetailFlite PRIVATE -Wno-incompatible-function-pointer-types)
endif()
