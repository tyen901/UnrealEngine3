/*=============================================================================
	UnPawnPhysics.cpp: Pawn frame, movement response and physics dispatch.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

#if !UE3_RETAIL_NATIVE_LOOKUP
FVector CalcAngularVelocity(const FRotator& OldRotation, const FRotator& NewRotation, FLOAT DeltaTime);
#endif

DECLARE_CYCLE_STAT(TEXT("Pawn Physics Time"),STAT_PawnPhysics,STATGROUP_Game);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(offsetof(AController, MoveTimer) == 0x1dc);
static_assert(offsetof(AController, MoveTarget) == 0x1e0);
static_assert(offsetof(APawn, OldZ) == 0x2b0);
#endif

namespace
{
FLOAT PawnPhysicsRandomFraction()
{
#if UE3_RETAIL_NATIVE_LOOKUP
	return static_cast<FLOAT>(appRand()) / RAND_MAX;
#else
	return appFrand();
#endif
}
}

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

int AActor::fixedTurn(int current, int desired, int deltaRate)
{
	if (deltaRate == 0)
		return (current & 65535);

	int result = current & 65535;
	current = result;
	desired = desired & 65535;

	if (current > desired)
	{
		if (current - desired < 32768)
			result -= Min((current - desired), Abs(deltaRate));
		else
			result += Min((desired + 65536 - current), Abs(deltaRate));
	}
	else
	{
		if (desired - current < 32768)
			result += Min((desired - current), Abs(deltaRate));
		else
			result -= Min((current + 65536 - desired), Abs(deltaRate));
	}
	return (result & 65535);
}

FRotator AActor::FindSlopeRotation(const FVector& FloorNormal, const FRotator& NewRotation)
{
	if ( (FloorNormal.Z < 0.99f) && !FloorNormal.IsNearlyZero() )
	{
		FRotator OutRotation = NewRotation;
		FRotator TempRot = NewRotation;
		// allow yawing, but pitch and roll fixed based on wall
		TempRot.Pitch = 0;
		
		FVector YawDir = TempRot.Vector();
		FVector PitchDir = YawDir - FloorNormal * (YawDir | FloorNormal);
		TempRot = PitchDir.Rotation();
		OutRotation.Pitch = TempRot.Pitch;

				FVector RollDir = PitchDir ^ FloorNormal;
		TempRot = RollDir.Rotation();
		OutRotation.Roll = TempRot.Pitch;
		
		return OutRotation;
	}
	else
	{
		return FRotator(0, NewRotation.Yaw, 0);
	}
}

void APawn::physicsRotation(FLOAT deltaTime, FVector OldVelocity)
{
#if !UE3_RETAIL_NATIVE_LOOKUP
	CheckDesiredRotation();
#endif

	if (Controller == NULL
#if !UE3_RETAIL_NATIVE_LOOKUP
		|| deltaTime <= 0.0f
#endif
		)
	{
		return;
	}

	// always call SetRotationRate() as it may change our DesiredRotation
	FRotator deltaRot = Controller->SetRotationRate(deltaTime);
	if( !bCrawler && (Rotation == DesiredRotation) && !IsHumanControlled() )
		return;

	// Accumulate a desired new rotation.
	FRotator NewRotation = Rotation;	

	if( (Physics == PHYS_Ladder) && OnLadder )
	{
		// must face ladder
		NewRotation = OnLadder->WallDir;
	}
	else
	{
		//YAW
		if( DesiredRotation.Yaw != NewRotation.Yaw )
		{
			NewRotation.Yaw = fixedTurn(NewRotation.Yaw, DesiredRotation.Yaw, deltaRot.Yaw);
		}

		// PITCH
		if( !bRollToDesired && (Physics == PHYS_Walking || Physics == PHYS_Falling
#if !UE3_RETAIL_NATIVE_LOOKUP
			|| Physics == PHYS_NavMeshWalking
#endif
			) )
		{
			DesiredRotation.Pitch = 0;
		}
		if (DesiredRotation.Pitch != NewRotation.Pitch
#if UE3_RETAIL_NATIVE_LOOKUP
			&& !(bCrawler && Physics == PHYS_Walking)
#endif
			)
		{
			NewRotation.Pitch = fixedTurn(NewRotation.Pitch, DesiredRotation.Pitch, deltaRot.Pitch);
		}
	}

	// ROLL
#if UE3_RETAIL_NATIVE_LOOKUP
	if (bRollToDesired)
	{
		if (DesiredRotation.Roll != NewRotation.Roll)
		{
			NewRotation.Roll = fixedTurn(NewRotation.Roll, DesiredRotation.Roll, deltaRot.Roll);
		}
	}
	else if (bCrawler)
	{
		if (Physics == PHYS_Walking)
		{
			NewRotation = FindSlopeRotation(Floor, NewRotation);
		}
		else
		{
			NewRotation.Pitch = fixedTurn(NewRotation.Pitch, 0, deltaRot.Pitch);
			NewRotation.Roll = fixedTurn(NewRotation.Roll, 0, deltaRot.Roll);
		}
	}
	else
	{
		NewRotation.Roll = 0;
	}
#else
	if( bRollToDesired || bCrawler )
	{
		if( DesiredRotation.Roll != NewRotation.Roll )
		{
			NewRotation.Roll = fixedTurn(NewRotation.Roll, DesiredRotation.Roll, deltaRot.Roll);
		}
	}
	else
	{
		NewRotation.Roll = 0;
	}

	AngularVelocity = CalcAngularVelocity( Rotation, NewRotation, deltaTime );
#endif

	// Set the new rotation.
	// fixedTurn() returns denormalized results so we must convert Rotation to prevent negative values in Rotation from causing unnecessary MoveActor() calls
	if( NewRotation != Rotation.GetDenormalized() )
	{
		FCheckResult Hit(1.f);
		GWorld->MoveActor( this, FVector(0,0,0), NewRotation, 0, Hit );
	}
}

FLOAT APawn::MaxSpeedModifier()
{
	FLOAT Result = 1.f;

	if( !IsHumanControlled() )
	{
		Result *= DesiredSpeed;
	}

	if( bIsCrouched )
	{
		Result *= CrouchedPct;
	}
	else if( bIsWalking )
	{
		Result *= WalkingPct;
	}

#if !UE3_RETAIL_NATIVE_LOOKUP
	Result *= MovementSpeedModifier;
#endif

	return Result;
}

#if !UE3_RETAIL_NATIVE_LOOKUP
FLOAT APawn::GetMaxAccel( FLOAT SpeedModifier )
{
	return (AccelRate * SpeedModifier);
}
#endif

void APawn::ApplyVelocityBraking(FLOAT DeltaTime, FLOAT Friction)
{
	const	FVector OldVel = Velocity;
			FVector SumVel = FVector(0);

	// subdivide braking to get reasonably consistent results at lower frame rates
	// (important for packet loss situations w/ networking)
			FLOAT RemainingTime = DeltaTime;
	const	FLOAT TimeStep		= 0.03f;

	while( RemainingTime > 0.f )
	{
		const FLOAT dt = ((RemainingTime > TimeStep) ? TimeStep : RemainingTime);
		RemainingTime -= dt;

		// don't drift to a stop, brake
		Velocity = Velocity - (2.f * Velocity) * dt * Friction; 
		if( (Velocity | OldVel) > 0.f )
		{
			SumVel += dt * Velocity/DeltaTime;
		}
	}

	Velocity = SumVel;

	// brake to a stop, not backwards
	if( ((OldVel | Velocity) < 0.f)	|| (Velocity.SizeSquared() < SLOWVELOCITYSQUARED) )
	{
		Velocity = FVector(0.f);
	}
}

void APawn::CalcVelocity(FVector &AccelDir, FLOAT DeltaTime, FLOAT MaxSpeed, FLOAT Friction, INT bFluid, INT bBrake, INT bBuoyant)
{
#if UE3_RETAIL_NATIVE_LOOKUP
	AngularVelocity = FVector::ZeroVector;
#endif
	// bForceRMVelocity is set when replaying moves that used root motion derived velocity on a client in a network game
	// the velocity can't be derived again, since the animation state isn't saved.
	if ( bForceRMVelocity )
	{
		Velocity = RMVelocity;
		return;
	}

	/** 
	 * In order to be able to do Root Motion Mode velocity, Animations must have been processed once.
	 * Both supported root-motion modes consume the accumulated translation once.
	 */
	const UBOOL bDoRootMotion = Mesh && Mesh->PreviousRMM != RMM_Ignore && !bForceRegularVelocity;
	const UBOOL bDoRootMotionVelocity = bDoRootMotion && Mesh->RootMotionMode == RMM_Velocity;
	const UBOOL bDoRootMotionAccel = bDoRootMotion && Mesh->RootMotionMode == RMM_Accel;
	const UBOOL bConsumeRootMotion = bDoRootMotionVelocity || bDoRootMotionAccel;

	/** 
	 * Root Motion Magnitude.
	 */
	const FVector	RootMotionTranslation	= bConsumeRootMotion ? Mesh->RootMotionDelta.GetTranslation() : FVector::ZeroVector;
	const FLOAT		RootMotionMag			= bConsumeRootMotion ? (RootMotionTranslation.Size() / DeltaTime) : 0.f;

	// if we're using root motion, then clear accumulated root motion
	// See USkeletalMeshComponent::UpdateSkelPose() for details.
	if (bConsumeRootMotion)
	{
		Mesh->RootMotionDelta.SetTranslation(FVector::ZeroVector);
	}

	// Scale MaxSpeed and AccelRate.
	const FLOAT SpeedModifier = MaxSpeedModifier();

	/** 
	 * When using root motion mode velocity, use that to limit the max acceleration allowed.
	 * This helps the Pawn catch up quicker with RootMotion Velocity when it is very irregular.
	 * Otherwise when it drops really low, it takes a while for the velocity to catch with a much higher value.
	 * We don't want to force the velocity to match root motion, since we want to keep code control on movement.
	 */
