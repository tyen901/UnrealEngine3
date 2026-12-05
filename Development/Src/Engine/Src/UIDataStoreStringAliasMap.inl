ULocalPlayer* UUIDataStore_StringAliasMap::GetPlayerOwner() const
{
	ULocalPlayer* Result = NULL;

	if ( GEngine != NULL && GEngine->GamePlayers.IsValidIndex(PlayerIndex) )
	{
		Result = GEngine->GamePlayers(PlayerIndex);
	}

	return Result;
}

/**
 * Called when this data store is added to the data store manager's list of active data stores.
 *
 * @param	PlayerOwner		the player that will be associated with this DataStore.  Only relevant if this data store is
 *							associated with a particular player; NULL if this is a global data store.
 */
void UUIDataStore_StringAliasMap::OnRegister( ULocalPlayer* PlayerOwner )
{
	if ( GEngine != NULL && PlayerOwner != NULL )
	{
		// set the PlayerIndex for this player
		PlayerIndex = GEngine->GamePlayers.FindItemIndex(PlayerOwner);
	}

	// add a field for each mapping in the array
	for ( INT MapIdx = 0; MapIdx < MenuInputMapArray.Num(); MapIdx++ )
	{
		FUIMenuInputMap &InputMap = MenuInputMapArray(MapIdx);
		TMap<FName, INT> *SetMap = MenuInputSets.Find(InputMap.Set);

		if(SetMap==NULL)
		{
			SetMap = &MenuInputSets.Set(InputMap.Set, TMap<FName, INT>());
		}

		if(SetMap)
		{
			SetMap->Set(InputMap.FieldName, MapIdx);
		}

	}

	Super::OnRegister(PlayerOwner);
}

/**
 * Attempts to find a mapping index given a field name.
 *
 * @param FieldName		Fieldname to search for.
 *
 * @return Returns the index of the mapping in the mapping array, otherwise INDEX_NONE if the mapping wasn't found.
 */
INT UUIDataStore_StringAliasMap::FindMappingWithFieldName( const FString& FieldName, const FString &SetName )
{
	INT Result = INDEX_NONE;

	// add a field for each mapping in the array
	TMap<FName, INT> *SetMap = MenuInputSets.Find(*SetName);

	if(SetMap)
	{
		INT *FieldIdx = SetMap->Find(*FieldName);

		if(FieldIdx)
		{
			Result = *FieldIdx;
		}
	}

	return Result;
}


/**
 * Set MappedString to be the localized string using the FieldName as a key
 * Returns the index into the mapped string array of where it was found.
 */
INT UUIDataStore_StringAliasMap::GetStringWithFieldName( const FString& FieldName, FString& MappedString )
{
	INT FieldIdx = FindMappingWithFieldName(FieldName);

	if(FieldIdx != INDEX_NONE)
	{
		MappedString = MenuInputMapArray(FieldIdx).MappedText;
	}

	return FieldIdx;
}
