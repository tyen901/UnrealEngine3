#include "EnginePrivate.h"

#if UE3_RETAIL_NATIVE_LOOKUP

IMPLEMENT_CLASS(AJuicePerformancePoint);

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(AJuicePerformancePoint) == 0x1d8);
static_assert(offsetof(AJuicePerformancePoint, PointName) == 0x1c0);
static_assert(offsetof(AJuicePerformancePoint, StreamingLevels) == 0x1cc);
#endif

namespace UE3::RetailEngine
{
UClass* StaticClassJuicePerformancePoint()
{
	return AJuicePerformancePoint::StaticClass();
}
}

#endif