#if UE3_RETAIL_NATIVE_LOOKUP
	const FLOAT MovementMaxAccel = AccelRate * SpeedModifier;
	const FLOAT MaxAccel = bDoRootMotionAccel ? RootMotionMag / DeltaTime :
		(bDoRootMotionVelocity ? Max(MovementMaxAccel, RootMotionMag / DeltaTime) : MovementMaxAccel);
#else
	const FLOAT MaxAccel = bDoRootMotionAccel ? (RootMotionMag / DeltaTime) :
		(bDoRootMotionVelocity ? Max(GetMaxAccel(SpeedModifier), RootMotionMag / DeltaTime) : GetMaxAccel(SpeedModifier));
#endif

	// Adjust MaxSpeed by Root Motion or SpeedModifier.
	MaxSpeed = bConsumeRootMotion ? RootMotionMag : MaxSpeed * SpeedModifier;

	// Drive velocity by destination
	// This doesn't work with Root Motion Accel
	if( !bDoRootMotionAccel && Controller && Controller->bPreciseDestination )
	{
		// check to see if we've reached the destination
#if UE3_RETAIL_NATIVE_LOOKUP
		const FVector Dest = Controller->Destination;
#else
		const FVector Dest = Controller->GetDestinationPosition();
#endif
		if( ReachedDestination(Location, Dest, NULL) )
		{
			Controller->bPreciseDestination = FALSE;
#if !UE3_RETAIL_NATIVE_LOOKUP
			Controller->eventReachedPreciseDestination();
#endif

			// clear velocity/accel, otherwise it's possible to continue drifting
			Velocity		= FVector(0.f);
			Acceleration	= FVector(0.f);
		}
		else
		if( bForceMaxAccel )
		{
			const FVector Dir = (Dest - Location).SafeNormal();
			Acceleration = Dir * MaxAccel;
			Velocity	 = Dir * MaxSpeed;
		}
		else
		{
			// otherwise calculate velocity towards the destination
			Velocity = (Dest - Location) / DeltaTime;
		}
		RMVelocity = Velocity;
	}
	else
	{
		// check to see if acceleration is being driven by animation
		if( bDoRootMotionAccel )
		{
			Velocity		= RootMotionTranslation / DeltaTime;
			AccelDir		= Velocity.SafeNormal();
			Acceleration	= Velocity / DeltaTime;
			RMVelocity		= Velocity;

			return;
		}

		// Force acceleration at full speed.
		// In condideration order for direction: Acceleration, then Velocity, then Pawn's rotation.
		if( bForceMaxAccel )
		{
			if( !Acceleration.IsNearlyZero() )
			{
				Acceleration	= AccelDir * MaxAccel;
			}
			else if( !Velocity.IsNearlyZero() )
			{
				Acceleration	= Velocity.SafeNormal() * MaxAccel;
				AccelDir		= Acceleration.SafeNormal();
			}
			else
			{
				Acceleration	= Rotation.Vector() * MaxAccel;
				AccelDir		= Acceleration.SafeNormal();
			}
		}
		// If doing root motion velocity, make sure Acceleration is high enough to match root motion velocity
		// Only adjust acceleration if it is non zero (this means player wants to stop to a break).
		else if( bDoRootMotionVelocity && !Acceleration.IsNearlyZero() )
		{
			Acceleration = AccelDir * MaxAccel;
		}


		if( bBrake && Acceleration.IsZero() )
		{
			ApplyVelocityBraking(DeltaTime,Friction);
		}
		else
		{
			if( Acceleration.SizeSquared() > MaxAccel * MaxAccel )
			{
				Acceleration = Acceleration.SafeNormal() * MaxAccel;
			}
			const FLOAT VelSize = Velocity.Size();
			Velocity = Velocity - (Velocity - AccelDir * VelSize) * DeltaTime * Friction;
		}

		Velocity = Velocity * (1 - bFluid * Friction * DeltaTime) + Acceleration * DeltaTime;

		if( bBuoyant )
		{
			Velocity.Z += GetGravityZ() * DeltaTime * (1.f - Buoyancy);
		}
	}

	// Make sure velocity does not exceed MaxSpeed
	if( Velocity.SizeSquared() > MaxSpeed * MaxSpeed )
	{
		Velocity = Velocity.SafeNormal() * MaxSpeed;
	}

	RMVelocity	= Velocity;

}

