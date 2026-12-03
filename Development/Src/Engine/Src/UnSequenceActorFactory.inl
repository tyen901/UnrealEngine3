IMPLEMENT_CLASS(USeqAct_ActorFactory);
IMPLEMENT_CLASS(USeqAct_ActorFactoryEx);

#if !UE3_RETAIL_NATIVE_LOOKUP
void USeqAct_ActorFactory::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	// Reject factories that can't be used in-game because they refer to unspawnable types.
	if ( Factory && Factory->NewActorClass )
	{
		if ( Factory->NewActorClass == Factory->GetClass()->GetDefaultObject<UActorFactory>()->NewActorClass &&
			Factory->NewActorClass->GetDefaultActor()->bNoDelete &&
			(Factory->GameplayActorClass == NULL || Factory->GameplayActorClass->GetDefaultActor()->bNoDelete) )
		{
			appMsgf( AMT_OK, *FString::Printf(LocalizeSecure(LocalizeUnrealEd("ActorFactoryNotForUseByKismetF"),*Factory->GetClass()->GetName())) );
			Factory = NULL;
		}
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}

#endif

/**
 * Resets all transient properties for spawning.
 * 
 * SeqAct_ActorFactory doesn't have any Actor Handle functions, 
 * and does not have any initialization to do in InitializeLinkedVariableValues(), 
 * so it is not be necessary to call Super::Activated()
 */
void USeqAct_ActorFactory::Activated()
{
#if !UE3_RETAIL_NATIVE_LOOKUP
	USequenceOp::Activated();
#endif

	if (InputLinks(0).bHasImpulse &&
		Factory != NULL)
	{
		bIsSpawning = TRUE;
		// reset all our transient properties
		RemainingDelay = 0.f;
		SpawnedCount = 0;
	}
	else
	{
		CheckToggle();
	}
}

/**
 * Checks if the delay has been met, and creates a new
 * actor, choosing a spawn Point and passing the values
 * to the selected factory.  Once an actor is created then
 * all Object variables Linked as "Spawned" are set to the
 * new actor, and the output Links are activated.  The op
 * terminates once SpawnCount has been exceeded.
 * 
 * @param		DeltaTime		time since last tick
 * @return						true to indicate that all
 * 								actors have been created
 */
