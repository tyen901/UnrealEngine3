#include "EnginePrivate.h"
#include "UIComponent.h"

#if UE3_RETAIL_TD
static_assert(sizeof(UUIComponent) == 0x48);
static_assert(sizeof(UUIComp_Event) == 0x68);
static_assert(offsetof(UUIComp_Event, EventContainer) == 0x54);

IMPLEMENT_CLASS(UUIComponent)
IMPLEMENT_CLASS(UUIComp_Event)

namespace UE3::RetailEngine
{
UClass* StaticClassUIComponent()
{
	return UUIComponent::StaticClass();
}
}
#endif
