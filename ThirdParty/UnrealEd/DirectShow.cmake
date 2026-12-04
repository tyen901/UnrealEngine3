# Microsoft Windows SDK DirectShow BaseClasses sample (MIT).
set(editor_directshow_include "${CMAKE_CURRENT_LIST_DIR}/../DirectShow/Source")
set(editor_directshow_files
    amextra.cpp amfilter.cpp amvideo.cpp arithutil.cpp combase.cpp cprop.cpp
    ctlutil.cpp ddmm.cpp dllentry.cpp dllsetup.cpp mtype.cpp outputq.cpp
    perflog.cpp pstream.cpp pullpin.cpp refclock.cpp renbase.cpp schedule.cpp
    seekpt.cpp source.cpp strmctl.cpp sysclock.cpp transfrm.cpp transip.cpp
    videoctl.cpp vtrans.cpp winctrl.cpp winutil.cpp wxdebug.cpp wxlist.cpp wxutil.cpp)
list(TRANSFORM editor_directshow_files PREPEND "${editor_directshow_include}/")
add_library(EditorDirectShow STATIC ${editor_directshow_files})
target_include_directories(EditorDirectShow PUBLIC "${editor_directshow_include}")
target_compile_definitions(EditorDirectShow PRIVATE WIN32 UNICODE _UNICODE _LIB)
# Engine AVI capture includes streams.h under an 8-byte pack scope.
target_compile_options(EditorDirectShow PRIVATE /Zp8)
configure_file("${CMAKE_CURRENT_LIST_DIR}/../DirectShow/LICENSE" "${CMAKE_CURRENT_BINARY_DIR}/DirectShow-LICENSE.txt" COPYONLY)