UBOOL USeqAct_ActorFactory::UpdateOp(FLOAT DeltaTime)
{
	CheckToggle();
	if (bEnabled && bIsSpawning)
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		if (Factory != NULL && SpawnPoints.Num() > 0)
#else
		if ((Factory != NULL) && ((SpawnPoints.Num() > 0) || (SpawnLocations.Num() > 0)))
#endif
		{
			// if the delay has been exceeded
			if (RemainingDelay <= 0.f)
			{
#if !UE3_RETAIL_NATIVE_LOOKUP
				if (SpawnPoints.Num() > 0)
#endif
				{
					// process point selection if necessary
					if (SpawnPoints.Num() > 1)
					{
						switch (PointSelection)
						{
						case PS_Random:
							// randomize the list of points
							for (INT Idx = 0; Idx < SpawnPoints.Num(); Idx++)
							{
								INT NewIdx = Idx + (appRand()%(SpawnPoints.Num()-Idx));
								SpawnPoints.SwapItems(NewIdx,Idx);
							}
							LastSpawnIdx = -1;
							break;
						case PS_Normal:
							break;
						case PS_Reverse:
							// reverse the list
							for (INT Idx = 0; Idx < SpawnPoints.Num()/2; Idx++)
							{
								SpawnPoints.SwapItems(Idx,SpawnPoints.Num()-1-Idx);
							}
							break;
						default:
							break;
						}
					}
					AActor *NewSpawn = NULL;
					INT SpawnIdx = LastSpawnIdx;
					for (INT Count = 0; Count < SpawnPoints.Num() && NewSpawn == NULL; Count++)
					{
						if (++SpawnIdx >= SpawnPoints.Num())
						{
							SpawnIdx = 0;
						}
						AActor *Point = SpawnPoints(SpawnIdx);
						if( Point )
						{
							// attempt to create the new actor
#if !UE3_RETAIL_NATIVE_LOOKUP
							CurrentSpawnIdx = SpawnIdx;
#endif
							NewSpawn = Factory->CreateActor(&Point->Location, &Point->Rotation, this);
							// if we created the actor
							if (NewSpawn != NULL)
							{
								NewSpawn->bKillDuringLevelTransition = TRUE;
								NewSpawn->eventSpawnedByKismet();
#if !UE3_RETAIL_NATIVE_LOOKUP
								KISMET_LOG(TEXT("Spawned %s at %s"),*NewSpawn->GetName(),*Point->GetName());
#endif
								// increment the spawned count
								SpawnedCount++;
								Spawned(NewSpawn);
								LastSpawnIdx = SpawnIdx;
							}
#if !UE3_RETAIL_NATIVE_LOOKUP
							else
							{
								KISMET_WARN(TEXT("Failed to spawn at %s using factory %s"),*Point->GetName(),*Factory->GetName());
							}
#endif
						}
					}
				}
#if !UE3_RETAIL_NATIVE_LOOKUP
				else
				{
					// We assume if there are Orientations, they will match the number of locations (for now, at least)
					UBOOL bOrientationMatchesLocation = (SpawnOrientations.Num() == SpawnLocations.Num());
					// process point selection if necessary
					if (SpawnLocations.Num() > 1)
					{
						switch (PointSelection)
						{
						case PS_Random:
							// randomize the list of points
							for (INT Idx = 0; Idx < SpawnLocations.Num(); Idx++)
							{
								INT NewIdx = Idx + (appRand()%(SpawnLocations.Num()-Idx));
								SpawnLocations.SwapItems(NewIdx,Idx);
								if (bOrientationMatchesLocation)
								{
									SpawnOrientations.SwapItems(NewIdx,Idx);
								}
							}
							LastSpawnIdx = -1;
							break;
						case PS_Normal:
							break;
						case PS_Reverse:
							// reverse the list
							for (INT Idx = 0; Idx < SpawnLocations.Num()/2; Idx++)
							{
								SpawnLocations.SwapItems(Idx,SpawnLocations.Num()-1-Idx);
								if (bOrientationMatchesLocation)
								{
									SpawnOrientations.SwapItems(Idx,SpawnLocations.Num()-1-Idx);
								}
							}
							break;
						default:
							break;
						}
					}
					AActor *NewSpawn = NULL;
					INT SpawnIdx = LastSpawnIdx;
					for (INT Count = 0; Count < SpawnLocations.Num() && NewSpawn == NULL; Count++)
					{
						if (++SpawnIdx >= SpawnLocations.Num())
						{
							SpawnIdx = 0;
						}
						FVector* Point = &(SpawnLocations(SpawnIdx));
						FRotator Rotator(0,0,0);
						
						if (SpawnOrientations.Num() > 0)
						{
							if (bOrientationMatchesLocation)
							{
								Rotator = SpawnOrientations(SpawnIdx).Rotation();
							}
							else
							{
								// Just use the first (possibly only) entry...
								Rotator = SpawnOrientations(0).Rotation();
							}
						}
						if (Point)
						{
							// attempt to create the new actor
							CurrentSpawnIdx = SpawnIdx;
							NewSpawn = Factory->CreateActor(Point,&Rotator, this);
							// if we created the actor
							if (NewSpawn != NULL)
							{
								NewSpawn->bKillDuringLevelTransition = TRUE;
								NewSpawn->eventSpawnedByKismet();
								KISMET_LOG(TEXT("Spawned %s at %s"),*NewSpawn->GetName(),*(Point->ToString()));
								// increment the spawned count
								SpawnedCount++;
								Spawned(NewSpawn);
								LastSpawnIdx = SpawnIdx;
							}
							else
							{
								KISMET_WARN(TEXT("Failed to spawn at %s using factory %s"),*(Point->ToString()),*Factory->GetName());
							}
						}
					}
				}
#endif
				// set a new delay
				RemainingDelay = SpawnDelay;
			}
			else
			{
				// reduce the delay
				RemainingDelay -= DeltaTime;
			}
			// if we've spawned the limit return true to finish the op
			return (SpawnedCount >= SpawnCount);
		}
		else
		{
#if !UE3_RETAIL_NATIVE_LOOKUP
			// abort the spawn process
			if (Factory == NULL)
			{
				KISMET_WARN(TEXT("Actor factory action %s has an invalid factory!"),*GetFullName());
			}
			if (SpawnPoints.Num() == 0)
			{
				KISMET_WARN(TEXT("Actor factory action %s has no spawn points!"),*GetFullName());
			}
#endif
			return TRUE;
		}
	}
	else
	{
		// finish the action, no need to spawn anything
		return TRUE;
	}
}