void APawn::processLanded(FVector const& HitNormal, AActor *HitActor, FLOAT remainingTime, INT Iterations)
{
	// We want to make sure that this is a valid landing spot, and not a very small protrusion (like a BSP cut)
	// To do this, we trace down with a slightly smaller box.  If it doesn't hit a floor, we bounce this pawn off of this protrusion
	FCheckResult Hit(1.f);
	FVector ColLocation = CollisionComponent ? Location + CollisionComponent->Translation : Location;
#if UE3_RETAIL_NATIVE_LOOKUP
	const FLOAT LandingTraceInset = 8.f;
#else
	const FLOAT LandingTraceInset = 2.f * LedgeCheckThreshold;
#endif
	GWorld->SingleLineCheck(Hit, this, ColLocation - FVector(0.f, 0.f, 0.2f * CylinderComponent->CollisionHeight + LandingTraceInset),
		ColLocation, TRACE_AllBlocking|TRACE_StopAtAnyHit, 0.9f * GetCylinderExtent());

	if( Hit.Time == 1.f ) //Not a valid landing
	{
		FVector Adjusted = Location;
		if (GWorld->FindSpot(1.1f * GetCylinderExtent(), Adjusted, bCollideComplex
#if !UE3_RETAIL_NATIVE_LOOKUP
			, this
#endif
			) && Adjusted != Location)
		{
			GWorld->FarMoveActor(this, Adjusted, 0, 0);
			const FLOAT RecoverySpeed = 0.2f * GroundSpeed;
			Velocity.X += RecoverySpeed * (PawnPhysicsRandomFraction() - 0.5f);
			Velocity.Y += RecoverySpeed * (PawnPhysicsRandomFraction() - 0.5f);
			++FailedLandingCount;
			if (FailedLandingCount > 300)
			{
				eventTakeDamage(1000, Controller, Location, FVector(0.f, 0.f, 0.f), UDamageType::StaticClass());
			}
			else if (FailedLandingCount >= 150 && FailedLandingCount % 50 == 0)
			{
				Velocity.Z = Max<FLOAT>(JumpZ, 1.f);
			}
			return;
		}
	}
	
	FailedLandingCount = 0;

	Floor = HitNormal;
	if( !Controller || !Controller->eventNotifyLanded(HitNormal, HitActor) )
	{
		eventLanded(HitNormal, HitActor);
	}

	if( Physics == PHYS_Falling )
	{
		SetPostLandedPhysics(HitActor, HitNormal);
	}
	
	if( Physics == PHYS_Walking )
	{
		Acceleration = Acceleration.SafeNormal();
	}
	
	startNewPhysics(remainingTime, Iterations);

	if( Controller && Controller->bNotifyPostLanded )
	{
		Controller->eventNotifyPostLanded();
	}
}

void APawn::SetPostLandedPhysics(AActor *HitActor, FVector HitNormal)
{
	if( Health > 0 )
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		setPhysics(PHYS_Walking, HitActor, HitNormal);
#else
		setPhysics(WalkingPhysics, HitActor, HitNormal);
#endif
	}
	else
	{
		setPhysics(PHYS_None, HitActor, HitNormal);
	}
}

FVector APawn::NewFallVelocity(FVector OldVelocity, FVector OldAcceleration, FLOAT timeTick)
{
	FLOAT NetBuoyancy = 0.f;
	FLOAT NetFluidFriction = 0.f;
	GetNetBuoyancy(NetBuoyancy, NetFluidFriction);

	FVector NewVelocity = OldVelocity * (1 - NetFluidFriction * timeTick)
			+ OldAcceleration * (1.f - NetBuoyancy) * timeTick;

	return NewVelocity;
}

FVector APawn::CalculateSlopeSlide(const FVector& Adjusted, const FCheckResult& Hit)
{
	const FVector NormalComponent = Hit.Normal * (Adjusted | Hit.Normal);
	const FLOAT RemainingTime = 1.f - Hit.Time;
	FVector Slide = (Adjusted - NormalComponent) * RemainingTime;
#if UE3_RETAIL_NATIVE_LOOKUP
	const FLOAT MinWallNormalZ = 0.087f;
	const FLOAT WallDeflection = 0.01f;
	if (Abs(Hit.Normal.Z) < MinWallNormalZ)
	{
		Slide -= NormalComponent.SafeNormal() * (Adjusted.Size() * WallDeflection);
	}
#endif
	if (Slide.Z > 0.f)
	{
		Slide.Z = Min(Slide.Z, Adjusted.Z * RemainingTime);
	}
	return Slide;
}

void APawn::GetNetBuoyancy(FLOAT &NetBuoyancy, FLOAT &NetFluidFriction)
{
	APhysicsVolume *WaterVolume = NULL;
	FLOAT depth = 0.f;

	if ( PhysicsVolume->bWaterVolume )
	{
		FLOAT CollisionHeight, CollisionRadius;
		GetBoundingCylinder(CollisionRadius, CollisionHeight);

		WaterVolume = PhysicsVolume;
		if ( (CollisionHeight == 0.f) || (Buoyancy == 0.f) )
			depth = 1.f;
		else
		{
			FCheckResult Hit(1.f);
		    if ( PhysicsVolume->CollisionComponent )
			    PhysicsVolume->CollisionComponent->LineCheck(Hit,
									    Location - FVector(0.f,0.f,CollisionHeight),
									    Location + FVector(0.f,0.f,CollisionHeight),
									    FVector(0.f,0.f,0.f),
									    0);
		    if ( Hit.Time == 1.f )
			    depth = 1.f;
		    else
			    depth = (1.f - Hit.Time);
		}
	}
	if ( WaterVolume )
	{
		NetBuoyancy = Buoyancy * depth;
		NetFluidFriction = WaterVolume->FluidFriction * depth;
	}
}

