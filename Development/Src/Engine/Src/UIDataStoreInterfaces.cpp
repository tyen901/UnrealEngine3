#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD
static_assert(sizeof(UUIDataStoreSubscriber) == 0x3c);
static_assert(sizeof(UUIDataStorePublisher) == 0x3c);
static_assert(sizeof(UUIListElementCellProvider) == 0x3c);
static_assert(sizeof(UUIListElementProvider) == 0x3c);
static_assert(sizeof(IUIDataStoreSubscriber) == 0x4);
static_assert(sizeof(IUIDataStorePublisher) == 0x4);

static_assert(sizeof(IUIListElementCellProvider) == 0x4);
static_assert(sizeof(IUIListElementProvider) == 0x4);
static_assert(sizeof(FUIListSortingParameters) == 0x0c);

UBOOL IUIListElementProvider::SortListElements(FName, TArray<FUIListItem>&, const FUIListSortingParameters&)
{
	return FALSE;
}

UBOOL IUIListElementProvider::IsElementEnabled(FName, INT)
{
	return TRUE;
}

IMPLEMENT_CLASS(UUIDataStoreSubscriber)
IMPLEMENT_CLASS(UUIDataStorePublisher)
IMPLEMENT_CLASS(UUIListElementCellProvider)
IMPLEMENT_CLASS(UUIListElementProvider)

namespace UE3::RetailEngine
{
UClass* StaticClassUIDataStoreSubscriber()
{
	return UUIDataStoreSubscriber::StaticClass();
}

UClass* StaticClassUIDataStorePublisher()
{
	return UUIDataStorePublisher::StaticClass();
}

UClass* StaticClassUIListElementCellProvider()
{
	return UUIListElementCellProvider::StaticClass();
}

UClass* StaticClassUIListElementProvider()
{
	return UUIListElementProvider::StaticClass();
}
}
#endif
