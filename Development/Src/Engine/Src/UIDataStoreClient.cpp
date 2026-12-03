#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD
static_assert(sizeof(UDataStoreClient) == 0x78);
static_assert(offsetof(UDataStoreClient, GlobalDataStores) == 0x48);
static_assert(offsetof(UDataStoreClient, PlayerDataStores) == 0x6c);
static_assert(sizeof(FPlayerDataStoreGroup) == 0x10);

#include "UIDataStoreClientLookup.inl"
#endif