FVector APawn::CheckForLedges(FVector AccelDir, FVector Delta, FVector GravDir, INT& bCheckedFall, INT& bMustJump)
{
#if UE3_RETAIL_NATIVE_LOOKUP
	const FLOAT LedgeTraceTolerance = 4.f;
#else
	const FLOAT LedgeTraceTolerance = LedgeCheckThreshold;
#endif
	FCheckResult Hit(1.f);
	FVector ColLocation = CollisionComponent ? Location + CollisionComponent->Translation : Location;
	if (Base == NULL)
	{
		// if already off the ledge, then must jump
		if (GWorld->SingleLineCheck(Hit, this, ColLocation - FVector(0.f,0.f,LedgeTraceTolerance), ColLocation, TRACE_AllBlocking|TRACE_StopAtAnyHit, GetCylinderExtent()))
		{
			bMustJump = TRUE;
			return Delta;
		}
	}

	// check if clear in front
#if UE3_RETAIL_NATIVE_LOOKUP
	const FVector ForwardCheck = AccelDir * CylinderComponent->CollisionRadius;
#else
	const FVector ForwardCheck = (AccelDir.IsNearlyZero() ? Delta.SafeNormal() : AccelDir) * CylinderComponent->CollisionRadius;
#endif
	FVector Destn = ColLocation + Delta + ForwardCheck;
	if ( !(ColLocation - Destn).IsNearlyZero() 
		&& !GWorld->SingleLineCheck(Hit, this, Destn, ColLocation, TRACE_AllBlocking|TRACE_StopAtAnyHit) )
	{
		// going to hit something, so don't bother
		return Delta;
	}

	const FLOAT DesiredDist = Delta.Size();
	const FLOAT CheckDistance = CylinderComponent->CollisionRadius + DesiredDist;
#if UE3_RETAIL_NATIVE_LOOKUP
	const FLOAT TestDown = CylinderComponent->CollisionHeight + Max(MaxStepHeight, CheckDistance) + LedgeTraceTolerance;
	const FVector TraceExtent = FVector::ZeroVector;
#else
	const FLOAT DropRatio = appSqrt(1.f - Square(WalkableFloorZ)) / WalkableFloorZ;
	const FLOAT TestDown = LedgeTraceTolerance + CylinderComponent->CollisionHeight + Max(MaxStepHeight, DropRatio * CheckDistance);
	const FLOAT MaxStepPct = (CylinderComponent->CollisionHeight + MaxStepHeight) / TestDown;
	const FVector TraceExtent(0.5f);
#endif
	GWorld->SingleLineCheck(Hit, this, Destn + TestDown * GravDir, Destn, TRACE_AllBlocking, TraceExtent);
	// if point trace hit nothing, or hit a steep slope, or below a normal step down, do a trace with extent
	if ( !bAvoidLedges )
	{
		Destn = ColLocation + Delta;
	}

	if (Hit.Time == 1.f ||
		Hit.Normal.Z < WalkableFloorZ ||
		(Hit.Time * TestDown > CylinderComponent->CollisionHeight + LedgeTraceTolerance + Min<FLOAT>(MaxStepHeight,appSqrt(1.f - Hit.Normal.Z * Hit.Normal.Z) * (CylinderComponent->CollisionRadius + DesiredDist)/Hit.Normal.Z)))
	{
		if (!GWorld->SingleLineCheck(Hit, this, Destn, ColLocation, TRACE_AllBlocking|TRACE_StopAtAnyHit, GetCylinderExtent()))
		{
			return Delta;
		}
#if !UE3_RETAIL_NATIVE_LOOKUP
		if (!bAllowLedgeOverhang)
		{
			// do a zero-extent test at the edge of the cylinder
			FVector CheckLocation = Destn + Delta.SafeNormal() * GetCylinderExtent().X;
			GWorld->SingleLineCheck(Hit, this, CheckLocation + GravDir * (MaxStepHeight + LedgeTraceTolerance), CheckLocation , TRACE_AllBlocking|TRACE_StopAtAnyHit);
			if (Hit.Time == 1.f)
			{
				if ( Controller && Controller->StopAtLedge() )
				{
					return FVector(0.f);
				}
				// no available direction, so try to jump
				if ( !bCheckedFall && Controller && Controller->IsProbing(NAME_MayFall) )
				{
					bCheckedFall = 1;
					bCanJump = TRUE;
					Controller->eventMayFall((Hit.Time < 1.f), Hit.Normal);
					bMustJump = bCanJump;
				}
				return bMustJump ? Delta : FVector(0.f);
			}
		}
#endif
		GWorld->SingleLineCheck(Hit, this, Destn + GravDir * (MaxStepHeight + LedgeTraceTolerance), Destn, TRACE_AllBlocking | TRACE_StopAtAnyHit, GetCylinderExtent());
	}
#if !UE3_RETAIL_NATIVE_LOOKUP
	else
	{
		// If trace drops more than step height
		if( Hit.Time > MaxStepPct )
		{
			// Mark partially over ledge and store the movement direction
			bPartiallyOverLedge = TRUE;
			PartialLedgeMoveDir = Delta.SafeNormal();
		}
	}
#endif

	if (Hit.Time == 1.f || Hit.Normal.Z < WalkableFloorZ)
	{
		// We have a ledge!
		if ( Controller && Controller->StopAtLedge() )
		{
			return FVector(0.f,0.f,0.f);
		}

		// check which direction ledge goes
		FVector DesiredDir = Destn - ColLocation;
		DesiredDir = DesiredDir.SafeNormal();
		FVector SideDir(DesiredDir.Y, -1.f * DesiredDir.X, 0.f);
		
		// try left
		FVector LeftSide = Destn + DesiredDist * SideDir;
		GWorld->SingleLineCheck(Hit, this, LeftSide, Destn, TRACE_AllBlocking|TRACE_StopAtAnyHit, GetCylinderExtent());
		if ( (Hit.Time == 1.f) || (Hit.Normal.Z >= WalkableFloorZ) )
		{
			if ( Hit.Time == 1.f )
			{
				GWorld->SingleLineCheck(Hit, this, LeftSide + GravDir * (MaxStepHeight + LedgeTraceTolerance), LeftSide , TRACE_AllBlocking|TRACE_StopAtAnyHit, GetCylinderExtent());
			}
			if ( (Hit.Time < 1.f) && (Hit.Normal.Z >= WalkableFloorZ) )
			{
				// go left
				FVector NewDir = (LeftSide - ColLocation).SafeNormal();
				return NewDir * DesiredDist;
			}
		}

		// try right
		FVector RightSide = Destn - DesiredDist * SideDir;
		GWorld->SingleLineCheck(Hit, this, RightSide, Destn, TRACE_AllBlocking|TRACE_StopAtAnyHit, GetCylinderExtent());
		if ( (Hit.Time == 1.f) || (Hit.Normal.Z >= WalkableFloorZ) )
		{
			if ( Hit.Time == 1.f )
			{
				GWorld->SingleLineCheck(Hit, this, RightSide + GravDir * (MaxStepHeight + LedgeTraceTolerance), RightSide , TRACE_AllBlocking|TRACE_StopAtAnyHit, GetCylinderExtent());
			}
			if ( (Hit.Time < 1.f) && (Hit.Normal.Z >= WalkableFloorZ) )
			{
				// go right
				FVector NewDir = (RightSide - ColLocation).SafeNormal();
				return NewDir * DesiredDist;
			}
		}

		// no available direction, so try to jump
		if ( !bCheckedFall && Controller && Controller->IsProbing(NAME_MayFall) )
		{
			bCheckedFall = TRUE;
#if UE3_RETAIL_NATIVE_LOOKUP
			Controller->eventMayFall();
#else
			bCanJump = TRUE;
			Controller->eventMayFall(Hit.Time < 1.f, Hit.Normal);
#endif
			bMustJump = bCanJump;
		}
	}
	return Delta;
}

void APawn::SmoothHitWall(FVector const& HitNormal, AActor *HitActor)
{
	FVector ModifiedHitNormal = HitNormal;
	if ( Controller )
	{
		if ( Physics == PHYS_Walking )
		{
			ModifiedHitNormal.Z = 0;
		}
		if ( Controller->eventNotifyHitWall(ModifiedHitNormal, HitActor) )
			return;
	}
	eventHitWall(ModifiedHitNormal, HitActor, NULL);
}

UBOOL APawn::CanCrouchWalk( const FVector& StartLocation, const FVector& EndLocation, AActor* HitActor )
{
	const FVector CrouchedOffset = FVector(0.0f,0.0f,CrouchHeight-CylinderComponent->CollisionHeight);

    if( !bCanCrouch )
        return FALSE;

	DWORD TraceFlags = TRACE_World;
	if ( HitActor && !HitActor->bWorldGeometry )
		TraceFlags = TRACE_AllBlocking;

	// quick zero extent trace from start location
	FCheckResult Hit(1.0f);
	GWorld->SingleLineCheck(
		Hit,
		this,
		EndLocation + CrouchedOffset,
		StartLocation + CrouchedOffset,
		TraceFlags | TRACE_StopAtAnyHit );

	if( !Hit.Actor )
	{
		// try slower extent trace
		GWorld->SingleLineCheck(
			Hit,
			this,
			EndLocation + CrouchedOffset,
			StartLocation + CrouchedOffset,
			TraceFlags,
			FVector(CrouchRadius,CrouchRadius,CrouchHeight) );

			if ( Hit.Time == 1.0f )
			{
				bWantsToCrouch = TRUE;
				bTryToUncrouch = TRUE;
				UncrouchTime = 0.5f;
				return TRUE;
			}
	}
	return FALSE;
}