void USeqAct_ActorFactory::Spawned(UObject *NewSpawn)
{
	// assign to any Linked variables
	TArray<UObject**> ObjVars;
	GetObjectVars(ObjVars,TEXT("Spawned"));
	for (INT Idx = 0; Idx < ObjVars.Num(); Idx++)
	{
		*(ObjVars(Idx)) = NewSpawn;
	}
	// activate the spawned output
	OutputLinks(0).bHasImpulse = TRUE;
}

void USeqAct_ActorFactory::DeActivated()
{
	// do nothing, since outputs have already been activated
	bIsSpawning = FALSE;
}

void USeqAct_ActorFactoryEx::UpdateDynamicLinks()
{
#if !UE3_RETAIL_NATIVE_LOOKUP
	Super::UpdateDynamicLinks();
#endif
	INT OutputLinksDelta = OutputLinks.Num() - (SpawnCount + 2);
	if (OutputLinksDelta > 0)
	{
		// remove the extras
		OutputLinks.Remove(OutputLinks.Num()-OutputLinksDelta,OutputLinksDelta); 
	}
	else
	if (OutputLinksDelta < 0)
	{
		// add new entries
		OutputLinks.AddZeroed(Abs(OutputLinksDelta));
		// save room for the finished/aborted links
		for (INT Idx = 2; Idx < SpawnCount + 2; Idx++)
		{
			OutputLinks(Idx).LinkDesc = FString::Printf(TEXT("Spawned %d"),Idx-2+1);
		}
	}

	// sync up variable links
	TArray<INT> ValidLinkIndices;
	for (INT Idx = 0; Idx < SpawnCount; Idx++)
	{
		FString LinkDesc = FString::Printf(TEXT("Spawned %d"),Idx+1);
		UBOOL bFoundLink = FALSE;
		for (INT VarIdx = 0; VarIdx < VariableLinks.Num() && !bFoundLink; VarIdx++)
		{
			if (VariableLinks(VarIdx).LinkDesc == LinkDesc)
			{
				ValidLinkIndices.AddItem(VarIdx);
				bFoundLink = TRUE;
			}
		}
		if (!bFoundLink)
		{
			// add a new entry
			INT VarIdx = VariableLinks.AddZeroed();
			VariableLinks(VarIdx).LinkDesc = LinkDesc;
			VariableLinks(VarIdx).ExpectedType = USeqVar_Object::StaticClass();
			VariableLinks(VarIdx).MinVars = 0;
			VariableLinks(VarIdx).MaxVars = 255;
			VariableLinks(VarIdx).bWriteable = TRUE;
			ValidLinkIndices.AddItem(VarIdx);
		}
	}
	// cull out dead links
	for (INT VarIdx = 0; VarIdx < VariableLinks.Num(); VarIdx++)
	{
		if (VariableLinks(VarIdx).PropertyName == NAME_None &&
			!ValidLinkIndices.ContainsItem(VarIdx))
		{
			VariableLinks.Remove(VarIdx--,1);
		}
	}
}

void USeqAct_ActorFactoryEx::Spawned(UObject *NewSpawn)
{
	INT SpawnIdx = SpawnedCount;
	// write out the appropriate variable
	FString LinkDesc = FString::Printf(TEXT("Spawned %d"),SpawnIdx);
	TArray<UObject**> ObjVars;
	GetObjectVars(ObjVars,*LinkDesc);
	for (INT Idx = 0; Idx < ObjVars.Num(); Idx++)
	{
		*(ObjVars(Idx)) = NewSpawn;
	}
	// activate the proper outputs
	OutputLinks(0).ActivateOutputLink();
	for (INT Idx = 0; Idx < OutputLinks.Num(); Idx++)
	{
		if (OutputLinks(Idx).LinkDesc == LinkDesc)
		{
			OutputLinks(Idx).ActivateOutputLink();
			break;
		}
	}
}
