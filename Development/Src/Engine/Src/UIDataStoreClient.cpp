#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD
#include "SceneDataStore.h"
#include "UIScene.h"
#include "UnCoreNative.h"
#endif

IMPLEMENT_CLASS(UDataStoreClient)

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
#endif

/**
 * Loads and initializes all data store classes contained by the DataStoreClasses array
 */
void UDataStoreClient::InitializeDataStores()
{
	for ( INT DataStoreIndex = 0; DataStoreIndex < GlobalDataStoreClasses.Num(); DataStoreIndex++ )
	{
		UClass* DataStoreClass = LoadClass<UUIDataStore>(NULL, *GlobalDataStoreClasses(DataStoreIndex), NULL, LOAD_None, NULL);
		if (DataStoreClass != NULL )
		{
			// Allow the data store to load any dependent classes it will need later
			UUIDataStore* DefaultStore = DataStoreClass->GetDefaultObject<UUIDataStore>();
			DefaultStore->LoadDependentClasses();

			UUIDataStore* DataStore = CreateDataStore(DataStoreClass);
			if ( DataStore != NULL )
			{
				RegisterDataStore(DataStore);
			}
		}
#if !UE3_RETAIL_TD
		else
		{
			debugf(NAME_Warning, TEXT("Failed to load GlobalDataStoreClass '%s'"), *GlobalDataStoreClasses(DataStoreIndex));
		}
#endif
	}

	// PlayerDataStores are instanced when the player is created, so all we need to do is make sure the class is loaded to be compatible with streaming
	for ( INT PlayerDataStoreIndex = 0; PlayerDataStoreIndex < PlayerDataStoreClassNames.Num(); PlayerDataStoreIndex++ )
	{
		UClass* DataStoreClass = LoadClass<UUIDataStore>(NULL, *PlayerDataStoreClassNames(PlayerDataStoreIndex), NULL, LOAD_None, NULL);
		if ( DataStoreClass == NULL )
		{
#if !UE3_RETAIL_TD
			debugf(NAME_Warning, TEXT("Failed to load player data store class '%s'"), *PlayerDataStoreClassNames(PlayerDataStoreIndex));
#endif
		}
		else
		{
			// store the class in our array so that it doesn't get GC'd.
			PlayerDataStoreClasses.AddUniqueItem(DataStoreClass);
			// Allow the data store to load any dependent classes it will need later
			UUIDataStore* DefaultStore = DataStoreClass->GetDefaultObject<UUIDataStore>();
			DefaultStore->LoadDependentClasses();

			if (GIsEditor && !GIsGame)
			{
				// since we won't have any PlayerControllers in the editor, add all PlayerDataStores to the GlobalDataStores array
				UUIDataStore* PlayerDataStore = CreateDataStore(DataStoreClass);
				if ( PlayerDataStore != NULL )
				{
					RegisterDataStore(PlayerDataStore);
				}
			}
		}
	}
}

/**
 * Creates and initializes an instance of the data store class specified.
 *
 * @param	DataStoreClass	the data store class to create an instance of.  DataStoreClass should be a child class
 *							of UUIDataStore
 *
 * @return	a pointer to an instance of the data store class specified.
 */
UUIDataStore* UDataStoreClient::CreateDataStore( UClass* DataStoreClass )
{
	UUIDataStore* Result = NULL;
	if ( DataStoreClass != NULL && DataStoreClass->IsChildOf(UUIDataStore::StaticClass()) )
	{
		Result = ConstructObject<UUIDataStore>(DataStoreClass, this);
		Result->InitializeDataStore();
	}

	return Result;
}

#include "UIDataStoreClientLookup.inl"

/**
 * Adds a new data store to the GlobalDataStores array.
 *
 * @param	DataStore		the data store to add
 * @param	PlayerOwner		the player that this data store should be associated with.  If specified, the data store
 *							is added to the list of data stores for that player, rather than the global data stores array.
 *
 * @return	TRUE if the data store was successfully added, or if the data store was already in the list.
 */
