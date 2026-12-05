#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"

IMPLEMENT_CLASS(USequenceFrame);
IMPLEMENT_CLASS(USequenceFrameWrapped);

#if UE3_RETAIL_NATIVE_LOOKUP
#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USequenceFrame) == 0xa4);
static_assert(sizeof(USequenceFrameWrapped) == sizeof(USequenceFrame));
static_assert(offsetof(USequenceFrame, SizeX) == 0x84);
static_assert(offsetof(USequenceFrame, SizeY) == 0x88);
static_assert(offsetof(USequenceFrame, BorderWidth) == 0x8c);
static_assert(offsetof(USequenceFrame, BorderColor) == 0x94);
static_assert(offsetof(USequenceFrame, FillColor) == 0x98);
static_assert(offsetof(USequenceFrame, FillTexture) == 0x9c);
static_assert(offsetof(USequenceFrame, FillMaterial) == 0xa0);
#endif

namespace UE3::RetailEngine
{
UClass* StaticClassSequenceFrame()
{
	return USequenceFrame::StaticClass();
}

UClass* StaticClassSequenceFrameWrapped()
{
	return USequenceFrameWrapped::StaticClass();
}
}
#endif
