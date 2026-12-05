#include "EnginePrivate.h"
#include "UILayerBase.h"

static_assert(sizeof(UUILayerBase) == 0x3c);
IMPLEMENT_CLASS(UUILayerBase);

namespace UE3::RetailEngine
{
UClass* StaticClassUILayerBase() { return UUILayerBase::StaticClass(); }
}
