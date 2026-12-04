#include "EnginePrivate.h"

IMPLEMENT_CLASS(AClipMarker);
static_assert(sizeof(AKeypoint) == 0x1c0);
static_assert(sizeof(AClipMarker) == 0x1c0);

namespace UE3::RetailEngine
{
UClass* StaticClassKeypoint()
{
	return AKeypoint::StaticClass();
}

UClass* StaticClassClipMarker()
{
	return AClipMarker::StaticClass();
}
}
