/**
 * Finds the index for the GameResourceDataProvider with a tag matching ProviderTag.
 *
 * @return	the index into the ElementProviderTypes array for the GameResourceDataProvider element that has the
 *			tag specified, or INDEX_NONE if there are no elements of the ElementProviderTypes array that have that tag.
 */
INT UUIDataStore_GameResource::FindProviderTypeIndex( FName ProviderTag ) const
{
	INT Result = INDEX_NONE;

	for ( INT ProviderIndex = 0; ProviderIndex < ElementProviderTypes.Num(); ProviderIndex++ )
	{
		const FGameResourceDataProvider& Provider = ElementProviderTypes(ProviderIndex);
		if ( Provider.ProviderTag == ProviderTag )
		{
			Result = ProviderIndex;
			break;
		}
	}

	return Result;
}

/**
 * Get the UIResourceDataProvider instances associated with the tag.
 *
 * @param	ProviderTag		the tag to find instances for; should match the ProviderTag value of an element in the ElementProviderTypes array.
 * @param	out_Providers	receives the list of provider instances. this array is always emptied first.
 *
 * @return	the list of UIResourceDataProvider instances registered for ProviderTag.
 */
UBOOL UUIDataStore_GameResource::GetResourceProviders( FName ProviderTag, TArray<UUIResourceDataProvider*>& out_Providers ) const
{
	out_Providers.Empty();
	ListElementProviders.MultiFind(ProviderTag, out_Providers);
	// we may support this data provider type, but there just may not be any instances created, so check our
	// list of providers as well
	return out_Providers.Num() > 0 || FindProviderTypeIndex(ProviderTag) != INDEX_NONE;
}
