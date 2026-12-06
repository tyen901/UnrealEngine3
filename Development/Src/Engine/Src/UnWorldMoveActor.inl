//
// Tries to move the actor by a movement vector.  If no collision occurs, this function
// just does a Location+=Move.
//
// Assumes that the actor's Location is valid and that the actor
// does fit in its current Location. Assumes that the level's
// Dynamics member is locked, which will always be the case during
// a call to UWorld::Tick; if not locked, no actor-actor collision
// checking is performed.
//
// If bCollideWorld, checks collision with the world.
//
// For every actor-actor collision pair:
//
// If both have bCollideActors and bBlocksActors, performs collision
//    rebound, and dispatches Touch messages to touched-and-rebounded
//    actors.
//
// If both have bCollideActors but either one doesn't have bBlocksActors,
//    checks collision with other actors (but lets this actor
//    interpenetrate), and dispatches Touch and UnTouch messages.
//
// Returns 1 if some movement occured, 0 if no movement occured.
//
// Updates actor's Zone and PhysicsVolume.
//

UBOOL UWorld::MoveActor
(
	AActor*			Actor,
	const FVector&	Delta,
	const FRotator&	NewRotation,
	DWORD			MoveFlags,
	FCheckResult&	Hit
)
{
	SCOPE_CYCLE_COUNTER(STAT_MoveActorTime);

	check(Actor!=NULL);

#if !FINAL_RELEASE && PERF_MOVEACTOR_STATS
	FScopedMoveActorTimer MoveTimer(Actor, Delta);
#endif // !FINAL_RELEASE && PERF_MOVEACTOR_STATS

#if defined(PERF_SHOW_MOVEACTOR_TAKING_LONG_TIME) || LOOKING_FOR_PERF_ISSUES
	DWORD MoveActorTakingLongTime=0;
	CLOCK_CYCLES(MoveActorTakingLongTime);
#endif

	if ( Actor->bDeleteMe )
	{
		//debugf(TEXT("%s deleted move physics %d"),*Actor->GetName(),Actor->Physics);
		return FALSE;
	}
	if( (Actor->IsStatic() || !Actor->bMovable) && HasBegunPlay() )
		return FALSE;

	// Init CheckResult
	Hit.Actor = NULL;
	Hit.Time  = 1.f;

#if !FINAL_RELEASE
	// Check to see if this move is illegal during this tick group
	if (InTick && TickGroup == TG_DuringAsyncWork && Actor->bBlockActors)
	{
		debugf(NAME_Error,TEXT("Can't move collidable actor (%s) during async work!"),*Actor->GetName());
	}
#endif

	// Set up.
	FLOAT DeltaSize;
	FVector DeltaDir;
	if( Delta.IsZero() )
	{
		// Skip if no vector or rotation.
		if( NewRotation==Actor->Rotation && !Actor->bAlwaysEncroachCheck )
		{
			return TRUE;
		}
		DeltaSize = 0.f;
		DeltaDir = Delta;
	}
	else
	{
		DeltaSize = Delta.Size();
		DeltaDir = Delta/DeltaSize;
	}

	const UBOOL bNoFail = MoveFlags & MOVE_NoFail;
	const UBOOL bIgnoreBases = MoveFlags & MOVE_IgnoreBases;

	FMemMark Mark(GMainThreadMemStack);
	INT     MaybeTouched   = 0;
	FCheckResult* FirstHit = NULL;
	FVector FinalDelta = Delta;
	FRotator const OldRotation = Actor->Rotation;
	FVector const OldLocation = Actor->Location;
	DWORD TraceFlags = 0;

	if ( Actor->IsEncroacher() )
	{
		if( Actor->bNoEncroachCheck || !Actor->bCollideActors || bNoFail )
		{
			// Update the location.
			Actor->Location += FinalDelta;
			Actor->Rotation = NewRotation;

			// Update any collision components.  If we are in the Tick phase, only upgrade components with collision.
			// This is done before moving attached actors so they can test for encroachment based on the correct mover position.
			// It is done before touch so that components are correctly up-to-date when we call Touch events. Things like
			// Kismet's touch event do an IsOverlapping - which requires the component to be in the right location.
			// This will not fix all problems with components being out of date though - for example, attachments of an Actor are not
			// updated at this point.
			Actor->ForceUpdateComponents( GWorld->InTick );
		}
		else
		{
#if !FINAL_RELEASE && PERF_MOVEACTOR_STATS
			MoveTimer.bDidEncroachCheck = TRUE;
#endif // !FINAL_RELEASE && PERF_MOVEACTOR_STATS
			if( CheckEncroachment( Actor, Actor->Location + FinalDelta, NewRotation, 1 ) )
			{
				// Abort if encroachment declined.
				Mark.Pop();
				return FALSE;
			}
		}
		// if checkencroachment() doesn't fail, collision components will have been updated
	}
	else
	{
#if !UE3_RETAIL_TD
		const UBOOL bSkipMove = bIgnoreBases && Actor->bHardAttach && Actor->Base && Actor->bSkipAttachedMoves && !Actor->bBlockActors;
#endif
		if(
#if !UE3_RETAIL_TD
			!bSkipMove &&
#endif
			(Actor->bCollideActors || Actor->bCollideWorld) &&
			Actor->CollisionComponent &&
			(DeltaSize != 0.f) )
		{
			// Check collision along the line.
			if( MoveFlags & MOVE_TraceHitMaterial )
			{
				TraceFlags |= TRACE_Material;
			}

#if !UE3_RETAIL_TD
			if( MoveFlags & MOVE_SingleBlocking )
			{
				TraceFlags |= TRACE_SingleResult | TRACE_Blocking;
			}
#endif

			if( Actor->bCollideActors )
			{
				TraceFlags |= TRACE_Pawns | TRACE_Others | TRACE_Volumes;
			}

			if( Actor->bCollideWorld )
			{
				TraceFlags |= TRACE_World;
			}

			if( Actor->bCollideComplex )
			{
				TraceFlags |= TRACE_ComplexCollision;
			}

#if !UE3_RETAIL_TD
			if( Actor->bMoveIgnoresDestruction )
			{
				TraceFlags |= TRACE_MoveIgnoresDestruction;
			}
#endif

#if UE3_RETAIL_TD
			const UPrimitiveComponent* Collision = Actor->CollisionComponent;
			const FVector ColCenter = Collision->IsValidComponent() ? Collision->Bounds.Origin : Actor->Location;
			const FVector SweepExtent = Actor->GetCylinderExtent();
#else
			FVector ColCenter;

			if( Actor->CollisionComponent->IsValidComponent() )
			{
				if( !Actor->CollisionComponent->IsAttached() )
				{
					if(Actor->Base && Actor->AllComponents.FindItemIndex(Actor->CollisionComponent) == INDEX_NONE)
					{
						// This case means there was a weird cross-level attachment between two actors
						// and one is in the process of being unloaded so the collision component has been
						// detached, but not cleaned up.
						warnf(TEXT("%s is attached to %s which is in another level.  Using actor's location as collision center."), *Actor->GetName(), *Actor->Base->GetName());

						ColCenter = Actor->Location;
					}
					else
					{
					appErrorf(TEXT("%s collisioncomponent %s not initialized deleteme %d"),*Actor->GetName(), *Actor->CollisionComponent->GetName(), Actor->bDeleteMe);
				}
				}
				else
				{
				ColCenter = Actor->CollisionComponent->Bounds.Origin;
			}
			}
			else
			{
				ColCenter = Actor->Location;
			}
			const FVector SweepExtent = Actor->GetCylinderExtent() * FVector(1.001f, 1.001f, 1.0f);
#endif

#if !FINAL_RELEASE && PERF_MOVEACTOR_STATS
			MoveTimer.bDidLineCheck = TRUE;
#endif // !FINAL_RELEASE && PERF_MOVEACTOR_STATS

			FirstHit = MultiLineCheck
			(
				GMainThreadMemStack,
				ColCenter + Delta,
				ColCenter,
				SweepExtent,
				TraceFlags,
				Actor
			);

			// Handle first blocking actor.
			if( Actor->bCollideWorld || Actor->bBlockActors )
			{
				Hit = FCheckResult(1.f);
				for( FCheckResult* Test=FirstHit; Test; Test=Test->GetNext() )
				{
					if( (!bIgnoreBases || !Actor->IsBasedOn(Test->Actor)) && !Test->Actor->IsBasedOn(Actor) )
					{
						MaybeTouched = 1;
						if( Actor->IsBlockedBy(Test->Actor,Test->Component) )
						{
							Hit = *Test;
							break;
						}
					}
				}
#if UE3_RETAIL_TD
				if (Hit.bStartPenetrating && Actor->GetPlayerPawn())
				{
					constexpr FLOAT PenetrationUpBias = 2.0f;
					FVector Recovery = Hit.Normal + FVector(0.0f, 0.0f, PenetrationUpBias);
					Recovery.Normalize();
					Actor->SetLocation(Actor->Location + Recovery);
				}
#endif
				FinalDelta = Delta * Hit.Time;
			}
		}

		// Update the location.
		Actor->Location += FinalDelta;
		Actor->Rotation = NewRotation;

		// Update any collision components.  If we are in the Tick phase (and not in the final component update phase), only upgrade components with collision.
		// This is done before moving attached actors so they can test for encroachment based on the correct mover position.
		// It is done before touch so that components are correctly up-to-date when we call Touch events. Things like
		// Kismet's touch event do an IsOverlapping - which requires the component to be in the right location.
		// This will not fix all problems with components being out of date though - for example, attachments of an Actor are not
		// updated at this point.
		Actor->ForceUpdateComponents( GWorld->InTick && !GWorld->bPostTickComponentUpdate );
	}

	// Move the based actors (after encroachment checking).
	if( Actor->Attached.Num() > 0 )
	{
		// Move base.
		FRotator ReducedRotation(0,0,0);

		const UBOOL bRotationChanged = (OldRotation != Actor->Rotation);
		if( bRotationChanged )
		{
			ReducedRotation = FRotator( ReduceAngle(Actor->Rotation.Pitch)	- ReduceAngle(OldRotation.Pitch),
										ReduceAngle(Actor->Rotation.Yaw)	- ReduceAngle(OldRotation.Yaw)	,
										ReduceAngle(Actor->Rotation.Roll)	- ReduceAngle(OldRotation.Roll) );
		}

		// Calculate new transform matrix of base actor (ignoring scale).
		const FRotationTranslationMatrix OldLocalToWorld(OldRotation, OldLocation);
		const FRotationTranslationMatrix NewLocalToWorld(NewRotation, Actor->Location);

		FSavedPosition* SavedPositions = NULL;

		for( INT i=0; i<Actor->Attached.Num(); i++ )
		{
			// For non-skeletal based actors. Skeletal-based actors are handled inside USkeletalMeshComponent::UpdateTransform
			AActor* Other = Actor->Attached(i);
			if ( Other && !Other->BaseSkelComponent )
			{
				SavedPositions = new(GMainThreadMemStack) FSavedPosition(Other, Other->Location, Other->Rotation, SavedPositions);

				FVector   RotMotion( 0, 0, 0 );
				FCheckResult OtherHit(1.f);
				UBOOL bMoveFailed = FALSE;
				if( Other->Physics == PHYS_Interpolating || (Other->bHardAttach && !Other->bBlockActors) )
				{
					FRotationTranslationMatrix HardRelMatrix(Other->RelativeRotation, Other->RelativeLocation);
					const FMatrix NewWorldTM = HardRelMatrix * NewLocalToWorld;
					const FVector NewWorldPos = NewWorldTM.GetOrigin();
					const FRotator NewWorldRot = Other->bIgnoreBaseRotation ? Other->Rotation : NewWorldTM.Rotator();
					MoveActor( Other, NewWorldPos - Other->Location, NewWorldRot, MOVE_IgnoreBases, OtherHit );
					bMoveFailed = (OtherHit.Time < 1.f) || (NewWorldRot != Other->Rotation);
				}
				else if ( Other->bIgnoreBaseRotation )
				{
					// move attached actor, ignoring effects of any changes in its base's rotation.
					MoveActor( Other, FinalDelta, Other->Rotation, MOVE_IgnoreBases, OtherHit );
				}
				else
				{
					FRotator finalRotation = Other->Rotation + ReducedRotation;

#if UE3_RETAIL_TD
					if (bRotationChanged)
					{
						Other->UpdateBasedRotation(finalRotation, ReducedRotation);
					}
#else
					UBOOL bFastAttachedMove = FALSE;

					// Pawns have special rules dictating their rotations, so we have to respect them even when based.
					APawn* OtherPawn = Cast<APawn>(Other);
					if( OtherPawn )
					{
						bFastAttachedMove = OtherPawn->bFastAttachedMove;

						FRotator PawnOldRotation = OtherPawn->Rotation;
						OtherPawn->eventUpdatePawnRotation(finalRotation);
						finalRotation = OtherPawn->Rotation;

						if( bRotationChanged )
						{
							FRotator PawnReducedRotation = 	FRotator(	ReduceAngle(finalRotation.Pitch)- ReduceAngle(PawnOldRotation.Pitch),
																		ReduceAngle(finalRotation.Yaw)	- ReduceAngle(PawnOldRotation.Yaw)	,
																		ReduceAngle(finalRotation.Roll)	- ReduceAngle(PawnOldRotation.Roll) );
							Other->UpdateBasedRotation(finalRotation, PawnReducedRotation);
						}
					}
					else
					{
						if( bRotationChanged )
						{
							Other->UpdateBasedRotation(finalRotation, ReducedRotation);
						}
					}

#endif
					if( bRotationChanged )
					{
						// Handle rotation-induced motion.
						FVector const LocalPos = OldLocalToWorld.InverseTransformFVector(Other->Location);
						FVector const NewWorldPos = NewLocalToWorld.TransformFVector(LocalPos);

						// move attached actor
#if !UE3_RETAIL_TD
						if (bFastAttachedMove)
						{
							// we're trusting no other obstacle can prevent the move here
							FarMoveActor( Other, NewWorldPos, FALSE, TRUE, TRUE );
							Other->SetRotation(finalRotation);
						}
						else
#endif
						{
							FVector const Delta = NewWorldPos - Other->Location;
							MoveActor( Other, Delta, finalRotation, MOVE_IgnoreBases, OtherHit );
					}
					}
					else
					{
					// move attached actor
#if !UE3_RETAIL_TD
						if (bFastAttachedMove)
						{
							// we're trusting no other obstacle can prevent the move here
							FarMoveActor( Other, Other->Location + FinalDelta, FALSE, TRUE, TRUE );
							Other->SetRotation(finalRotation);
						}
						else
#endif
						{
							MoveActor( Other, FinalDelta, finalRotation, MOVE_IgnoreBases, OtherHit );
						}
					}
				}

				if( !bNoFail && !bMoveFailed &&
					// If neither actor should check for encroachment, skip overlapping test
				   ((!Actor->bNoEncroachCheck || !Other->bNoEncroachCheck ) &&
					 Other->IsBlockedBy( Actor, Actor->CollisionComponent )) )
				{
					// check if encroached
					// IsOverlapping() returns false for based actors, so temporarily clear the base.
					const UBOOL bStillBased = (Other->Base == Actor);
					if ( bStillBased )
						Other->Base = NULL;
					FCheckResult OverlapHit(1.0f);
					UBOOL bStillEncroaching = Other->IsOverlapping(Actor, &OverlapHit);
					if ( bStillBased )
						Other->Base = Actor;
					if (bStillEncroaching)
					{
						bStillEncroaching = !Other->ResolveAttachedMoveEncroachment(Actor, OverlapHit);
					}

					// if encroachment declined, move back to old location
					if ( bStillEncroaching && Actor->eventEncroachingOn(Other) )
					{
						bMoveFailed = TRUE;
					}
				}
				if ( bMoveFailed )
				{
					Actor->Location -= FinalDelta;
					Actor->Rotation = OldRotation;
					Actor->ForceUpdateComponents( GWorld->InTick );
					for( FSavedPosition* Pos = SavedPositions; Pos!=NULL; Pos=Pos->GetNext() )
					{
						if ( Pos->Actor && !Pos->Actor->bDeleteMe )
						{
							MoveActor( Pos->Actor, Pos->OldLocation - Pos->Actor->Location, Pos->OldRotation, MOVE_IgnoreBases, OtherHit );
							if (bRotationChanged)
							{
								Pos->Actor->ReverseBasedRotation();
							}
						}
					}
					Mark.Pop();
					return FALSE;
				}
			}
		}
	}

	// update relative location of this actor
	if( Actor->Base && !Actor->bHardAttach && Actor->Physics != PHYS_Interpolating && !Actor->BaseSkelComponent )
	{
		Actor->RelativeLocation = Actor->Location - Actor->Base->Location;

		if( !Actor->Base->bWorldGeometry && (OldRotation != Actor->Rotation) )
		{
			Actor->UpdateRelativeRotation();
		}
	}

	// Handle bump and touch notifications.
	if( Hit.Actor )
	{
		// Notification that Actor has bumped against the level.
		if( Hit.Actor->bWorldGeometry )
		{
			Actor->NotifyBumpLevel(Hit.Location, Hit.Normal);
		}
		// Notify first bumped actor unless it's the level or the actor's base.
		else if( !Actor->IsBasedOn(Hit.Actor) )
		{
			// Notify both actors of the bump.
			Hit.Actor->NotifyBump(Actor, Actor->CollisionComponent, Hit.Normal);
			Actor->NotifyBump(Hit.Actor, Hit.Component, Hit.Normal);
		}
	}

	// Handle Touch notifications.
#if !UE3_RETAIL_TD
	// if there are extra components that want touch events, do more linechecks for them
	if(Actor->bCollideActors)
	{
		for(UINT ComponentIndex = 0;ComponentIndex < (UINT)Actor->Components.Num();ComponentIndex++)
		{
			UPrimitiveComponent*	primComp = Cast<UPrimitiveComponent>(Actor->Components(ComponentIndex));

			FCheckResult* CompFirstHit = NULL;
			if(primComp && primComp->IsAttached() && primComp->CollideActors && primComp->AlwaysCheckCollision && Actor->CollisionComponent != primComp)
			{
					FVector Start,End;
					// at this point the actor's already been moved so offset from our delta
					Start = primComp->Bounds.Origin - FinalDelta;
					End = primComp->Bounds.Origin;
					TraceFlags = TRACE_Pawns | TRACE_Others | TRACE_Volumes;

					if( Actor->bCollideComplex )
					{
						TraceFlags |= TRACE_ComplexCollision;
					}

					// give primitive component a chance to have a say in its trace flags
					primComp->OverrideTraceFlagsForNonCollisionComponentChecks(TraceFlags);

#if !FINAL_RELEASE && PERF_MOVEACTOR_STATS
					MoveTimer.bDidLineCheck = TRUE;
#endif // !FINAL_RELEASE && PERF_MOVEACTOR_STATS

					CompFirstHit = MultiLineCheck
					(
						GMainThreadMemStack,
						End,
						Start,
						primComp->Bounds.BoxExtent,
						TraceFlags,
						Actor
					);

					// trigger the new touch events
					for(FCheckResult* LoopCurr=CompFirstHit;LoopCurr;LoopCurr=LoopCurr->GetNext())
					{
						if ( (!bIgnoreBases || !Actor->IsBasedOn(LoopCurr->Actor)) &&
							(!Actor->IsBlockedBy(LoopCurr->Actor,LoopCurr->Component)) && Actor != LoopCurr->Actor)
						{
							Actor->BeginTouch(LoopCurr->Actor, LoopCurr->Component, LoopCurr->Location, LoopCurr->Normal, primComp);
						}
					}
			}
		}
	}
#endif
	if( MaybeTouched || (!Actor->bBlockActors && !Actor->bCollideWorld && Actor->bCollideActors) )
	{
		for( FCheckResult* Test=FirstHit; Test && Test->Time<Hit.Time; Test=Test->GetNext() )
		{
			if ( (!bIgnoreBases || !Actor->IsBasedOn(Test->Actor)) &&
				(!Actor->IsBlockedBy(Test->Actor,Test->Component)) && Actor != Test->Actor)
			{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
				Actor->BeginTouch(Test->Actor, Test->Component, Test->Location, Test->Normal);
#else
				Actor->BeginTouch(Test->Actor, Test->Component, Test->Location, Test->Normal, Test->SourceComponent);
#endif
			}
		}
	}

	// UnTouch notifications (only need to do this if we're not calling FindTouchingActors).
	Actor->UnTouchActors();

	// Set actor zone.
	Actor->SetZone(FALSE,FALSE);
	Mark.Pop();

	// Update physics 'pushing' body.
	Actor->UpdatePushBody();

#if defined(PERF_SHOW_MOVEACTOR_TAKING_LONG_TIME) || LOOKING_FOR_PERF_ISSUES
	UNCLOCK_CYCLES(MoveActorTakingLongTime);
	const FLOAT MSec = MoveActorTakingLongTime * GSecondsPerCycle * 1000.f;
	if( MSec > PERF_SHOW_MOVEACTOR_TAKING_LONG_TIME_AMOUNT )
	{
		debugf( NAME_PerfWarning, TEXT("%10f executing MoveActor for %s"), MSec, *Actor->GetFullName() );
	}
#endif

	// Return whether we moved at all.
	return Hit.Time>0.f;
}
