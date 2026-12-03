/*=============================================================================
	UnPawnPhysics.cpp: Pawn frame, physics dispatch, and water boundary.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

DECLARE_CYCLE_STAT(TEXT("Pawn Physics Time"),STAT_PawnPhysics,STATGROUP_Game);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(offsetof(AController, MoveTimer) == 0x1dc);
static_assert(offsetof(AController, MoveTarget) == 0x1e0);
static_assert(offsetof(APawn, OldZ) == 0x2b0);
#endif

void APawn::performPhysics(FLOAT DeltaSeconds)
{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// Skip regular perform physics when doing Root Motion, we want to do it right after the animation has been extracted, to prevent having a frame of lag.
	// GIsGame check to match check in UnSkeletalComponent.cpp. Editor can allow root motion updates with deltatime <= 0.
	if( Mesh != NULL && Mesh->RootMotionMode == RMM_Accel && GIsGame )
	{
		if( Mesh->bProcessingRootMotion == bForceRegularVelocity )
		{
			return;
		}
	}
#endif

	CheckStillInWorld();

	if( bDeleteMe )
	{
		return;
	}

	// make sure we have a valid physicsvolume (level streaming might kill it)
	if (PhysicsVolume == NULL)
	{
		SetZone(FALSE, FALSE);
	}

	const FVector OldVelocity = Velocity;
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	OldZ = Location.Z;
#endif

	if( Physics != PHYS_Walking )
	{
		// only crouch while walking
		if( Physics != PHYS_Falling && bIsCrouched )
		{
			UnCrouch();
		}
	}
	else if( bWantsToCrouch && bCanCrouch )
	{
		// players crouch by setting bWantsToCrouch to true
		if( !bIsCrouched )
		{
			Crouch();
		}
		else if( bTryToUncrouch )
		{
			UncrouchTime -= DeltaSeconds;
			if( UncrouchTime <= 0.f )
			{
				bWantsToCrouch = FALSE;
				bTryToUncrouch = FALSE;
			}
		}
	}

	// change position
	startNewPhysics(DeltaSeconds,0);

	// Pawn has moved, post process this movement.
	PostProcessPhysics(DeltaSeconds, OldVelocity);

	bSimulateGravity = ((Physics == PHYS_Falling) || (Physics == PHYS_Walking));

	// uncrouch if no longer desiring crouch
	// or if not in walking physics
	if( bIsCrouched && ((Physics != PHYS_Walking && Physics != PHYS_Falling) || !bWantsToCrouch))
	{
		UnCrouch();
	}

	if (Controller != NULL)
	{
		Controller->MoveTimer -= DeltaSeconds;
	}

	if ((Controller != NULL
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		|| bRunPhysicsWithNoController
#endif
		) && Physics != PHYS_RigidBody && Physics != PHYS_Interpolating)
	{
		physicsRotation(DeltaSeconds, OldVelocity);
	}

	AvgPhysicsTime = 0.8f * AvgPhysicsTime + 0.2f * DeltaSeconds;

	if( PendingTouch )
	{
		PendingTouch->eventPostTouch(this);
		if( PendingTouch )
		{
			AActor *OldTouch = PendingTouch;
			PendingTouch = PendingTouch->PendingTouch;
			OldTouch->PendingTouch = NULL;
		}
	}
}

void APawn::startNewPhysics(FLOAT deltaTime, INT Iterations)
{
	SCOPE_CYCLE_COUNTER(STAT_PawnPhysics);

	if ( (deltaTime < 0.0003f) || (Iterations > 7) )
		return;
	switch (Physics)
	{
		case PHYS_None: return;
		case PHYS_Walking: physWalking(deltaTime, Iterations); break;
		case PHYS_Falling: physFalling(deltaTime, Iterations); break;
		case PHYS_Flying: physFlying(deltaTime, Iterations); break;
		case PHYS_Swimming: physSwimming(deltaTime, Iterations); break;
		case PHYS_Spider: physSpider(deltaTime, Iterations); break;
		case PHYS_Ladder: physLadder(deltaTime, Iterations); break;
		case PHYS_RigidBody: physRigidBody(deltaTime); break;
		case PHYS_SoftBody: physSoftBody(deltaTime); break;
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		case PHYS_NavMeshWalking: physNavMeshWalking(deltaTime); break;
#endif
		case PHYS_Interpolating: physInterpolating(deltaTime); break;
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		case PHYS_Custom: physCustom(deltaTime, Iterations); break;
#endif
		default:
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
			debugf(NAME_Warning, TEXT("%s has unsupported physics mode %d"), *GetName(), INT(Physics));
#endif
			setPhysics(PHYS_None);
			break;
	}
}

/** Called in PerformPhysics(), after StartNewPhysics() is done moving the Actor, and before the PendingTouch() event is dispatched. */
void APawn::PostProcessPhysics( FLOAT DeltaSeconds, const FVector& OldVelocity ) {}

