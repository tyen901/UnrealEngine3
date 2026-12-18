include("${CMAKE_CURRENT_LIST_DIR}/../PinnedSources.cmake")
ue3_declare_pinned_sources()
FetchContent_MakeAvailable(UE3DirectShowSource)

set(baseclasses "${ue3directshowsource_SOURCE_DIR}/Samples/Win7Samples/multimedia/directshow/baseclasses")
set(sources
    amextra.cpp amfilter.cpp amvideo.cpp arithutil.cpp combase.cpp cprop.cpp
    ctlutil.cpp ddmm.cpp dllentry.cpp dllsetup.cpp mtype.cpp outputq.cpp
    perflog.cpp pstream.cpp pullpin.cpp refclock.cpp renbase.cpp schedule.cpp
    seekpt.cpp source.cpp strmctl.cpp sysclock.cpp transfrm.cpp transip.cpp
    videoctl.cpp vtrans.cpp winctrl.cpp winutil.cpp wxdebug.cpp wxlist.cpp wxutil.cpp)
list(TRANSFORM sources PREPEND "${baseclasses}/")

add_library(UE3DirectShow STATIC ${sources})
target_include_directories(UE3DirectShow PUBLIC "${baseclasses}")
target_compile_definitions(UE3DirectShow PRIVATE UNICODE _UNICODE _LIB)
target_compile_options(UE3DirectShow PRIVATE /Zp8)
