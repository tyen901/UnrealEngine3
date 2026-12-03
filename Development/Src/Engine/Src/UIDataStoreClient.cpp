#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

/**
 * Creates and initializes an instance of a UDataStoreClient.
 *
 * @param	InOuter		the object to use for Outer when creating the global data store client
 *
 * @return	a pointer to a fully initialized instance of the global data store client class.
 */
UDataStoreClient* FGlobalDataStoreClientManager::CreateGlobalDataStoreClient( UObject* InOuter ) const
{
	UDataStoreClient* Result = NULL;
	if ( GEngine->DataStoreClientClass != NULL )
	{
		Result = ConstructObject<UDataStoreClient>(GEngine->DataStoreClientClass, InOuter, NAME_None, RF_Transient);
		if ( Result != NULL )
		{
			Result->AddToRoot();
		}
	}

	return Result;
}

#if UE3_RETAIL_TD
static_assert(sizeof(UDataStoreClient) == 0x78);
static_assert(offsetof(UDataStoreClient, GlobalDataStores) == 0x48);
static_assert(offsetof(UDataStoreClient, PlayerDataStores) == 0x6c);
static_assert(sizeof(FPlayerDataStoreGroup) == 0x10);

#include "UIDataStoreClientLookup.inl"
#endif