void APawn::processHitWall(FCheckResult const& WallHit, FLOAT TimeSlice)
{
	AActor* HitActor = WallHit.Actor;
	if ( !HitActor )
	{
		return;
	}

#if !UE3_RETAIL_NATIVE_LOOKUP
	// Handle pawn bumping into mesh that can become dynamic
	if ( HitActor->bWorldGeometry )
	{
		UStaticMeshComponent *HitStaticMesh = Cast<UStaticMeshComponent>(WallHit.Component);
		if ( HitStaticMesh && HitStaticMesh->CanBecomeDynamic() )
		{
			AKActorFromStatic* NewKActor = Cast<AKActorFromStatic>(AKActorFromStatic::StaticClass()->GetDefaultActor())->MakeDynamic(HitStaticMesh);
			if ( NewKActor )
			{
				FVector HitDir =  WallHit.Location - Location;
				HitDir.Z = ::Max(HitDir.Z, 0.f);
				NewKActor->eventApplyImpulse(HitDir, GroundSpeed,  WallHit.Location); 
				HitActor = NewKActor;
			}
		}
	}

#endif

	APortalTeleporter* Portal = HitActor->GetAPortalTeleporter();
	if (Portal != NULL && Portal->TransformActor(this))
	{
		return;
	}

	FVector HitNormal = WallHit.Normal;

	// if we have both a controller and that controller has a pawn
	FVector DesiredDir = (Controller && Controller->Pawn) ? Controller->DesiredDirection() : Velocity;
	APawn* HitPawn = HitActor->GetAPawn();
	if (HitPawn != NULL)
	{
		if ( !Controller || (Physics == PHYS_Falling) || !HitActor->GetAVehicle() )
			return;
		if ( Controller->eventNotifyHitWall(HitNormal, HitActor) )
			return;
		FVector Cross = DesiredDir ^ FVector(0.f,0.f,1.f);
		FLOAT ColRadius = HitPawn->CylinderComponent 
							? HitPawn->CylinderComponent->CollisionRadius
							: 100.f;
		FVector Dir = 1.2f * ColRadius * Cross.SafeNormal();
		if ( (Cross | DesiredDir) < 0.f )
			Dir *= -1.f;
		if (PawnPhysicsRandomFraction() < 0.3f)
			Dir *= -2.f;
		FVector AdjustLoc = Location + Dir;
		FCheckResult Hit(1.0f);
		if (!GWorld->SingleLineCheck(Hit, this, AdjustLoc, Location, TRACE_World))
		{
			FLOAT MyColRadius = CylinderComponent 
								? CylinderComponent->CollisionRadius
								: 100.f;
			AdjustLoc = Hit.Location - (Dir.SafeNormal() * MyColRadius);
		}
		Controller->SetAdjustLocation( AdjustLoc, TRUE );
		return;		
	}

	if ( !bDirectHitWall && Controller )
	{
		FVector Dir = DesiredDir.SafeNormal();
		if ( Physics == PHYS_Walking )
		{
			HitNormal.Z = 0;
			Dir.Z = 0;
			HitNormal = HitNormal.SafeNormal();
			Dir = Dir.SafeNormal();
		}
		if ( Controller->MinHitWall < (Dir | HitNormal) )
		{
			if ( Controller->bNotifyFallingHitWall && (Physics == PHYS_Falling) )
			{
				FVector OldVel = Velocity;
				Controller->eventNotifyFallingHitWall(HitNormal, HitActor);
				if ( Velocity != OldVel )
					bJustTeleported = true;
			}
			return;
		}
		// give controller the opportunity to handle the hitwall event instead of the controlled pawn
		if ( Controller->eventNotifyHitWall(HitNormal, HitActor) )
			return;
		if ( Physics != PHYS_Falling )
		{
			if ( (Physics == PHYS_Walking) && !IsHumanControlled() && bCanCrouch && !bIsCrouched )
			{
				// if not currently crouched, try moving crouched, maybe with step up
				if ( CanCrouchWalk( Location, Location + CylinderComponent->CollisionRadius*Dir, HitActor) )
				{
					return;
				}
				FCheckResult Hit(1.f);
				GWorld->MoveActor(this,FVector(0,0,-1.f * MaxStepHeight), Rotation, 0, Hit);
				if ( CanCrouchWalk( Location, Location + CylinderComponent->CollisionRadius*Dir, HitActor) )
				{
					return;
				}
			}
			if (Controller && HitActor->bWorldGeometry
#if !UE3_RETAIL_NATIVE_LOOKUP
				&& GIsGame
#endif
				)
			{
				Controller->AdjustFromWall(HitNormal, HitActor);
			}
		}
		else if ( Controller && Controller->bNotifyFallingHitWall )
		{
			FVector OldVel = Velocity;
			Controller->eventNotifyFallingHitWall(HitNormal, HitActor);
			if ( Velocity != OldVel )
				bJustTeleported = true;
		}
	}
	eventHitWall(HitNormal, HitActor, WallHit.Component);
}

void APawn::stepUp(const FVector& GravDir, const FVector& DesiredDir, const FVector& Delta, FCheckResult &Hit)
{
	FVector Down = GravDir * (MaxStepHeight + MAXSTEPHEIGHTFUDGE);
	UBOOL bStepDown = TRUE;

	// If walking up a slope that is walkable (step up - used instead of trying to slide up)
	const FLOAT StepSideZ = -(Hit.Normal | GravDir);
	if( (StepSideZ < MAXSTEPSIDEZ) || (Hit.Normal.Z >= WalkableFloorZ) )
	{
		// step up - treat as vertical wall
		GWorld->MoveActor(this, -1.f * Down, Rotation, 0, Hit);
		GWorld->MoveActor(this, Delta, Rotation, 0, Hit);
	}
	else if ( Physics != PHYS_Walking )
	{
		 // slide up slope
		FLOAT Dist = Delta.Size();
		GWorld->MoveActor(this, Delta + FVector(0,0,Dist*Hit.Normal.Z), Rotation, 0, Hit);
		bStepDown = FALSE;
	}

	if (Hit.Time < 1.f)
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		// Handle pawn bumping into mesh that can become dynamic
		if ( Hit.Actor && Hit.Actor->bWorldGeometry && (Base != Hit.Actor) )
		{
			UStaticMeshComponent *HitStaticMesh = Cast<UStaticMeshComponent>(Hit.Component);
			if ( HitStaticMesh && HitStaticMesh->CanBecomeDynamic() )
			{
				AKActorFromStatic* NewKActor = Cast<AKActorFromStatic>(AKActorFromStatic::StaticClass()->GetDefaultActor())->MakeDynamic(HitStaticMesh);
				if ( NewKActor )
				{
					FVector HitDir =  Hit.Location - Location;
					HitDir.Z = ::Max(HitDir.Z, 0.f);
					NewKActor->eventApplyImpulse(HitDir, GroundSpeed,  Hit.Location); 
					Hit.Actor = NewKActor;
				}
			}
		}

#endif

		if (-(Hit.Normal | GravDir) < MAXSTEPSIDEZ && Hit.Time * Delta.SizeSquared() > MINSTEPSIZESQUARED
#if !UE3_RETAIL_NATIVE_LOOKUP
			&& (!Hit.Actor || Hit.Actor->bCanStepUpOn)
#endif
			)
		{
			if ( bStepDown )
			{
#if UE3_RETAIL_NATIVE_LOOKUP
				GWorld->MoveActor(this, Down, Rotation, 0, Hit);
#else
				FCheckResult StepDownHit(1.f);
				GWorld->MoveActor(this, Down, Rotation, 0, StepDownHit);
#endif
			}
			stepUp(GravDir, DesiredDir, Delta * (1 - Hit.Time), Hit);
			return;
		}

		// notify script that pawn ran into a wall
		processHitWall(Hit);
		if ( Physics == PHYS_Falling )
			return;

		//adjust and try again
		Hit.Normal.Z = 0.f;	// treat barrier as vertical;
		Hit.Normal = Hit.Normal.SafeNormal();
		FVector OldHitNormal = Hit.Normal;
		FVector NewDelta = (Delta - Hit.Normal * (Delta | Hit.Normal)) * (1.f - Hit.Time);
		if( (NewDelta | Delta) >= 0.f )
		{
			GWorld->MoveActor(this, NewDelta, Rotation, 0, Hit);
			if (Hit.Time < 1.f)
			{
				processHitWall(Hit);
				if ( Physics == PHYS_Falling )
					return;
				TwoWallAdjust(DesiredDir, NewDelta, Hit.Normal, OldHitNormal, Hit.Time);
				GWorld->MoveActor(this, NewDelta, Rotation, 0, Hit);
			}
		}
	}
	if ( bStepDown )
	{
		GWorld->MoveActor(this, Down, Rotation, 0, Hit);
	}
}