UBOOL UDataStoreClient::RegisterDataStore( UUIDataStore* DataStore, ULocalPlayer* PlayerOwner/*=NULL*/ )
{
	UBOOL bResult = FALSE;
	if ( DataStore != NULL )
	{
		// this is the data store tag that will be used to reference the data store
		FName DataStoreID = DataStore->GetDataStoreID();

		// this is the index into the PlayerDataStores array for PlayerOwner, if specified
		INT PlayerDataIndex = INDEX_NONE;
		UBOOL bDataStoreRegistered = FALSE;

		// if a player was specified, find the location of this player's data stores in the PlayerDataStores array.
		if ( PlayerOwner != NULL )
		{
			PlayerDataIndex = FindPlayerDataStoreIndex(PlayerOwner);
			if ( PlayerDataIndex == INDEX_NONE )
			{
				// this is the first data store we're registering for this player, so add an entry for this player now
				PlayerDataIndex = PlayerDataStores.AddZeroed();
			}

			check(PlayerDataStores.IsValidIndex(PlayerDataIndex));
			FPlayerDataStoreGroup& DataStoreGroup = PlayerDataStores(PlayerDataIndex);
			bDataStoreRegistered = DataStoreGroup.DataStores.ContainsItem(DataStore);

			// if this data store group was just added, we'll need to assign the PlayerOwner.
			DataStoreGroup.PlayerOwner = PlayerOwner;
		}

		bDataStoreRegistered = bDataStoreRegistered || GlobalDataStores.ContainsItem(DataStore);

		// if we already have this data store in the list, indicate success
		if ( bDataStoreRegistered )
		{
			bResult = TRUE;
		}
		else if ( DataStoreID != NAME_None )
		{
			// make sure there isn't already a data store with this tag in the list
			UUIDataStore* ExistingDataStore = FindDataStore(DataStoreID,PlayerOwner);
			if ( ExistingDataStore == NULL )
			{
				// if this data store is associated with a player, add it to the player's data store group
				if ( PlayerOwner != NULL && PlayerDataIndex != INDEX_NONE )
				{
					checkSlow(PlayerDataStores.IsValidIndex(PlayerDataIndex));
					FPlayerDataStoreGroup& DataStoreGroup = PlayerDataStores(PlayerDataIndex);
					DataStoreGroup.DataStores.AddItem(DataStore);

					bResult = TRUE;
				}
				else
				{
                    GlobalDataStores.AddItem(DataStore);
					bResult = TRUE;
				}

				// notify the data store that it has been registered
				DataStore->OnRegister(PlayerOwner);
			}
#if !UE3_RETAIL_TD
			else
			{
				debugf(TEXT("Failed to register data store (%s) '%s': existing data store with identical tag '%s'"), *DataStoreID.ToString(), *DataStore->GetFullName(), *ExistingDataStore->GetFullName());
			}
#endif
		}
#if !UE3_RETAIL_TD
		else
		{
			debugf(TEXT("Failed to register data store '%s': doesn't have a valid tag"), *DataStore->GetFullName());
		}
#endif
	}

	return bResult;
}

/**
 * Removes a data store from the GlobalDataStores array.
 *
 * @param	DataStore	the data store to remove
 *
 * @return	TRUE if the data store was successfully removed, or if the data store wasn't in the list.
 */
UBOOL UDataStoreClient::UnregisterDataStore( UUIDataStore* DataStore )
{
	UBOOL bResult = FALSE;

	if ( DataStore != NULL )
	{
		INT DataStoreIndex = GlobalDataStores.FindItemIndex(DataStore);

		// if this data store isn't in the list, treat as successful
		if ( DataStoreIndex == INDEX_NONE )
		{
			// search through the player data stores
			for ( INT PlayerDataIndex = 0; PlayerDataIndex < PlayerDataStores.Num(); PlayerDataIndex++ )
			{
				FPlayerDataStoreGroup& DataStoreGroup = PlayerDataStores(PlayerDataIndex);
				DataStoreIndex = DataStoreGroup.DataStores.FindItemIndex(DataStore);
				if ( DataStoreIndex != INDEX_NONE )
				{
					ULocalPlayer* PlayerOwner = DataStoreGroup.PlayerOwner;

					//@todo - perhaps add a hook to the UIDataStore class for overriding removal
					DataStoreGroup.DataStores.Remove(DataStoreIndex);

					// notify the data store that is has been unregistered
					DataStore->OnUnregister(PlayerOwner);

					// if this is the last data store associated with this player, remove the data store group as well
					if ( DataStoreGroup.DataStores.Num() == 0 )
					{
						PlayerDataStores.Remove(PlayerDataIndex);
					}

					bResult = TRUE;
					break;
				}
			}

			//@todo - hmm...should we return TRUE if the data store wasn't registered?
			bResult = TRUE;
		}
		else
		{
			//@todo - perhaps add a hook to the UIDataStore class for overriding removal
			GlobalDataStores.Remove(DataStoreIndex);

			// notify the data store that is has been unregistered
			DataStore->OnUnregister(NULL);
			bResult = TRUE;
		}
	}

	return bResult;
}