// Keep the result on the pawn's current side of the water boundary.
FVector APawn::findWaterLine(FVector InWater, FVector OutofWater)
{
	FMemMark Mark(GMainThreadMemStack);
	FCheckResult* FirstHit = GWorld->MultiLineCheck
	(
		GMainThreadMemStack,
		InWater,
		OutofWater,
		FVector(0,0,0),
		TRACE_Volumes | TRACE_World,
		this
	);

	// Skip owned actors and return the one nearest actor.
	for( FCheckResult* Check = FirstHit; Check!=NULL; Check=Check->GetNext() )
	{
		if( !IsOwnedBy( Check->Actor ) )
		{
			if( Check->Actor->bWorldGeometry )
			{
				Mark.Pop();
				return OutofWater;		// never hit a water volume
			}
			else
			{
				APhysicsVolume *W = Cast<APhysicsVolume>(Check->Actor);
				if ( W && W->bWaterVolume )
				{
					constexpr FLOAT WaterlineInset = 0.1f;
					const FVector Dir = (InWater - OutofWater).SafeNormal();
					FVector Result = Check->Location;
					if ( W == PhysicsVolume )
						Result += WaterlineInset * Dir;
					else
						Result -= WaterlineInset * Dir;
					Mark.Pop();
					return Result;
				}
			}
		}
	}
	Mark.Pop();
	return OutofWater;
}

void APawn::TickSimulated( FLOAT DeltaSeconds )
{
	// Simulated Physics for pawns
	// simulate gravity
	if ( bHardAttach )
	{
		Acceleration = FVector(0.f,0.f,0.f);
		if (Physics == PHYS_RigidBody)
		{
			setPhysics(PHYS_None);
		}
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		else
#else
		else if (Physics != PHYS_Interpolating)
#endif
		{
			Physics = PHYS_None;
		}
	}
	else if (Physics == PHYS_RigidBody || Physics == PHYS_Interpolating
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		|| ShouldBypassSimulatedClientPhysics()
#endif
		)
	{
		performPhysics(DeltaSeconds);
	}
	else if (Physics == PHYS_Spider)
	{
		// never try to detect/simulate other physics or gravity when spidering
		Acceleration = Velocity.SafeNormal();
		moveSmooth(Velocity * DeltaSeconds);
	}
	else
	{
		// make sure we have a valid physicsvolume (level streaming might kill it)
		if (PhysicsVolume == NULL)
		{
			SetZone(FALSE, FALSE);
		}

		Acceleration = Velocity.SafeNormal();
		if ( PhysicsVolume->bWaterVolume )
			Physics = PHYS_Swimming;
		else if ( bCanClimbLadders && PhysicsVolume->IsA(ALadderVolume::StaticClass()) )
			Physics = PHYS_Ladder;
		else if ( bSimulateGravity )
			Physics = PHYS_Walking;	// set physics mode guess for use by animation
		else
			Physics = PHYS_Flying;

		//simulated pawns just predict location, no script execution
		moveSmooth(Velocity * DeltaSeconds);

		// allow touched actors to impact physics
		if( PendingTouch )
		{
			PendingTouch->eventPostTouch(this);
			AActor* OldTouch = PendingTouch;
			PendingTouch = PendingTouch->PendingTouch;
			OldTouch->PendingTouch = NULL;
		}

		// if simulated gravity, check if falling
		if ( bSimulateGravity && !bSimGravityDisabled && !PhysicsVolume->bWaterVolume)
		{
			FVector CollisionCenter = Location + CylinderComponent->Translation;
			FCheckResult Hit(1.f);
			if ( Velocity.Z == 0.f )
			{
				GWorld->SingleLineCheck(Hit, this, CollisionCenter - FVector(0.f,0.f,1.5f * CylinderComponent->CollisionHeight), CollisionCenter, TRACE_AllBlocking, FVector(CylinderComponent->CollisionRadius,CylinderComponent->CollisionRadius,4.f));
			}
			else if ( Velocity.Z < 0.f )
			{
				GWorld->SingleLineCheck(Hit, this, CollisionCenter - FVector(0.f,0.f,8.f), CollisionCenter, TRACE_AllBlocking, GetCylinderExtent());
			}

			if ( (Hit.Time == 1.f) || (Hit.Normal.Z < WalkableFloorZ) )
			{
				if ( Velocity.Z == 0.f )
					Velocity.Z = 0.15f * GetGravityZ();
				Velocity.Z += GetGravityZ() * DeltaSeconds;
				Physics = PHYS_Falling;
			}
			else
			{
				if ( (Velocity.Z == 0.f) && (Hit.Time > 0.67f) )
				{
					// step down if walking
					GWorld->MoveActor( this, FVector(0.f,0.f, -1.f*MaxStepHeight), Rotation, 0, Hit );
				}
				Velocity.Z = 0.f;
			}
		}
	}

	eventTick(DeltaSeconds);

	ProcessState(DeltaSeconds);
	UpdateTimers(DeltaSeconds);
}

void APawn::TickSpecial( FLOAT DeltaSeconds )
{
	if( (Role==ROLE_Authority) && (BreathTime > 0.f) )
	{
		BreathTime -= DeltaSeconds;
		if (BreathTime < 0.001f)
		{
			BreathTime = 0.0f;
			eventBreathTimer();
		}
	}
	// update MoveTimer here if no physics
	if (Physics == PHYS_None && Controller != NULL)
	{
		Controller->MoveTimer -= DeltaSeconds;
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// Update Scalar Parameter Interpolation
	UpdateScalarParameterInterp(DeltaSeconds);

	if ( bScriptTickSpecial )
	{
		eventTickSpecial(DeltaSeconds);
	}
#endif
}