/* Swimming uses gravity - but scaled by (1.f - buoyancy)
This is used only by pawns
*/
FLOAT APawn::Swim(FVector Delta, FCheckResult &Hit)
{
	FVector Start = Location;
	FLOAT airTime = 0.f;
	GWorld->MoveActor(this, Delta, Rotation, 0, Hit);

	if ( !PhysicsVolume->bWaterVolume ) //then left water
	{
		FVector End = findWaterLine(Start, Location);
		if (End != Location)
		{
			airTime = (End - Location).Size()/Delta.Size();
			if ( ((Location - Start) | (End - Location)) > 0.f )
				airTime = 0.f;
			GWorld->MoveActor(this, End - Location, Rotation, 0, Hit);
		}
	}
	return airTime;
}

void APawn::physSwimming(FLOAT deltaTime, INT Iterations)
{
	FLOAT NetBuoyancy = 0.f;
	FLOAT NetFluidFriction  = 0.f;
	GetNetBuoyancy(NetBuoyancy, NetFluidFriction);
	if ( (Velocity.Z > FASTWALKSPEED) && (Buoyancy != 0.f) )
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		Velocity.Z = (Velocity.Z / Buoyancy) * NetBuoyancy;
#else
		Velocity.Z = Velocity.Z * NetBuoyancy / Buoyancy;
#endif
	}

	Iterations++;
	FVector OldLocation = Location;
	bJustTeleported = 0;
	FVector AccelDir;
	if ( Acceleration.IsZero() )
		AccelDir = Acceleration;
	else
		AccelDir = Acceleration.SafeNormal();
	CalcVelocity(AccelDir, deltaTime, WaterSpeed, 0.5f * PhysicsVolume->FluidFriction, 1, 0, 1);
	FVector Adjusted = (Velocity + PhysicsVolume->GetZoneVelocityForActor(this) * 25 * deltaTime) * deltaTime;
	FCheckResult Hit(1.f);
	FLOAT remainingTime = deltaTime * Swim(Adjusted, Hit);

	//may have left water - if so, script might have set new physics mode
	if ( Physics != PHYS_Swimming )
	{
		startNewPhysics(remainingTime, Iterations);
		return;
	}

	if (Hit.Time < 1.f)
	{
		Floor = Hit.Normal;
		FLOAT stepZ = Location.Z;
		FVector RealVelocity = Velocity;
		Velocity.Z = 1.f;	// HACK: since will be moving up, in case pawn leaves the water
		stepUp(-1.f*Hit.Normal, Adjusted.SafeNormal(), Adjusted * (1.f - Hit.Time), Hit);
		//may have left water - if so, script might have set new physics mode
		if ( Physics != PHYS_Swimming )
		{
			startNewPhysics(remainingTime, Iterations);
			return;
		}
		Velocity = RealVelocity;
		OldLocation.Z = Location.Z + (OldLocation.Z - stepZ);
	}
	else
		Floor = FVector(0.f,0.f,1.f);

	if (!bJustTeleported && (remainingTime < deltaTime))
	{
		const UBOOL bWaterJump = !PhysicsVolume->bWaterVolume;
		const FLOAT PreviousZ = Velocity.Z;
		Velocity = (Location - OldLocation) / (deltaTime - remainingTime);
		if (bWaterJump)
		{
			Velocity.Z = PreviousZ;
		}
	}

	if ( !PhysicsVolume->bWaterVolume )
	{
		if (Physics == PHYS_Swimming)
			setPhysics(PHYS_Falling); //in case script didn't change it (w/ zone change)
		if ((Velocity.Z < 160.f) && (Velocity.Z > 0)) //allow for falling out of water
			Velocity.Z = 40.f + Velocity.Size2D() * 0.4; //smooth bobbing
	}

	//may have left water - if so, script might have set new physics mode
	if ( Physics != PHYS_Swimming )
		startNewPhysics(remainingTime, Iterations);
}

/*
Move only in ClimbDir or -1 * ClimbDir, but also push into LookDir.
If leave ladder volume, then step pawn up onto ledge.
If hit ground, then change to walking
*/
void APawn::physLadder(FLOAT deltaTime, INT Iterations)
{
	Iterations++;
	FLOAT remainingTime = deltaTime;
	ALadderVolume *OldLadder = OnLadder;
	Velocity = FVector(0.f,0.f,0.f);

	const auto GetLadderExitPhysics = [this]() -> BYTE
	{
		if (PhysicsVolume->bWaterVolume)
		{
			return PHYS_Swimming;
		}
#if UE3_RETAIL_NATIVE_LOOKUP
		return PHYS_Walking;
#else
		return WalkingPhysics;
#endif
	};

	if ( OnLadder && Controller && !Acceleration.IsZero() )
	{
		FCheckResult Hit(1.f);
		UBOOL bClimbUp = ((Acceleration | (OnLadder->ClimbDir + OnLadder->LookDir)) > 0.f);
		// First, push into ladder
		if ( !OnLadder->bNoPhysicalLadder && bClimbUp )
		{
			Velocity = OnLadder->LookDir * GroundSpeed;
			GWorld->MoveActor(this, OnLadder->LookDir * remainingTime * GroundSpeed, Rotation, 0, Hit);
			remainingTime = remainingTime * (1.f - Hit.Time);
			if ( !OnLadder )
			{
				setPhysics(GetLadderExitPhysics());
				startNewPhysics(remainingTime, Iterations);
				return;
			}
			if ( remainingTime == 0.f )
				return;
		}
		FVector AccelDir = Acceleration.SafeNormal();
		Velocity = FVector(0.f,0.f,0.f);

		// set up or down movement velocity
		if (!OnLadder->bAllowLadderStrafing || Abs(AccelDir | OnLadder->ClimbDir) > 0.1f)
		{
			Velocity = OnLadder->ClimbDir * LadderSpeed;
		}
		if ( !bClimbUp )
			Velocity *= -1.f;

		// support moving sideways on ladder
		if ( OnLadder->bAllowLadderStrafing )
		{
			FVector LeftDir = OnLadder->LookDir ^ OnLadder->ClimbDir;
			LeftDir = LeftDir.SafeNormal();
			Velocity += (LeftDir | AccelDir) * LeftDir * LadderSpeed;
		}

		FVector MoveDir = Velocity * remainingTime;

		// move along ladder
		GWorld->MoveActor(this, MoveDir, Rotation, 0, Hit);
		remainingTime = remainingTime * (1.f - Hit.Time);

		if ( !OnLadder )
		{
			//Moved out of ladder, try to step onto ledge
			if ( MoveDir.Z * GetGravityZ() > 0.f )
			{
				setPhysics(PHYS_Falling);
				return;
			}
			FVector Out = MoveDir.SafeNormal();
			Out *= 1.1f * CylinderComponent->CollisionHeight;
			GWorld->MoveActor(this, Out, Rotation, 0, Hit);
			GWorld->MoveActor(this, 0.5f * OldLadder->LookDir * CylinderComponent->CollisionRadius, Rotation, 0, Hit);
			GWorld->MoveActor(this, -1.f * (Out + MoveDir), Rotation, 0, Hit);
			GWorld->MoveActor(this, (-0.5f * CylinderComponent->CollisionRadius + LADDEROUTPUSH) * OldLadder->LookDir , Rotation, 0, Hit);
			Velocity = FVector(0,0,0);
			setPhysics(GetLadderExitPhysics());
			startNewPhysics(remainingTime, Iterations);
			return;
		}
		else if ( (Hit.Time < 1.f) && Hit.Actor->bWorldGeometry )
		{
			// hit ground
			FVector OldLocation = Location;
			MoveDir = OnLadder->LookDir * GroundSpeed * remainingTime;
			if ( !bClimbUp )
				MoveDir *= -1.f;

			// try to move along ground
			GWorld->MoveActor(this, MoveDir, Rotation, 0, Hit);
			if ( Hit.Time < 1.f )
			{
				FVector GravDir = FVector(0,0,-1);
				FVector DesiredDir = MoveDir.SafeNormal();
				stepUp(GravDir, DesiredDir, MoveDir, Hit);
				if ( OnLadder && (Physics != PHYS_Ladder) )
					setPhysics(PHYS_Ladder);
			}
			Velocity = (Location - OldLocation)/remainingTime;
		}
		else if ( !OnLadder->bNoPhysicalLadder && !bClimbUp )
		{
			FVector ClimbDir = OnLadder->ClimbDir;
			FVector PushDir = OnLadder->LookDir;
			GWorld->MoveActor(this, -1.f * ClimbDir * MaxStepHeight, Rotation, 0, Hit);
			FLOAT Dist = Hit.Time * MaxStepHeight;
			if ( Hit.Time == 1.f )
				GWorld->MoveActor(this, PushDir * deltaTime * GroundSpeed, Rotation, 0, Hit);
			GWorld->MoveActor(this, ClimbDir * Dist, Rotation, 0, Hit);
			if ( !OnLadder )
			{
				setPhysics(GetLadderExitPhysics());
			}
		}
	}

	if ( !Controller )
		setPhysics(PHYS_Falling);

}

