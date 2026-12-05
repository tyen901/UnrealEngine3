void USeqCond_IsInCombat::Activated()
{
	UBOOL bInCombat = FALSE;

	Super::Activated();

	TArray<UObject**> ObjVars;
	GetObjectVars(ObjVars,TEXT("Players"));

	for( INT Idx = 0; Idx < ObjVars.Num(); Idx++ )
	{
		AController *C = Cast<AController>(*(ObjVars(Idx)));
		if( !C )
		{
			APawn *P = Cast<APawn>(*(ObjVars(Idx)));
			if( P )
			{
				C = P->Controller;
			}
		}

		if( C && C->eventIsInCombat() )
		{
			bInCombat = TRUE;
			break;
		}
	}

	if( bInCombat )
	{
		OutputLinks(0).bHasImpulse = TRUE;
	}
	else
	{
		OutputLinks(1).bHasImpulse = TRUE;
	}
}
