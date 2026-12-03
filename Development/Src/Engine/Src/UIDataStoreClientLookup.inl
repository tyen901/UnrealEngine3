// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

/**
 * Finds the data store indicated by DataStoreTag and returns a pointer to it.
 *
 * @param	DataStoreTag	A name corresponding to the 'Tag' property of a data store
 * @param	PlayerOwner		used for resolving the correct data stores in split-screen games.
 *
 * @return	a pointer to the data store that has a Tag corresponding to DataStoreTag, or NULL if no data
 *			were found with that tag.
 */
UUIDataStore* UDataStoreClient::FindDataStore( FName DataStoreTag, ULocalPlayer* PlayerOwner/*=NULL*/ )
{
	UUIDataStore* Result = NULL;

	if ( DataStoreTag != NAME_None )
	{
		// search the player data stores first
		if ( PlayerOwner != NULL )
		{
			INT PlayerDataIndex = FindPlayerDataStoreIndex(PlayerOwner);
			if ( PlayerDataIndex != INDEX_NONE )
			{
				FPlayerDataStoreGroup& DataStoreGroup = PlayerDataStores(PlayerDataIndex);
				for ( INT DataStoreIndex = 0; DataStoreIndex < DataStoreGroup.DataStores.Num(); DataStoreIndex++ )
				{
					if ( DataStoreGroup.DataStores(DataStoreIndex)->GetDataStoreID() == DataStoreTag )
					{
						Result = DataStoreGroup.DataStores(DataStoreIndex);
						break;
					}
				}
			}
		}

		if ( Result == NULL )
		{
			// now search the global data stores
			for ( INT DataStoreIndex = 0; DataStoreIndex < GlobalDataStores.Num(); DataStoreIndex++ )
			{
				if ( GlobalDataStores(DataStoreIndex)->GetDataStoreID() == DataStoreTag )
				{
					Result = GlobalDataStores(DataStoreIndex);
					break;
				}
			}
		}
	}

	return Result;
}

/**
 * Finds the index into the PlayerDataStores array for the data stores associated with the specified player.
 *
 * @param	PlayerOwner		the player to search for associated data stores for.
 */
INT UDataStoreClient::FindPlayerDataStoreIndex( ULocalPlayer* PlayerOwner ) const
{
	INT Result = INDEX_NONE;

	if ( GIsGame )
	{
		for ( INT DataStoreIndex = 0; DataStoreIndex < PlayerDataStores.Num(); DataStoreIndex++ )
		{
			const FPlayerDataStoreGroup& DataStoreGroup = PlayerDataStores(DataStoreIndex);
			if ( DataStoreGroup.PlayerOwner == PlayerOwner )
			{
				Result = DataStoreIndex;
				break;
			}
		}
	}
	else
	{
		if (PlayerDataStores.Num() > 0)
		{
			// Editor only ever has one player
			Result = 0;
		}
	}

	return Result;
}