void APawn::startSwimming(FVector OldLocation, FVector OldVelocity, FLOAT timeTick, FLOAT remainingTime, INT Iterations)
{
	if ( !bJustTeleported )
	{
		if ( timeTick > 0.f )
			Velocity = (Location - OldLocation)/timeTick; //actual average velocity
		Velocity = 2.f * Velocity - OldVelocity; //end velocity has 2* accel of avg
		if (Velocity.SizeSquared() > Square(GetTerminalVelocity()))
		{
			Velocity = Velocity.SafeNormal();
			Velocity *= GetTerminalVelocity();
		}
	}
	FVector End = findWaterLine(Location, OldLocation);
	FLOAT waterTime = 0.f;
	if (End != Location)
	{	
		waterTime = timeTick * (End - Location).Size()/(Location - OldLocation).Size();
		remainingTime += waterTime;
		FCheckResult Hit(1.f);
		GWorld->MoveActor(this, End - Location, Rotation, 0, Hit);
	}
	if ((Velocity.Z > 2.f*SWIMBOBSPEED) && (Velocity.Z < 0.f)) //allow for falling out of water
		Velocity.Z = SWIMBOBSPEED - Velocity.Size2D() * 0.7f; //smooth bobbing
	if ( (remainingTime > 0.01f) && (Iterations < 8) )
		physSwimming(remainingTime, Iterations);

}

void APawn::physFlying(FLOAT deltaTime, INT Iterations)
{
	FVector AccelDir;

	if( Acceleration.IsZero() )
	{
		AccelDir = Acceleration;
	}
	else
	{
		AccelDir = Acceleration.SafeNormal();
	}

	CalcVelocity(AccelDir, deltaTime, AirSpeed, 0.5f * PhysicsVolume->FluidFriction, 1, 0, 0);

	Iterations++;
	bJustTeleported = 0;

	FVector OldLocation = Location;
	const FVector Adjusted = (Velocity + PhysicsVolume->GetZoneVelocityForActor(this)) * deltaTime;

	FCheckResult Hit(1.f);
	GWorld->MoveActor(this, Adjusted, Rotation, 0, Hit);

	if( Hit.Time < 1.f )
	{
		Floor = Hit.Normal;
		FVector GravDir = FVector(0,0,-1);
		FVector DesiredDir = Adjusted.SafeNormal();
		FVector VelDir = Velocity.SafeNormal();
		FLOAT UpDown = GravDir | VelDir;

		if( (Abs(Hit.Normal.Z) < 0.2f) && (UpDown < 0.5f) && (UpDown > -0.2f) )
		{
			FLOAT stepZ = Location.Z;
			stepUp(GravDir, DesiredDir, Adjusted * (1.f - Hit.Time), Hit);
			OldLocation.Z = Location.Z + (OldLocation.Z - stepZ);
		}
		else
		{
			processHitWall(Hit, deltaTime);
			//adjust and try again
			FVector OldHitNormal = Hit.Normal;
			FVector Delta = (Adjusted - Hit.Normal * (Adjusted | Hit.Normal)) * (1.f - Hit.Time);
			if( (Delta | Adjusted) >= 0 )
			{
				GWorld->MoveActor(this, Delta, Rotation, 0, Hit);

				if( Hit.Time < 1.f ) //hit second wall
				{
					processHitWall(Hit, deltaTime*(1.f-Hit.Time));
					TwoWallAdjust(DesiredDir, Delta, Hit.Normal, OldHitNormal, Hit.Time);
					GWorld->MoveActor(this, Delta, Rotation, 0, Hit);
				}
			}
		}
	}
	else
	{
		Floor = FVector(0.f,0.f,1.f);
	}

	if( !bJustTeleported )
	{
		Velocity = (Location - OldLocation) / deltaTime;
	}
}

int APawn::checkFloor(FVector Dir, FCheckResult &Hit)
{
	GWorld->SingleLineCheck(Hit, 0, Location - MaxStepHeight * Dir, Location, TRACE_World, GetCylinderExtent());
	if (Hit.Time < 1.f)
	{
		SetBase(Hit.Actor, Hit.Normal);
		return 1;
	}
	return 0;
}

int APawn::findNewFloor(FVector OldLocation, FLOAT deltaTime, FLOAT remainingTime, int Iterations)
{
	//look for floor
	FCheckResult Hit(1.f);
	if ( checkFloor(FVector(0,0,1), Hit) )
		return 1;
	if ( checkFloor(FVector(0,1,0), Hit) )
		return 1;
	if ( checkFloor(FVector(0,-1,0), Hit) )
		return 1;
	if ( checkFloor(FVector(1,0,0), Hit) )
		return 1;
	if ( checkFloor(FVector(-1,0,0), Hit) )
		return 1;
	if ( checkFloor(FVector(0,0,-1), Hit) )
		return 1;

	// Fall
	eventFalling();
	if (Physics == PHYS_Spider)
		setPhysics(PHYS_Falling); //default if script didn't change physics
	if (Physics == PHYS_Falling)
	{
		FLOAT velZ = Velocity.Z;
		if (!bJustTeleported && (deltaTime > remainingTime))
			Velocity = (Location - OldLocation)/(deltaTime - remainingTime);
		Velocity.Z = velZ;
		if (remainingTime > 0.005f)
			physFalling(remainingTime, Iterations);
	}

	return 0;

}

