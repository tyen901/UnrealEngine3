#include "EnginePrivate.h"

IMPLEMENT_CLASS(AClipMarker);
IMPLEMENT_CLASS(APolyMarker);
static_assert(sizeof(APolyMarker) == 0x1c0);
static_assert(sizeof(AKeypoint) == 0x1c0);
static_assert(sizeof(AClipMarker) == 0x1c0);

namespace UE3::RetailEngine
{
UClass* StaticClassPolyMarker()
{
	return APolyMarker::StaticClass();
}

UClass* StaticClassKeypoint()
{
	return AKeypoint::StaticClass();
}

UClass* StaticClassClipMarker()
{
	return AClipMarker::StaticClass();
}
}
