#pragma once

// UBT uses /Zp4, but the source-built decoder's ABI uses the default packing.
#pragma pack(push, 8)
#include "ufbx.h"
#pragma pack(pop)

#if defined(_MSC_VER) && defined(_M_IX86)
static_assert(alignof(ufbx_load_opts) == 8 && alignof(ufbx_scene) == 8 && alignof(ufbx_node) == 8,
	"ufbx uses the default Win32 packing, not UnrealBuildTool's /Zp4.");
#endif
