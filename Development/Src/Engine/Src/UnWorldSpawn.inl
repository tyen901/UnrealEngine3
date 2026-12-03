// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

AActor* UWorld::SpawnActor
(
	UClass*			Class,
	FName			InName,
	const FVector&	Location,
	const FRotator&	Rotation,
	AActor*			Template,
	UBOOL			bNoCollisionFail,
	UBOOL			bRemoteOwned,
	AActor*			Owner,
	APawn*			Instigator,
	UBOOL			bNoFail
#if !UE3_RETAIL_NATIVE_LOOKUP
	, ULevel* OverrideLevel
#endif
)
{
#if !UE3_RETAIL_NATIVE_LOOKUP
#if ENABLE_DETAILED_SPAWNACTOR_STATS
	STAT(const DWORD SpawnActorStatID = GStatManager.FindStatIDForString(*FString::Printf(TEXT("SpawnActor: %s"), *Class->GetName())));
	SCOPE_CYCLE_COUNTER(SpawnActorStatID);
#else
	SCOPE_CYCLE_COUNTER(STAT_SpawnActorTime);
#endif

	check(CurrentLevel);
	check(GIsEditor || (CurrentLevel == PersistentLevel));
	check(GWorld == this || GIsCooking);

#if !CONSOLE
	if (!GIsGame && OverrideLevel != NULL)
	{
		appErrorfDebug(TEXT("SpawnActor failed - OverrideLevel specified outside of game (editor should set CurrentLevel)"));
		debugf(NAME_Warning, TEXT("SpawnActor failed - OverrideLevel specified outside of game (editor should set CurrentLevel)"));
		return NULL;
	}
#endif

#endif

	// It's not safe to call UWorld accessor functions till the world info has been spawned.
	const UBOOL bBegunPlay = HasBegunPlay();

#if UE3_RETAIL_NATIVE_LOOKUP
	if (Class == NULL || (Class->ClassFlags & (CLASS_Deprecated | CLASS_Abstract))
		|| !Class->IsChildOf(AActor::StaticClass()))
	{
		return NULL;
	}
	if (bBegunPlay && (Class->GetDefaultActor()->IsStatic() || Class->GetDefaultActor()->bNoDelete))
	{
		if (!bNoFail)
		{
			return NULL;
		}
	}
	else if (Template != NULL && Template->GetClass() != Class && !bNoFail)
	{
		return NULL;
	}
#else
	// Make sure this class is spawnable.
	if( !Class )
	{
		debugf( NAME_Warning, TEXT("SpawnActor failed because no class was specified") );
		return NULL;
	}
	if( Class->ClassFlags & CLASS_Deprecated )
	{
		debugf( NAME_Warning, TEXT("SpawnActor failed because class %s is deprecated"), *Class->GetName() );
		return NULL;
	}
	if( Class->ClassFlags & CLASS_Abstract )
	{
		debugf( NAME_Warning, TEXT("SpawnActor failed because class %s is abstract"), *Class->GetName() );
		return NULL;
	}
	else if( !Class->IsChildOf(AActor::StaticClass()) )
	{
		debugf( NAME_Warning, TEXT("SpawnActor failed because %s is not an actor class"), *Class->GetName() );
		return NULL;
	}
	else if( bBegunPlay && (Class->GetDefaultActor()->IsStatic() || Class->GetDefaultActor()->bNoDelete) )
	{
		debugf( NAME_Warning, TEXT("SpawnActor failed because class %s has bStatic or bNoDelete"), *Class->GetName() );
		if ( !bNoFail )
			return NULL;
	}
	else if (Template != NULL && Template->GetClass() != Class)
	{
		debugf(NAME_Warning, TEXT("SpawnActor failed because template class (%s) does not match spawn class (%s)"), *Template->GetClass()->GetName(), *Class->GetName());
		if (!bNoFail)
		{
			return NULL;
		}
	}

#if !FINAL_RELEASE
	// Check to see if this move is illegal during this tick group
	if (InTick && TickGroup == TG_DuringAsyncWork && Class->GetDefaultActor()->bBlockActors)
	{
		debugf(NAME_Error,TEXT("Can't spawn collidable actor (%s) during async work!"),*Class->GetName());
	}
#endif

#endif

	// Use class's default actor as a template.
	if( !Template )
	{
		Template = Class->GetDefaultActor();
	}
#if !UE3_RETAIL_NATIVE_LOOKUP
	check(Template!=NULL);
#endif

	FVector NewLocation = Location;
	// Make sure actor will fit at desired location, and adjust location if necessary.
	if( (Template->bCollideWorld || (Template->bCollideWhenPlacing && (GetNetMode() != NM_Client))) && !bNoCollisionFail )
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		if (!FindSpot(Template->GetCylinderExtent(), NewLocation, Template->bCollideComplex))
		{
#else
		if (!FindSpot(Template->GetCylinderExtent(), NewLocation, Template->bCollideComplex, Template))
		{
			debugf( NAME_DevSpawn, TEXT("SpawnActor failed because of collision at the spawn location [%s] for [%s]"), *NewLocation.ToString(), *Class->GetName() );
#endif
			return NULL;
		}
	}

#if UE3_RETAIL_NATIVE_LOOKUP
	ULevel* LevelToSpawnIn = Owner != NULL ? static_cast<ULevel*>(Owner->GetOuter()) : CurrentLevel;
#else
	ULevel* LevelToSpawnIn = OverrideLevel;
	if (LevelToSpawnIn == NULL)
	{
	// Spawn in the same level as the owner if we have one. @warning: this relies on the outer of an actor being the level.
		LevelToSpawnIn = (Owner != NULL) ? CastChecked<ULevel>(Owner->GetOuter()) : CurrentLevel;
	}
#endif
	AActor* Actor = ConstructObject<AActor>( Class, LevelToSpawnIn, InName, RF_Transactional, Template );
#if !UE3_RETAIL_NATIVE_LOOKUP
	check(Actor);
#endif
	if ( GUndo )
	{
		GWorld->ModifyLevel( LevelToSpawnIn );
	}
	LevelToSpawnIn->Actors.AddItem( Actor );
#if !UE3_RETAIL_NATIVE_LOOKUP
	if (Actor->WantsTick())
	{
		LevelToSpawnIn->TickableActors.AddItem(Actor);
	}

#if PERF_SHOW_MULTI_PAWN_SPAWN_FRAMES
	if(Actor->GetAPawn())
	{
		FString PawnName = FString::Printf(TEXT("%d: %s"), ThisFramePawnSpawns.Num(), *Actor->GetPathName());
		ThisFramePawnSpawns.AddItem(PawnName);
	}
#endif

#if defined(PERF_DEBUG_CHECKCOLLISIONCOMPONENTS) || LOOKING_FOR_PERF_ISSUES
	INT numcollisioncomponents = 0;
	for(INT ComponentIndex = 0;ComponentIndex < Actor->Components.Num();ComponentIndex++)
	{
		UActorComponent* ActorComponent = Actor->Components(ComponentIndex);
		if( ActorComponent )
		{
			UPrimitiveComponent *C = Cast<UPrimitiveComponent>( ActorComponent );
			if ( C && C->ShouldCollide() )
			{
				numcollisioncomponents++;
			}
		}

		// most pawns are going to have a CylinderComponent (Unreal Physics) and then they are also
		// going to have a SkeletalMeshComponent (per body hit detection).  So we really care about
		// cases of 3 or more  components with collision.  If we are still lots of spam then we will
		// want to increase the num we are looking for
		if ( numcollisioncomponents > 2 )
		{
			debugf( NAME_PerfWarning, TEXT("Actor(%s) has more 3 or more components which collide: "), *Actor->GetName());

			for(INT ComponentIndex = 0;ComponentIndex < Actor->Components.Num();ComponentIndex++)
			{
				if(Actor->Components(ComponentIndex))
				{
					UPrimitiveComponent* C = Cast<UPrimitiveComponent>(Actor->Components(ComponentIndex));
					if ( C && C->ShouldCollide() )
					{
						UStaticMeshComponent* SM = Cast<UStaticMeshComponent>(C);
						USkeletalMeshComponent* SK = Cast<USkeletalMeshComponent>(C);
						if( SM != NULL )
						{
							debugf( NAME_PerfWarning, TEXT("    -StaticMesh with collision:  %s"), *SM->StaticMesh->GetName() );
						}
						else if( SK != NULL )
						{
							debugf( NAME_PerfWarning, TEXT("    -SkeletalMesh with collision:  %s"), *SK->SkeletalMesh->GetName() );
						}
						else
						{
							debugf( NAME_PerfWarning, TEXT("    -component with collision:  %s"), *C->GetName() );
						}
					}
				}
			}
		}
	}

	if( Actor->bCollideActors && !Actor->IsA(AProjectile::StaticClass()) && !Actor->IsA(ADroppedPickup::StaticClass()) && !Actor->IsA(APawn::StaticClass()) && !Actor->IsA(AFracturedStaticMeshPart::StaticClass()) )
	{
		debugf( NAME_PerfWarning, TEXT("Spawned: %s (%s)  it has bCollideActors set"),*Actor->GetFullName(),*Actor->GetDetailedInfo());
	}
#endif

	// Detect if the actor's collision component is not in the components array, which is invalid.
	if(Actor->CollisionComponent && Actor->Components.FindItemIndex(Actor->CollisionComponent) == INDEX_NONE)
	{
		if ( bBegunPlay )
		{
			appErrorf(TEXT("Spawned actor %s with a collision component %s that is not in the Components array."),*Actor->GetFullName(),*Actor->CollisionComponent->GetFullName());
		}
		else
		{
			debugf( NAME_Warning, TEXT("Spawned actor %s with a collision component %s that is not in the Components array."),*Actor->GetFullName(),*Actor->CollisionComponent->GetFullName() );
		}
	}

#endif

	// Set base actor properties.
	if (Actor->Tag == NAME_None)
	{
		Actor->Tag = Class->GetFName();
	}
	Actor->bTicked		= !Ticked;
	Actor->CreationTime = GetTimeSeconds();
	Actor->WorldInfo	= GetWorldInfo();

	// Set network role.
#if !UE3_RETAIL_NATIVE_LOOKUP
	check(Actor->Role==ROLE_Authority);
#endif
	if( bRemoteOwned )
	{
		Exchange( Actor->Role, Actor->RemoteRole );
	}

	// Set the actor's location and rotation.
	Actor->Location = NewLocation;
	Actor->Rotation = Rotation;

	// Initialize the actor's components.
	Actor->ConditionalForceUpdateComponents(FALSE,FALSE);

	// init actor's physics volume
	Actor->PhysicsVolume = GetWorldInfo()->PhysicsVolume;

	// Set owner.
	Actor->SetOwner( Owner );

	// Set instigator
	Actor->Instigator = Instigator;

	// Initialise physics if we are in the game.
	if (bBegunPlay)
	{
		Actor->InitRBPhys();
	}

	// Send messages.
	if ( !GIsCooking )
	{
		Actor->InitExecution();
		Actor->Spawned();
	}
	if(bBegunPlay)
	{
		Actor->PreBeginPlay();

		if( Actor->bDeleteMe && !bNoFail )
		{
			return NULL;
		}

		for(INT ComponentIndex = 0;ComponentIndex < Actor->Components.Num();ComponentIndex++)
		{
			if(Actor->Components(ComponentIndex))
			{
				Actor->Components(ComponentIndex)->ConditionalBeginPlay();
			}
		}
	}

	// Check for encroachment.
	if( !bNoCollisionFail )
	{
		if( CheckEncroachment( Actor, Actor->Location, Actor->Rotation, 1 ) )
		{
#if !UE3_RETAIL_NATIVE_LOOKUP
			debugf(NAME_DevSpawn, TEXT("SpawnActor destroyed [%s] after spawning because it was encroaching on another Actor"), *Actor->GetName());
#endif
			DestroyActor( Actor );
			return NULL;
		}
	}
	else if ( Actor->bCollideActors )
	{
		Actor->FindTouchingActors();

		if( Actor->bDeleteMe && !bNoFail )
		{
			return NULL;
		}
	}

	if(bBegunPlay)
	{
		Actor->PostBeginPlay();

		if( Actor->bDeleteMe && !bNoFail )
		{
			return NULL;
		}
	}

	// Success: Return the actor.
	if( InTick )
	{
		NewlySpawned.AddItem( Actor );
	}

	if ( !bBegunPlay )
	{
		// Set bDeleteMe to true so that when the initial undo record is made,
		// the actor will be treated as destroyed, in that undo an add will
		// actually work
		Actor->bDeleteMe = 1;
		Actor->Modify( FALSE );
		Actor->bDeleteMe = 0;
	}
#if !UE3_RETAIL_NATIVE_LOOKUP
#if WITH_FACEFX
	else
	{
		APawn* ActorPawn = Cast<APawn>(Actor);
		ASkeletalMeshActor *ActorSkelMesh = Cast<ASkeletalMeshActor>(Actor);
		if(ActorPawn || ActorSkelMesh)
		{
			GWorld->MountPersistentFaceFXAnimSetOnActor(Actor);
		}
	}
#endif	//#if WITH_FACEFX

	// Notify the texture streaming manager about the new actor.
	GStreamingManager->NotifyActorSpawned( Actor );

#endif

	return Actor;
}
