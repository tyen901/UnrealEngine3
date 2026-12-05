/* Controller Tick
Controllers are never animated, and do not look for an owner to be ticked before them
Non-player controllers don't support being an autonomous proxy
*/
UBOOL AController::Tick( FLOAT DeltaSeconds, ELevelTick TickType )
{
	bTicked = GWorld->Ticked;

	if (TickType == LEVELTICK_ViewportsOnly)
	{
		return TRUE;
	}

	if( Role>=ROLE_SimulatedProxy )
	{
		TickAuthoritative(DeltaSeconds);
	}
	
	// Update eyeheight and send visibility updates
	// with PVS, monsters look for other monsters, rather than sending msgs

	if( Role==ROLE_Authority && TickType==LEVELTICK_All )
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		TickPlayerVisibility(DeltaSeconds);
#else
		if( SightCounter < 0.0f )
		{
			if( IsProbing(NAME_EnemyNotVisible) )
			{
				CheckEnemyVisible();
			}
			SightCounter += 0.75f * SightCounterInterval + 0.5f * SightCounterInterval * appSRand();
		}

		SightCounter = SightCounter - DeltaSeconds;
		// for best performance, players show themselves to players and non-players (e.g. monsters),
		// and monsters show themselves to players
		// but monsters don't show themselves to each other
		// also

		if( Pawn && !Pawn->bHidden && !Pawn->bAmbientCreature )
		{
			ShowSelf();
		}
#endif
	}

	if ( Pawn != NULL )
	{
		UpdatePawnRotation();
	}
	return TRUE;
}

#if UE3_RETAIL_NATIVE_LOOKUP
void AController::TickPlayerVisibility(FLOAT DeltaSeconds)
{
	if (SightCounter < 0.f)
	{
		if (IsProbing(NAME_EnemyNotVisible))
		{
			CheckEnemyVisible();
		}
		const FLOAT VisibilityJitter = 0.10f;
		const FLOAT MinimumVisibilityInterval = 0.15f;
		SightCounter += VisibilityJitter * appSRand();
		SightCounter += MinimumVisibilityInterval;
	}
	SightCounter -= DeltaSeconds;
	if (Pawn != NULL && !Pawn->bHidden && !Pawn->bAmbientCreature)
	{
		ShowSelf();
	}
}
#endif