void APawn::SpiderstepUp(const FVector& DesiredDir, const FVector& Delta, FCheckResult &Hit)
{
	FVector Down = -1.f * Floor * MaxStepHeight;
#if UE3_RETAIL_NATIVE_LOOKUP
	const FLOAT WallDotThreshold = 0.1f;
#else
	const DOUBLE WallDotThreshold = 0.1;
#endif

	if ((Floor | Hit.Normal) < WallDotThreshold)
	{
		// step up - treat as vertical wall
		GWorld->MoveActor(this, -1 * Down, Rotation, 0, Hit);
		GWorld->MoveActor(this, Delta, Rotation, 0, Hit);
	}
	else // walk up slope
	{
		Floor = Hit.Normal;
		Down = -1.f * Floor * MaxStepHeight;
		const FLOAT Dist = Delta.Size();
#if UE3_RETAIL_NATIVE_LOOKUP
		// This slope arm raises world Z; the second-hit arm below rotates into the new floor frame.
		const FVector SlopeMove = Delta + FVector(0.f, 0.f, Dist * Hit.Normal.Z);
#else
		const FVector SlopeMove = (Delta - Delta.ProjectOnTo(Floor)).SafeNormal() * Dist;
#endif
		GWorld->MoveActor(this, SlopeMove, Rotation, 0, Hit);
	}

	if (Hit.Time < 1.f)
	{
		if ( ((Floor | Hit.Normal) < WallDotThreshold) && (Hit.Time * Delta.SizeSquared() > MINSTEPSIZESQUARED) )
		{
			// try another step
			GWorld->MoveActor(this, Down, Rotation, 0, Hit);
			SpiderstepUp(DesiredDir, Delta*(1 - Hit.Time), Hit);
			return;
		}

		// Found a new floor
		FVector OldFloor = Floor;
		Floor = Hit.Normal;
		Down = -1.f * Floor * MaxStepHeight;

		//adjust and try again
		Hit.Normal.Z = 0;	// treat barrier as vertical;
		Hit.Normal = Hit.Normal.SafeNormal();
		FVector NewDelta;
		FVector OldHitNormal = Hit.Normal;

		FVector CrossY = Floor ^ OldFloor;
		CrossY.Normalize();
		FVector VecX = CrossY ^ OldFloor;
		VecX.Normalize();
		FLOAT X = VecX | Delta;
		FLOAT Y = CrossY | Delta;
		FLOAT Z = OldFloor | Delta;
		VecX = CrossY ^ Floor;
		NewDelta = X * VecX + Y * CrossY + Z * Floor;

		if( (NewDelta | Delta) >= 0 )
		{
			GWorld->MoveActor(this, NewDelta, Rotation, 0, Hit);
			if (Hit.Time < 1.f)
			{
				processHitWall(Hit);
				if ( Physics == PHYS_Falling )
					return;
				TwoWallAdjust(DesiredDir, NewDelta, Hit.Normal, OldHitNormal, Hit.Time);
				GWorld->MoveActor(this, NewDelta, Rotation, 0, Hit);
			}
		}
	}
	GWorld->MoveActor(this, Down, Rotation, 0, Hit);
}

void APawn::physSpider(FLOAT deltaTime, INT Iterations)
{
	if( !Controller )
	{
		return;
	}
	if( Floor.IsNearlyZero() &&
		!findNewFloor( Location, deltaTime, deltaTime, Iterations ) )
	{
		return;
	}

	FVector AccelDir = Acceleration.SafeNormal();
	CalcVelocity( AccelDir, deltaTime, GroundSpeed, PhysicsVolume->GroundFriction, 0, 1, 0 );
	FLOAT Mag = Velocity.Size();
	Velocity = (Velocity - Floor * (Floor | Velocity)).SafeNormal() * Mag;

	FVector DesiredMove = Velocity;
	Iterations++;

	FCheckResult Hit(1.f);
	FVector OldLocation = Location;
	bJustTeleported = 0;

	FLOAT remainingTime = deltaTime;
	FLOAT timeTick;
	FLOAT MaxStepHeightSq = MaxStepHeight * MaxStepHeight;
	while ( (remainingTime > 0.f) && (Iterations < 8) )
	{
		Iterations++;

		// Subdivide moves to be no longer than 0.05 seconds for players, or no longer than the collision radius for non-players
		if( remainingTime > 0.05f &&
				(IsHumanControlled() ||
					(DesiredMove.SizeSquared() * remainingTime * remainingTime >
					 Min(CylinderComponent->CollisionRadius * CylinderComponent->CollisionRadius, MaxStepHeightSq))) )
		{
				timeTick = Min(0.05f, remainingTime * 0.5f);
		}
		else
		{
			timeTick = remainingTime;
		}

		remainingTime -= timeTick;
		FVector Delta = timeTick * DesiredMove;
		UBOOL bZeroMove = Delta.IsNearlyZero();

		if( bZeroMove )
		{
			// If not moving, quick check if still on valid floor
			remainingTime = 0;
			FVector Foot = Location - CylinderComponent->CollisionHeight * Floor;
			GWorld->SingleLineCheck( Hit, this, Foot - 20 * Floor, Foot, TRACE_World );
			FLOAT FloorDist = Hit.Time * 20;
			bZeroMove = ((Base == Hit.Actor) && (FloorDist <= MAXFLOORDIST + CYLINDERREPULSION) && (FloorDist >= MINFLOORDIST + CYLINDERREPULSION));
		}
		else
		{
			// try to move forward
			GWorld->MoveActor( this, Delta, Rotation, 0, Hit );

			// If we bumped into something besides a pawn
			if( Hit.Time < 1.f && (!Hit.Actor || !Hit.Actor->GetAPawn()) )
			{
				// hit a barrier, try to step up
				FVector DesiredDir = Delta.SafeNormal();
				SpiderstepUp(DesiredDir, Delta * (1.f - Hit.Time), Hit);
			}

			if ( Physics == PHYS_Swimming ) //just entered water
			{
				startSwimming(OldLocation, Velocity, timeTick, remainingTime, Iterations);
				return;
			}
		}

		if( !bZeroMove )
		{
			//drop to floor
			FVector ColLocation = CollisionComponent ? Location + CollisionComponent->Translation : Location;
			GWorld->SingleLineCheck( Hit, this, ColLocation - Floor * (MaxStepHeight + MAXSTEPHEIGHTFUDGE), ColLocation, TRACE_AllBlocking, GetCylinderExtent() );
			if ( Hit.Time == 1.f )
			{
				GWorld->MoveActor(this, -8.f * Floor, Rotation, 0, Hit);
				// find new floor or fall
				if( !findNewFloor(Location, deltaTime, deltaTime, Iterations) )
				{
					return;
				}
			}
			else
			{
				Floor = Hit.Normal;
				GWorld->MoveActor(this, -1.f * Floor * (MaxStepHeight + MAXSTEPHEIGHTFUDGE), Rotation, 0, Hit);

				if ( Hit.Actor != Base )
				{
					SetBase(Hit.Actor, Hit.Normal);
				}
			}
		}
	}

	// make velocity reflect actual move
	if( !bJustTeleported )
	{
		Velocity = (Location - OldLocation) / deltaTime;
	}

	if( Controller )
	{
		Controller->PostPhysSpider( deltaTime );
	}
}


void APawn::ProcessPushNotify(const FRigidBodyCollisionInfo& PushedInfo, const TArray<FRigidBodyContactInfo>& ContactInfos)
{
	check(PushedInfo.Component || !ContactInfos.Num());
	for (INT Index = 0; Index < ContactInfos.Num(); ++Index)
	{
		const FVector& Position = ContactInfos(Index).ContactPosition;
		FVector ToContact = Position - Location;
		ToContact.Z = 0.0f;
		ToContact.Normalize();
		PushedInfo.Component->AddForce(ToContact * RBPushStrength, Position, NAME_None);
#if UE3_RETAIL_NATIVE_LOOKUP
		const FColor Color(0, 255, 255);
		DrawWireStar(GWorld->LineBatcher, Position, 5.0f, Color, SDPG_World);
		GWorld->LineBatcher->DrawLine(Position, Position + 50.0f * ToContact, Color, SDPG_World);
#endif
	}
}
