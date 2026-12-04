/*=============================================================================
	UnPawnGroundPhysics.cpp: Walking and falling movement.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

namespace
{
UBOOL ConsumeFallingRootMotion(APawn& Pawn, FLOAT DeltaTime)
{
	USkeletalMeshComponent* Mesh = Pawn.Mesh;
	if (!Mesh || Mesh->PreviousRMM == RMM_Ignore || Pawn.bForceRegularVelocity)
	{
		return FALSE;
	}

	const BYTE Mode = Mesh->RootMotionMode;
	if (Mode != RMM_Velocity && Mode != RMM_Accel)
	{
		return FALSE;
	}
	if (Pawn.bForceRMVelocity)
	{
		Pawn.Velocity = Pawn.RMVelocity;
		return TRUE;
	}

	if (Mode == RMM_Accel)
	{
		const FVector Translation = Mesh->RootMotionDelta.GetTranslation();
		const FLOAT InverseTime = 1.0f / DeltaTime;
		Pawn.Velocity.X = Translation.X * InverseTime;
		Pawn.Velocity.Y = Translation.Y * InverseTime;
		Pawn.Acceleration = FVector::ZeroVector;
		Pawn.RMVelocity = Pawn.Velocity;
	}
	Mesh->RootMotionDelta.SetTranslation(FVector::ZeroVector);
	return TRUE;
}
}

#if UE3_RETAIL_NATIVE_LOOKUP
APawn::FWalkingFrameInputs APawn::GetWalkingFrameInputs() const
{
	return {PhysicsVolume->GroundFriction, FALSE, FALSE};
}

void APawn::UpdateWalkingSupport(const FCheckResult& Hit)
{
	Floor = Hit.Normal;
}

void APawn::ProcessPrimaryLanding(const FCheckResult& Hit, FLOAT RemainingTime, INT Iterations)
{
	processLanded(Hit.Normal, Hit.Actor, RemainingTime, Iterations);
}

void APawn::EnterFallingFromWalking(FLOAT)
{
	setPhysics(PHYS_Falling);
}

void APawn::UpdateWalkingVelocity(const FVector& OldLocation, FLOAT DeltaTime)
{
	if (!bJustTeleported)
	{
		Velocity = (Location - OldLocation) / DeltaTime;
	}
	Velocity.Z = 0.0f;
}

INT* APawn::GetFallingSweepDepth()
{
	return NULL;
}

UBOOL APawn::ShouldRetryFallingLanding(const FVector&, const FCheckResult&)
{
	return FALSE;
}

void APawn::ResolveFallingCeiling(FCheckResult&)
{
}

UBOOL APawn::MoveAlongFallingSurface(const FVector& Delta, FCheckResult& Hit)
{
	GWorld->MoveActor(this, Delta, Rotation, 0, Hit);
	return Hit.Time < 1.0f;
}
#endif

void APawn::physWalking(FLOAT deltaTime, INT Iterations)
{
	if( !Controller && !bRunPhysicsWithNoController )
	{
		Acceleration	= FVector(0.f);
		Velocity		= FVector(0.f);
		return;
	}

#if !FINAL_RELEASE && !UE3_RETAIL_NATIVE_LOOKUP
	if(CollisionComponent != NULL && CollisionComponent->IsA(UCylinderComponent::StaticClass()) && !CollisionComponent->Translation.IsNearlyZero())
	{
		warnf(TEXT("WARNING! %s has a cylinder colllision component (%s) which has a non-zero translation (%s)!! This is not supported and will probably result in broken movement for this pawn."),*GetName(),*CollisionComponent->GetName(),*CollisionComponent->Translation.ToString());
	}
#endif

	//bound acceleration
	Velocity.Z = 0.f;
	Acceleration.Z = 0.f;
	FVector AccelDir = Acceleration.IsZero() ? Acceleration : Acceleration.SafeNormal();
#if UE3_RETAIL_NATIVE_LOOKUP
	const FWalkingFrameInputs Walking = GetWalkingFrameInputs();
	CalcVelocity(AccelDir, deltaTime, GroundSpeed, Walking.Friction, 0, 1, 0);
#else
	CalcVelocity(AccelDir, deltaTime, GroundSpeed, PhysicsVolume->GroundFriction, 0, 1, 0);
#endif

	// Add effect of velocity zone
	// Rather than constant velocity, hacked to make sure that velocity being clamped when walking doesn't
	// cause the zone velocity to have too much of an effect at fast frame rates
	// @todo actually clamp this ^^
	FVector DesiredMove = Velocity;
#if UE3_RETAIL_NATIVE_LOOKUP
	if ( Walking.bApplyZoneVelocityUnconditionally || PhysicsVolume->bVelocityAffectsWalking )
#else
	if ( PhysicsVolume->bVelocityAffectsWalking )
#endif
	{
		DesiredMove += PhysicsVolume->GetZoneVelocityForActor(this) * 25.f * deltaTime;
	}
	DesiredMove.Z = 0.f;

	//Perform the move
	const FVector GravDir = FVector(0.f,0.f,-1.f);
	const FVector Down = GravDir * (MaxStepHeight + MAXSTEPHEIGHTFUDGE);
	FCheckResult Hit(1.f);
	const FVector OldLocation = Location;
	const FVector OldFloor = Floor;
	AActor* OldBase = Base;
#if !UE3_RETAIL_NATIVE_LOOKUP
	const FVector OldBaseLocation = Base ? Base->Location : FVector::ZeroVector;
	const UBOOL bWasPartiallyOverLedge = bPartiallyOverLedge;
	bPartiallyOverLedge = FALSE;
	UBOOL bRejectMove = FALSE;
#endif
	bJustTeleported = FALSE;
	INT bCheckedFall = FALSE;
	INT bMustJump = FALSE;
	FLOAT remainingTime = deltaTime;

	while ( (remainingTime > 0.f) && (Iterations < 8) && (Controller || bRunPhysicsWithNoController) )
	{
		Iterations++;
		// subdivide moves to be no longer than 0.05 seconds
		const FLOAT timeTick = (remainingTime > 0.05f) ? Min(0.05f, remainingTime * 0.5f) : remainingTime;
		remainingTime -= timeTick;
		FVector Delta = timeTick * DesiredMove;
		FVector subLoc = Location;
		AActor *NewBase = NULL;
		const UBOOL bZeroDelta = Delta.IsNearlyZero();

		if ( bZeroDelta )
		{
			remainingTime = 0.f;
		}
		else
		{
			// if AI controlled or walking player, avoid falls
			const UBOOL bCheckLedges = Controller ? Controller->WantsLedgeCheck() : FALSE;
			if( bCheckLedges )
			{
				Delta = CheckForLedges(AccelDir, Delta, GravDir, bCheckedFall, bMustJump);
				if (Controller->MoveTimer == -1.f
#if !UE3_RETAIL_NATIVE_LOOKUP
					|| Delta.IsZero()
#endif
					)
				{
					remainingTime = 0.f;
				}
			}

			// try to move forward
			if ( (Floor.Z < 0.98f) && ((Floor | Delta) < 0.f) )
			{
				Hit.Time = 0.f;
				Hit.Normal = Floor;
			}
			else
			{
				GWorld->MoveActor(this, Delta, Rotation, 0, Hit);
			}

			if ( Hit.Time < 1.f )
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

				if (!Hit.Actor || Hit.Actor->bCanStepUpOn || Base == Hit.Actor)
#endif
				{
					// hit a barrier, try to step up
					const FLOAT DesiredDist = Delta.Size();
					const FVector DesiredDir = Delta/DesiredDist;
					stepUp(GravDir, DesiredDir, Delta * (1.f - Hit.Time), Hit);
					if ( Physics == PHYS_Falling ) // pawn decided to jump up
					{
						const FLOAT ActualDist = (Location - subLoc).Size2D();
						remainingTime += timeTick * (1 - Min(1.f,ActualDist/DesiredDist));
						eventFalling();
						if ( Physics == PHYS_Flying )
						{
							Velocity = FVector(0.f,0.f,AirSpeed);
							Acceleration = FVector(0.f,0.f,AccelRate);
						}
						startNewPhysics(remainingTime,Iterations);
						return;
					}

					// see if I already found a floor
					if ( Hit.Time < 1.f )
					{
						NewBase = Hit.Actor;
					}
				}
#if !UE3_RETAIL_NATIVE_LOOKUP
				else if (Hit.Actor && !Hit.Actor->bCanStepUpOn)
				{
					const FLOAT DesiredDist = Delta.Size();
					const FVector DesiredDir = Delta/DesiredDist;

					// notify script that pawn ran into a wall
					processHitWall(Hit);
					if ( Physics == PHYS_Falling )
					{
						// pawn decided to jump up
						const FLOAT ActualDist = (Location - subLoc).Size2D();
						remainingTime += timeTick * (1 - Min(1.f,ActualDist/DesiredDist));
						eventFalling();
						if ( Physics == PHYS_Flying )
						{
							Velocity = FVector(0.f,0.f,AirSpeed);
							Acceleration = FVector(0.f,0.f,AccelRate);
						}
						startNewPhysics(remainingTime,Iterations);
						return;
					}

					// adjust along wall
					Hit.Normal.Z = 0.f;	// treat barrier as vertical;
					Hit.Normal = Hit.Normal.SafeNormal();
					const FVector OldHitNormal = Hit.Normal;
					FVector NewDelta = (Delta - Hit.Normal * (Delta | Hit.Normal)) * (1.f - Hit.Time);
					if( (NewDelta | Delta) >= 0.f && !NewDelta.IsNearlyZero() )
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
#endif
			}
			if ( Physics == PHYS_Swimming ) //just entered water
			{
				startSwimming(OldLocation, Velocity, timeTick, remainingTime, Iterations);
				return;
			}
		}

		const auto CurrentWorld = [&]()
		{
#if UE3_RETAIL_NATIVE_LOOKUP
			return GWorld->GetWorldInfo();
#else
			return WorldInfo;
#endif
		};
		if (Base && !Base->bCollideActors && Base != CurrentWorld())
		{
			bForceFloorCheck = TRUE;
		}

		FLOAT FloorDist;
#if UE3_RETAIL_NATIVE_LOOKUP
		if (NewBase && Walking.bUseTitleGroundSupport)
		{
			Hit.Time = 0.1f;
			FloorDist = MAXFLOORDIST;
		}
		else
#endif
		if (!NewBase && bZeroDelta && Base && Base->bWorldGeometry &&
			RelativeLocation == Location - Base->Location && !bForceFloorCheck)
		{
			Hit.Actor = Base;
			Hit.Normal = Floor;
			Hit.Time = 0.1f;
			FloorDist = MAXFLOORDIST;
		}
		else
		{
			bForceFloorCheck = FALSE;
#if UE3_RETAIL_NATIVE_LOOKUP
			const FVector ColLocation = CollisionComponent ? Location + CollisionComponent->Translation : Location;
			const DWORD TraceFlags = TRACE_AllBlocking;
#else
			const FVector ColLocation = CollisionComponent ? CollisionComponent->Bounds.Origin : Location;
			const DWORD TraceFlags = TRACE_AllBlocking | (bMoveIgnoresDestruction ? TRACE_MoveIgnoresDestruction : 0);
#endif
			GWorld->SingleLineCheck(Hit, this, ColLocation + Down, ColLocation, TraceFlags, GetCylinderExtent());
			FloorDist = Hit.Time * (MaxStepHeight + MAXSTEPHEIGHTFUDGE);
		}

#if UE3_RETAIL_NATIVE_LOOKUP
		UpdateWalkingSupport(Hit);
#else
		Floor = Hit.Normal;
#endif

		if ( (Hit.Normal.Z < WalkableFloorZ) && !Delta.IsNearlyZero() && ((Delta | Hit.Normal) < 0) )
		{
			// slide down slope
			FVector Slide = Hit.Normal * (FVector(0.f,0.f,MaxStepHeight) | Hit.Normal) - FVector(0.f,0.f,MaxStepHeight);

			// slight fudge to angle away from the slope, to help prevent getting caught due to
			// precision errors.  helps climbing vertical walls.
			static const FLOAT NormalFudge=0.1f;
#if UE3_RETAIL_NATIVE_LOOKUP
			if (!Walking.bUseTitleGroundSupport)
#endif
			{
				Slide += Hit.Normal * NormalFudge;
			}

			GWorld->MoveActor(this, Slide, Rotation, 0, Hit);
			if ( (Hit.Actor != Base) && (Physics == PHYS_Walking) )
			{
				SetBase(Hit.Actor, Hit.Normal);
			}
			Floor = Hit.Normal;

#if !UE3_RETAIL_NATIVE_LOOKUP
			if ( NewBase && (Floor.Z < WalkableFloorZ) && Hit.Time < 1.f )
			{
				// If we're here, stepup put us an unwalkable surface and we could't resolve it with a slide.
				// Reject the movement outright.  This tends to happen when pressing into skewed corners.
				bRejectMove = TRUE;
			}
#endif
		}
		else if (Hit.Time < 1.f && (Hit.Actor != Base || FloorDist > MAXFLOORDIST)
#if !UE3_RETAIL_NATIVE_LOOKUP
			&& !Hit.bStartPenetrating
#endif
			)
		{
#if !UE3_RETAIL_NATIVE_LOOKUP
			if ( ShouldCatchAir(OldFloor, Floor) )
			{
				StartFalling(Iterations, remainingTime, timeTick, Delta, subLoc);
				return;
			}
			else
#endif
			{
				// move down to correct position
				const FVector RealNorm = Hit.Normal;
				AActor* RealHitActor = Hit.Actor;

				const FLOAT Correction = 0.5f * (MINFLOORDIST + MAXFLOORDIST) - FloorDist;
#if UE3_RETAIL_NATIVE_LOOKUP
				const FLOAT HeightChange = Walking.bUseTitleGroundSupport ? Min(0.0f, Correction) : Correction;
#else
				const FLOAT HeightChange = Correction;
#endif
				GWorld->MoveActor(this, FVector(0.0f, 0.0f, HeightChange), Rotation, 0, Hit);
#if UE3_RETAIL_NATIVE_LOOKUP
				if (Walking.bUseTitleGroundSupport || Hit.Time == 1.0f)
#else
				if (Hit.Time == 1.0f)
#endif
				{
					Hit.Time = 0.f;
					Hit.Normal = RealNorm;
					Hit.Actor = RealHitActor;
				}
				if (Hit.Actor != Base && Physics == PHYS_Walking
#if UE3_RETAIL_NATIVE_LOOKUP
					&& (!Walking.bUseTitleGroundSupport || Hit.Actor)
#else
					&& IsBlockedBy(Hit.Actor, Hit.Component)
#endif
					)
				{
					SetBase(Hit.Actor, Hit.Normal);
				}
			}
		}
		else if (FloorDist < MINFLOORDIST
#if !UE3_RETAIL_NATIVE_LOOKUP
			&& !Hit.bStartPenetrating
#endif
			)
		{
			// move up to correct position (average of MAXFLOORDIST and MINFLOORDIST above floor)
			const FVector RealNorm = Hit.Normal;
			GWorld->MoveActor(this, FVector(0.f,0.f,0.5f*(MINFLOORDIST+MAXFLOORDIST) - FloorDist), Rotation, 0, Hit);
			Hit.Time = 0.f;
			Hit.Normal = RealNorm;
		}

		// check if just entered water
		if ( Physics == PHYS_Swimming )
		{
			startSwimming(OldLocation, Velocity, timeTick, remainingTime, Iterations);
			return;
		}

		if (
#if UE3_RETAIL_NATIVE_LOOKUP
			(Walking.bUseTitleGroundSupport || !bMustJump) &&
#else
			!bMustJump &&
#endif
			Hit.Time < 1.0f && Hit.Normal.Z >= WalkableFloorZ)
		{
			// standing on walkable surface...

			if( (Hit.Normal.Z < 0.99f) && ((Hit.Normal.Z * PhysicsVolume->GroundFriction) < 3.3f) )
			{
				// slide down slope, depending on friction and gravity
				const FVector Slide(0.f, 0.f, (deltaTime * GetGravityZ()/(2.f * ::Max(0.5f, PhysicsVolume->GroundFriction))) * deltaTime);
				Delta = Slide - Hit.Normal * (Slide | Hit.Normal);
				if( (Delta | Slide) >= 0.f )
				{
					GWorld->MoveActor(this, Delta, Rotation, 0, Hit);
				}
				if ( Physics == PHYS_Swimming ) //just entered water
				{
					startSwimming(OldLocation, Velocity, timeTick, remainingTime, Iterations);
					return;
				}
			}
		}
		else
		{
#if UE3_RETAIL_NATIVE_LOOKUP
			if (!bMustJump && bCanJump && !bCheckedFall && Controller && Controller->IsProbing(NAME_MayFall))
			{
				bCheckedFall = TRUE;
				Controller->eventMayFall();
			}
#else
			if (!bMustJump && !bCheckedFall && Controller && Controller->IsProbing(NAME_MayFall))
			{
				bCanJump = TRUE;
				bCheckedFall = TRUE;
				Controller->eventMayFall(Hit.Time < 1.f, Hit.Normal);
			}
#endif
			if (!bMustJump && !bCanJump && (!OldBase || (!OldBase->bCollideActors && OldBase != CurrentWorld())))
			{
				bMustJump = TRUE;
			}

			const UBOOL bCannotWalkOffLedge = !bCanWalkOffLedges && (bIsWalking || bIsCrouched)
#if !UE3_RETAIL_NATIVE_LOOKUP
				&& !bZeroDelta
#endif
				;
			if (
#if !UE3_RETAIL_NATIVE_LOOKUP
				bRejectMove ||
#endif
				(!bJustTeleported && !bMustJump
#if UE3_RETAIL_NATIVE_LOOKUP
					&& !bCheckedFall
#endif
					&& (!bCanJump || bCannotWalkOffLedge)))
			{
				// this pawn shouldn't fall, so undo its move
				Velocity = FVector(0.f,0.f,0.f);
				Acceleration = FVector(0.f,0.f,0.f);
				GWorld->FarMoveActor(this, OldLocation, FALSE, FALSE);
#if !UE3_RETAIL_NATIVE_LOOKUP
				bJustTeleported = FALSE;
#endif
				if (OldBase && (OldBase->IsStatic() || OldBase->bWorldGeometry || !OldBase->bMovable
#if !UE3_RETAIL_NATIVE_LOOKUP
					|| (OldBase->IsEncroacher() && OldBase->Location == OldBaseLocation)
#endif
					))
				{
					SetBase(OldBase,OldFloor);
				}
				if ( Controller )
				{
#if UE3_RETAIL_NATIVE_LOOKUP
					Controller->MoveTimer = -1.f;
#else
					Controller->FailMove();
#endif
				}
				return;
			}
			else
			{
#if UE3_RETAIL_NATIVE_LOOKUP
				StartFalling(Iterations, remainingTime, timeTick, Delta, subLoc, FloorDist);
#else
				StartFalling(Iterations, remainingTime, timeTick, Delta, subLoc);
#endif
				return;
			}
		}
	}

	// Allow touch events and such to change physics state and velocity
	if( Physics == PHYS_Walking )
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		UpdateWalkingVelocity(OldLocation, deltaTime);
#else
		// Make velocity reflect actual move
		if (!bJustTeleported && !bWasPartiallyOverLedge)
		{
			Velocity = (Location - OldLocation) / deltaTime;
		}
		Velocity.Z = 0.f;
#endif
	}

	if( Controller )
	{
		Controller->PostPhysWalking( deltaTime );
	}
}

#if !UE3_RETAIL_NATIVE_LOOKUP
UBOOL APawn::ShouldCatchAir(const FVector& OldFloor, const FVector& Floor)
{
	return FALSE;
}
#endif

#if UE3_RETAIL_NATIVE_LOOKUP
void APawn::StartFalling(INT Iterations, FLOAT remainingTime, FLOAT timeTick, const FVector& Delta,
	const FVector& subLoc, FLOAT FloorDist)
#else
void APawn::StartFalling(INT Iterations, FLOAT remainingTime, FLOAT timeTick, const FVector& Delta, const FVector& subLoc)
#endif
{
	// go into falling physics even though we found a floor
	const FLOAT DesiredDist = Delta.Size();
	const FLOAT ActualDist = (Location - subLoc).Size2D();
	if (DesiredDist == 0.f)
	{
		remainingTime = 0.f;
	}
	else
	{
		remainingTime += timeTick * (1.f - Min(1.f,ActualDist/DesiredDist));
	}
	Velocity.Z = 0.f;
	eventFalling();
	if (Physics == PHYS_Walking)
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		if (!GIsEditor || (GWorld->HasBegunPlay() && GWorld->GetTimeSeconds() >= 1.0f))
		{
			EnterFallingFromWalking(FloorDist);
		}
#else
		if ( !GIsEditor )
		{
			setPhysics(PHYS_Falling); //default behavior if script didn't change physics
		}
		else
		{
			// This is to catch cases where the first frame of PIE is executed, and the
			// level is not yet visible. In those cases, the player will fall out of the
			// world... So, don't set PHYS_Falling straight away.
			if ( GWorld->HasBegunPlay() && (GWorld->GetTimeSeconds() >= 1.f) )
			{
				setPhysics(PHYS_Falling); //default behavior if script didn't change physics
			}
			else
			{
				bForceFloorCheck = TRUE;
			}
		}
#endif
	}
	startNewPhysics(remainingTime,Iterations);
}

void APawn::physFalling(FLOAT deltaTime, INT Iterations)
{
	//bound acceleration, falling object has minimal ability to impact acceleration
	FLOAT BoundSpeed = 0; //Bound final 2d portion of velocity to this if non-zero

	if( Controller )
	{
		Controller->PreAirSteering(deltaTime);
	}

	const UBOOL bDoRootMotion = ConsumeFallingRootMotion(*this, deltaTime);

	FVector RealAcceleration = Acceleration;
	FCheckResult Hit(1.f);

	// test for slope to avoid using air control to climb walls
	FLOAT TickAirControl = AirControl;
	Acceleration.Z = 0.f;
	if( !bDoRootMotion && TickAirControl > 0.05f )
	{
		FVector TestWalk = ( TickAirControl * AccelRate * Acceleration.SafeNormal() + Velocity ) * deltaTime;
		TestWalk.Z = 0.f;
		if(!TestWalk.IsZero())
		{
			FVector ColLocation = CollisionComponent ? Location + CollisionComponent->Translation : Location;
			GWorld->SingleLineCheck( Hit, this, ColLocation + TestWalk, ColLocation, TRACE_World|TRACE_StopAtAnyHit, FVector( CylinderComponent->CollisionRadius, CylinderComponent->CollisionRadius, CylinderComponent->CollisionHeight ) );
			if( Hit.Actor )
			{
				TickAirControl = 0.f;
			}
		}
	}

	if (!bDoRootMotion
#if !UE3_RETAIL_NATIVE_LOOKUP
		&& bLimitFallAccel
#endif
		)
	{
		// Boost maxAccel to increase player's control when falling
		FLOAT	maxAccel		= AccelRate * TickAirControl;
		FVector Velocity2D		= Velocity;
				Velocity2D.Z	= 0.f;
		FLOAT	speed2d			= Velocity2D.Size2D();

		if( (speed2d < 10.f) && (TickAirControl > 0.f) ) //allow initial burst
		{
			maxAccel = maxAccel + (10.f - speed2d)/deltaTime;
		}
		else if( speed2d >= GroundSpeed )
		{
			if( TickAirControl <= 0.05f )
			{
				maxAccel = 1.f;
			}
			else
			{
				BoundSpeed = speed2d;
			}
		}

		if( Acceleration.SizeSquared() > maxAccel * maxAccel )
		{
			Acceleration = Acceleration.SafeNormal();
			Acceleration *= maxAccel;
		}
	}

	if( Controller )
	{
		Controller->PostAirSteering(deltaTime);
	}

	FLOAT remainingTime = deltaTime;
	FLOAT timeTick = 0.1f;
	FVector OldLocation = Location;

	while( (remainingTime > 0.f) && (Iterations < 8) )
	{
		Iterations++;

		if( remainingTime > 0.05f )
		{
			timeTick = Min(0.05f, remainingTime * 0.5f);
		}
		else
		{
			timeTick = remainingTime;
		}

		remainingTime -= timeTick;
		OldLocation = Location;
		bJustTeleported = 0;

		FVector OldVelocity = Velocity;
		Velocity = NewFallVelocity(OldVelocity, Acceleration + FVector(0.f,0.f,GetGravityZ()),timeTick);
		if( Controller && Controller->bNotifyApex && (Velocity.Z <= 0.f) )
		{
			// Just passed jump apex since now going down, so notify controller that this happened
			// Set bJustTeleported to TRUE so we don't stomp on any velocity changes made by game script
			bJustTeleported = TRUE;
			Controller->bNotifyApex = FALSE;
			Controller->NotifyJumpApex();
		}

		if( !bDoRootMotion && BoundSpeed != 0 )
		{
			// using air control, so make sure not exceeding acceptable speed
			FVector Vel2D = Velocity;
			Vel2D.Z = 0;
			if( Vel2D.SizeSquared() > BoundSpeed * BoundSpeed )
			{
				Vel2D = Vel2D.SafeNormal();
				Vel2D = Vel2D * BoundSpeed;
				Vel2D.Z = Velocity.Z;
				Velocity = Vel2D;
			}
		}
		FVector Adjusted = (Velocity + PhysicsVolume->GetZoneVelocityForActor(this)) * timeTick;

#if UE3_RETAIL_NATIVE_LOOKUP
		INT LocalSweepDepth = 0;
		INT* PlayerSweepDepth = GetFallingSweepDepth();
		INT& SweepDepth = PlayerSweepDepth ? *PlayerSweepDepth : LocalSweepDepth;
		const TGuardValue<INT> DepthScope(SweepDepth, SweepDepth + 1);
		constexpr INT MaximumPlayerSweeps = 2;
		const auto PrepareFallingRetry = [&]()
		{
			if (ShouldRetryFallingLanding(Adjusted, Hit))
			{
				bJustTeleported = TRUE;
				Adjusted *= 1.0f - Hit.Time;
				return TRUE;
			}
			return FALSE;
		};
		for (INT Sweep = 0; Sweep < MaximumPlayerSweeps; ++Sweep)
#endif
		{
			GWorld->MoveActor(this, Adjusted, Rotation, MOVE_TraceHitMaterial, Hit);
			if( bDeleteMe )
			{
				return;
			}
			else if ( Physics == PHYS_Swimming ) //just entered water
			{
				remainingTime = remainingTime + timeTick * (1.f - Hit.Time);
				startSwimming(OldLocation, OldVelocity, timeTick, remainingTime, Iterations);
				return;
			}
			else if ( Hit.Time < 1.f )
			{
				if (
#if UE3_RETAIL_NATIVE_LOOKUP
					!PlayerSweepDepth &&
#endif
					Hit.Actor && Hit.Actor->GetAPawn() && (Adjusted.Z > 0.f) && (Hit.Time == 0.f) && (Hit.Normal.Z == 1.f) )
				{
					// used to address pawns getting stuck on each other due to precision issues when Z component of location is far from the origin
					eventStuckOnPawn(Hit.Actor->GetAPawn());
				}
				if (Hit.Normal.Z >= WalkableFloorZ)
				{
#if UE3_RETAIL_NATIVE_LOOKUP
					if (PrepareFallingRetry())
					{
						if (Sweep == 0 && SweepDepth < MaximumPlayerSweeps)
						{
							continue;
						}
						break;
					}
#endif
					remainingTime += timeTick * (1.f - Hit.Time);
					if (!bJustTeleported && (Hit.Time > 0.1f) && (Hit.Time * timeTick > 0.003f) )
						Velocity = (Location - OldLocation)/(timeTick * Hit.Time);
#if UE3_RETAIL_NATIVE_LOOKUP
					ProcessPrimaryLanding(Hit, remainingTime, Iterations);
#else
					processLanded(Hit.Normal, Hit.Actor, remainingTime, Iterations);
#endif
					return;
				}
				else
				{
					if( !RealAcceleration.IsZero() || !Controller || !Controller->AirControlFromWall(timeTick, RealAcceleration) )
					{
						processHitWall(Hit, timeTick);

						// If we've changed physics mode, abort.
						if( bDeleteMe || Physics != PHYS_Falling )
						{
							return;
						}
					}
#if UE3_RETAIL_NATIVE_LOOKUP
					ResolveFallingCeiling(Hit);
#endif
					FVector OldHitNormal = Hit.Normal;
					FVector Delta = CalculateSlopeSlide(Adjusted, Hit);

					if( (Delta | Adjusted) >= 0.f )
					{
#if UE3_RETAIL_NATIVE_LOOKUP
						const UBOOL bHitSecondWall = MoveAlongFallingSurface(Delta, Hit);
#else
						GWorld->MoveActor(this, Delta, Rotation, 0, Hit);
						const UBOOL bHitSecondWall = Hit.Time < 1.0f;
#endif
						if (bHitSecondWall)
						{
							if ( Hit.Normal.Z >= WalkableFloorZ )
							{
#if UE3_RETAIL_NATIVE_LOOKUP
								if (PrepareFallingRetry())
								{
									if (Sweep == 0 && SweepDepth < MaximumPlayerSweeps)
									{
										continue;
									}
									break;
								}
#endif
								remainingTime = 0.f;
								processLanded(Hit.Normal, Hit.Actor, remainingTime, Iterations);
								return;
							}

							processHitWall(Hit, timeTick);

							// If we've changed physics mode, abort.
							if( bDeleteMe || Physics != PHYS_Falling )
							{
								return;
							}

							FVector DesiredDir = Adjusted.SafeNormal();
							TwoWallAdjust(DesiredDir, Delta, Hit.Normal, OldHitNormal, Hit.Time);

							// bDitch=TRUE means that pawn is straddling two slopes, neither of which he can stand on
							UBOOL bDitch = ( (OldHitNormal.Z > 0.f) && (Hit.Normal.Z > 0.f) && (Delta.Z == 0.f) && ((Hit.Normal | OldHitNormal) < 0.f) );
							GWorld->MoveActor(this, Delta, Rotation, 0, Hit);
							if ( bDitch || (Hit.Normal.Z >= WalkableFloorZ) )
							{
								remainingTime = 0.f;
								processLanded(Hit.Normal, Hit.Actor, remainingTime, Iterations);
								return;
							}
						}
					}

					// Rebase XY only after obstruction response; preserve the initial vertical speed.
					const FLOAT OldVelZ = OldVelocity.Z;
					OldVelocity = (Location - OldLocation) / timeTick;
					OldVelocity.Z = OldVelZ;
				}
			}
#if UE3_RETAIL_NATIVE_LOOKUP
			break;
#endif
		}

		if (!bDoRootMotion && !bJustTeleported && Physics != PHYS_None)
		{
			// refine the velocity by figuring out the average actual velocity over the tick, and then the final velocity.
			// This particularly corrects for situations where level geometry affected the fall.
			Velocity = (Location - OldLocation)/timeTick; //actual average velocity
			if( (Velocity.Z < OldVelocity.Z) || (OldVelocity.Z >= 0.f) )
			{
				Velocity = 2.f * Velocity - OldVelocity; //end velocity has 2* accel of avg
			}

			if( Velocity.SizeSquared() > Square(GetTerminalVelocity()) )
			{
				Velocity = Velocity.SafeNormal();
				Velocity *= GetTerminalVelocity();
			}
		}
	}

	if( Controller )
	{
		Controller->PostPhysFalling(deltaTime);
	}

	Acceleration = RealAcceleration;
}
