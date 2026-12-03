# Microsoft Windows SDK DirectShow BaseClasses sample (MIT).
FetchContent_Declare(editor_directshow
    URL https://codeload.github.com/microsoft/Windows-classic-samples/tar.gz/ac06e54a15e9a62443e400fffff190fb978ea586
    URL_HASH SHA256=ca94891a35c269db21e0c49752e136cd714f6b16b6498be22d765db1757f9f2b
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(editor_directshow)

set(editor_directshow_include "${editor_directshow_SOURCE_DIR}/Samples/Win7Samples/multimedia/directshow/baseclasses")
set(editor_directshow_files
    amextra.cpp amfilter.cpp amvideo.cpp arithutil.cpp combase.cpp cprop.cpp
    ctlutil.cpp ddmm.cpp dllentry.cpp dllsetup.cpp mtype.cpp outputq.cpp
    perflog.cpp pstream.cpp pullpin.cpp refclock.cpp renbase.cpp schedule.cpp
    seekpt.cpp source.cpp strmctl.cpp sysclock.cpp transfrm.cpp transip.cpp
    videoctl.cpp vtrans.cpp winctrl.cpp winutil.cpp wxlist.cpp wxutil.cpp)
list(TRANSFORM editor_directshow_files PREPEND "${editor_directshow_include}/")
# Invoke the diagnostic temporary without the obsolete qualified constructor syntax.
file(READ "${editor_directshow_include}/wxdebug.cpp" editor_directshow_debug)
string(REPLACE "CDisp::CDisp(pp);" "CDisp{pp};" editor_directshow_debug_fixed "${editor_directshow_debug}")
if(editor_directshow_debug STREQUAL editor_directshow_debug_fixed)
    message(FATAL_ERROR "DirectShow BaseClasses constructor compatibility patch no longer applies")
endif()
set(editor_directshow_debug_cpp "${CMAKE_CURRENT_BINARY_DIR}/DirectShowDebug.cpp")
file(CONFIGURE OUTPUT "${editor_directshow_debug_cpp}" CONTENT "${editor_directshow_debug_fixed}" @ONLY)

add_library(EditorDirectShow STATIC ${editor_directshow_files} "${editor_directshow_debug_cpp}")
target_include_directories(EditorDirectShow PUBLIC "${editor_directshow_include}")
target_compile_definitions(EditorDirectShow PRIVATE WIN32 UNICODE _UNICODE _LIB)
# Engine AVI capture includes streams.h under an 8-byte pack scope.
target_compile_options(EditorDirectShow PRIVATE /Zp8)
configure_file("${editor_directshow_SOURCE_DIR}/LICENSE" "${CMAKE_CURRENT_BINARY_DIR}/DirectShow-LICENSE.txt" COPYONLY)
