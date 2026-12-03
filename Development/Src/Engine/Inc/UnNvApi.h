#pragma once

#if defined(__MINGW32__)
// NVAPI's SAL fallbacks are scoped per header. Include children first so
// a nested header cannot clear the parent header's MinGW annotations.
#include <nvapi_lite_common.h>
#include <nvapi_lite_sli.h>
#include <nvapi_lite_surround.h>
#include <nvapi_lite_stereo.h>
#include <nvapi_lite_d3dext.h>
#endif
#include <nvapi.h>
