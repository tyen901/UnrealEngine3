FString UPhysicsAsset::GetDesc()
{
	return FString::Printf( TEXT("%d Bodies, %d Constraints"), BodySetup.Num(), ConstraintSetup.Num() );
}

/** 
 * Returns detailed info to populate listview columns
 */
FString UPhysicsAsset::GetDetailedDescription( INT InIndex )
{
	FString Description = TEXT( "" );
	switch( InIndex )
	{
	case 0:
		Description = FString::Printf( TEXT( "%d Bodies" ), BodySetup.Num() );
		break;
	case 1:
		Description = FString::Printf( TEXT( "%d Constraints" ), ConstraintSetup.Num() );
		break;
	}
	return( Description );
}