DECLARE_FUNCTION(UDataStoreClient::execFindDataStore)
{
	P_GET_NAME(DataStoreTag);
	P_GET_OBJECT_OPTX(ULocalPlayer,PlayerOwner,NULL);
	P_FINISH;
	*(class UUIDataStore**)Result=this->FindDataStore(DataStoreTag,PlayerOwner);
}
DECLARE_FUNCTION(UDataStoreClient::execCreateDataStore)
{
	P_GET_OBJECT(UClass,DataStoreClass);
	P_FINISH;
	*(class UUIDataStore**)Result=this->CreateDataStore(DataStoreClass);
}
DECLARE_FUNCTION(UDataStoreClient::execRegisterDataStore)
{
	P_GET_OBJECT(UUIDataStore,DataStore);
	P_GET_OBJECT_OPTX(ULocalPlayer,PlayerOwner,NULL);
	P_FINISH;
	*(UBOOL*)Result=this->RegisterDataStore(DataStore,PlayerOwner);
}
DECLARE_FUNCTION(UDataStoreClient::execUnregisterDataStore)
{
	P_GET_OBJECT(UUIDataStore,DataStore);
	P_FINISH;
	*(UBOOL*)Result=this->UnregisterDataStore(DataStore);
}
DECLARE_FUNCTION(UDataStoreClient::execFindPlayerDataStoreIndex)
{
	P_GET_OBJECT(ULocalPlayer,PlayerOwner);
	P_FINISH;
	*(INT*)Result=this->FindPlayerDataStoreIndex(PlayerOwner);
}

#if UE3_RETAIL_TD
void UDataStoreClient::GetAvailableDataStores(UUIScene* CurrentScene, TArray<UUIDataStore*>& OutDataStores)
{
	OutDataStores.Empty();
	for (INT Index = 0; Index < GlobalDataStores.Num(); ++Index)
	{
		if (UUIDataStore* Store = GlobalDataStores(Index))
		{
			OutDataStores.AddItem(Store);
		}
	}
	if (CurrentScene)
	{
		if (CurrentScene->PlayerOwner)
		{
			const TArray<UUIDataStore*>& Stores = PlayerDataStores(FindPlayerDataStoreIndex(CurrentScene->PlayerOwner)).DataStores;
			for (INT Index = 0; Index < Stores.Num(); ++Index)
			{
				if (UUIDataStore* Store = Stores(Index))
				{
					OutDataStores.AddItem(Store);
				}
			}
		}
		if (USceneDataStore* SceneStore = CurrentScene->GetSceneDataStore())
		{
			OutDataStores.AddItem(SceneStore);
		}
	}
}

DECLARE_FUNCTION(UDataStoreClient::execGetAvailableDataStores)
{
	P_GET_OBJECT(UUIScene, CurrentScene);
	P_GET_TARRAY_REF(UUIDataStore*, OutDataStores);
	P_FINISH;
	GetAvailableDataStores(CurrentScene, OutDataStores);
}

namespace
{
const Native* FindDataStoreClientNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Function;
	} Entries[] =
	{
		{ TEXT("intUDataStoreClientexecFindPlayerDataStoreIndex"), static_cast<Native>(&UDataStoreClient::execFindPlayerDataStoreIndex) },
		{ TEXT("intUDataStoreClientexecGetAvailableDataStores"), static_cast<Native>(&UDataStoreClient::execGetAvailableDataStores) },
		{ TEXT("intUDataStoreClientexecUnregisterDataStore"), static_cast<Native>(&UDataStoreClient::execUnregisterDataStore) },
		{ TEXT("intUDataStoreClientexecRegisterDataStore"), static_cast<Native>(&UDataStoreClient::execRegisterDataStore) },
		{ TEXT("intUDataStoreClientexecCreateDataStore"), static_cast<Native>(&UDataStoreClient::execCreateDataStore) },
		{ TEXT("intUDataStoreClientexecFindDataStore"), static_cast<Native>(&UDataStoreClient::execFindDataStore) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailDataStoreClientRegistrant(INT& Lookup)
{
	UDataStoreClient::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindDataStoreClientNative);
}
#endif
