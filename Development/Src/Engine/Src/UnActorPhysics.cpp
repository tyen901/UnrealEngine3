/*=============================================================================
	UnActorPhysics.cpp: Actor physics dispatch and mode transitions.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

FVector CalcAngularVelocity(const FRotator& OldRotation, const FRotator& NewRotation, FLOAT DeltaTime);

void AActor::execSetPhysics(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(NewPhysics);
	P_FINISH;

	setPhysics(NewPhysics);
}

void AActor::AutonomousPhysics(FLOAT DeltaSeconds)
{
#if UE3_RETAIL_NATIVE_LOOKUP
	if (Physics == PHYS_RigidBody)
#else
	if (Physics == PHYS_RigidBody && Role == ROLE_Authority)
#endif
	{
		return;
	}

	// Match the acceleration precision of a replicated move.
	Acceleration.X = 0.1f * int(10 * Acceleration.X);
	Acceleration.Y = 0.1f * int(10 * Acceleration.Y);
	Acceleration.Z = 0.1f * int(10 * Acceleration.Z);

	if (Physics != PHYS_None)
	{
		performPhysics(DeltaSeconds);
	}
}

FLOAT AActor::GetTerminalVelocity()
{
	const APhysicsVolume* Volume = PhysicsVolume;
	if (!Volume)
	{
		Volume = APhysicsVolume::StaticClass()->GetDefaultObject<APhysicsVolume>();
	}
	return Volume->TerminalVelocity;
}

FLOAT AActor::GetGravityZ()
{
	if ( Physics == PHYS_RigidBody )
	{
		if ( PhysicsVolume )
		{
			return WorldInfo->RBPhysicsGravityScaling * PhysicsVolume->GetVolumeRBGravityZ();
		}
		return WorldInfo->RBPhysicsGravityScaling * GWorld->GetGravityZ();
	}
	else
	{
		if ( PhysicsVolume )
		{
			return PhysicsVolume->GetGravityZ();
		}
		return GWorld->GetGravityZ();
	}
}

void AActor::setPhysics(BYTE NewPhysics, AActor *NewFloor, FVector NewFloorV)
{
	if( Physics == NewPhysics )
	{
		return;
	}

	const BYTE OldPhysics = Physics;

	Physics = NewPhysics;

	if( (Physics == PHYS_Walking) || (Physics == PHYS_None) || (Physics == PHYS_Rotating) || (Physics == PHYS_Spider) )
	{
		if( NewFloor == NULL
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
			|| NewFloor->IgnoreBlockingBy(this)
#endif
			)
		{
			FindBase();
		}
		else if( Base != NewFloor )
		{
			SetBase(NewFloor, NewFloorV);
		}
	}
	else if (Base != NULL
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		&& Physics != PHYS_Interpolating
#endif
		)
	{
		SetBase(NULL);
	}

	if( (Physics == PHYS_None) || (Physics == PHYS_Rotating) )
	{
		Velocity		= FVector(0.f);
		Acceleration	= FVector(0.f);
	}

	if( PhysicsVolume )
	{
		PhysicsVolume->eventPhysicsChangedFor(this);
	}

	if( Physics == PHYS_RigidBody )
	{
		if( CollisionComponent )
		{
			CollisionComponent->SetComponentRBFixed(FALSE);

			CollisionComponent->WakeRigidBody();
		}
	}
	else if( OldPhysics == PHYS_RigidBody )
	{
		if( CollisionComponent )
		{
			CollisionComponent->SetComponentRBFixed(TRUE);
		}
	}
}

void AActor::performPhysics(FLOAT DeltaSeconds)
{
#if !UE3_RETAIL_NATIVE_LOOKUP
	const FVector OldVelocity = Velocity;
#endif

	// make sure we have a valid physicsvolume (level streaming might kill it)
	if (PhysicsVolume == NULL)
	{
		SetZone(FALSE, FALSE);
	}

	switch (Physics)
	{
		case PHYS_None: return;
		case PHYS_Walking: physWalking(DeltaSeconds, 0); break;
		case PHYS_Projectile: physProjectile(DeltaSeconds, 0); break;
		case PHYS_Falling: physFalling(DeltaSeconds, 0); break;
		case PHYS_Rotating: break;
		case PHYS_RigidBody: physRigidBody(DeltaSeconds); break;
		case PHYS_SoftBody: physSoftBody(DeltaSeconds); break;
		case PHYS_Interpolating: physInterpolating(DeltaSeconds); break;
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		case PHYS_Custom: physCustom(DeltaSeconds, 0); break;
#endif
		default:
#if !UE3_RETAIL_NATIVE_LOOKUP
			debugf(NAME_Warning, TEXT("%s has unsupported physics mode %d"), *GetName(), INT(Physics));
#endif
			setPhysics(PHYS_None);
			break;
	}

	if( bDeleteMe )
	{
		return;
	}

#if UE3_RETAIL_NATIVE_LOOKUP
	if (!RotationRate.IsZero() && Physics != PHYS_Interpolating)
	{
		physicsRotation(DeltaSeconds);
	}
#else
	if (!RotationRate.IsZero() && Physics != PHYS_Interpolating && Physics != PHYS_RigidBody)
	{
		physicsRotation(DeltaSeconds, OldVelocity);
	}
#endif

	// allow touched actors to impact physics
	if( PendingTouch )
	{
		PendingTouch->eventPostTouch(this);
		AActor *OldTouch = PendingTouch;
		PendingTouch = PendingTouch->PendingTouch;
		OldTouch->PendingTouch = NULL;
	}
}

#if UE3_RETAIL_NATIVE_LOOKUP
void AActor::physicsRotation(FLOAT DeltaTime)
{
	const FRotator OldRotation = Rotation;
	const FRotator DeltaRotation = RotationRate * DeltaTime;
	FRotator NewRotation = OldRotation;
	if (Physics == PHYS_Rotating)
	{
		NewRotation += DeltaRotation;
	}
	else
	{
		if (DeltaRotation.Yaw != 0 && OldRotation.Yaw != DesiredRotation.Yaw)
		{
			NewRotation.Yaw = fixedTurn(OldRotation.Yaw, DesiredRotation.Yaw, DeltaRotation.Yaw);
		}
		if (DeltaRotation.Pitch != 0 && OldRotation.Pitch != DesiredRotation.Pitch)
		{
			NewRotation.Pitch = fixedTurn(OldRotation.Pitch, DesiredRotation.Pitch, DeltaRotation.Pitch);
		}
		if (DeltaRotation.Roll != 0 && OldRotation.Roll != DesiredRotation.Roll)
		{
			NewRotation.Roll = fixedTurn(OldRotation.Roll, DesiredRotation.Roll, DeltaRotation.Roll);
		}
	}

	if (NewRotation != OldRotation.GetDenormalized())
	{
		FCheckResult Hit(1.f);
		GWorld->MoveActor(this, FVector(0.f), NewRotation, 0, Hit);
	}
	AngularVelocity = CalcAngularVelocity(OldRotation, NewRotation, DeltaTime);
}
#else
void AActor::physicsRotation(FLOAT deltaTime, FVector OldVelocity)
{
	if (deltaTime > 0.0f)
	{
		// Accumulate a desired new rotation.
		FRotator OldRotation = Rotation;
		FRotator NewRotation = Rotation;
		FRotator deltaRotation = RotationRate * deltaTime;

		NewRotation = NewRotation + deltaRotation;

		// Set the new rotation.
		// fixedTurn() returns denormalized results so we must convert Rotation to prevent negative values in Rotation from causing unnecessary MoveActor() calls
		if (NewRotation != Rotation.GetDenormalized())
		{
			FCheckResult Hit(1.f);
			GWorld->MoveActor( this, FVector(0,0,0), NewRotation, 0, Hit );
		}

		AngularVelocity = CalcAngularVelocity(OldRotation, NewRotation, deltaTime);
	}
}
#endif

void AActor::GetNetBuoyancy(FLOAT &NetBuoyancy, FLOAT &NetFluidFriction)
{
}

void AActor::execMoveSmooth( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(Delta);
	P_FINISH;

	bJustTeleported = FALSE;
	*(UBOOL*)Result = moveSmooth(Delta);
}

UBOOL AActor::moveSmooth(FVector const& Delta)
{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// Stock navmesh walking applies replicated displacement directly.
	if( Physics == PHYS_NavMeshWalking )
	{
		Location += Delta;
		return FALSE;
	}
	else
#endif
	{
		FCheckResult Hit(1.f);
		UBOOL didHit = GWorld->MoveActor( this, Delta, Rotation, 0, Hit );
		if (Hit.Time < 1.f)
		{
			FVector GravDir = FVector(0,0,-1);
			FVector DesiredDir = Delta.SafeNormal();

			FLOAT UpDown = GravDir | DesiredDir;
			if ( (Abs(Hit.Normal.Z) < 0.2f) && (UpDown < 0.5f) && (UpDown > -0.2f) )
			{
				stepUp(GravDir, DesiredDir, Delta * (1.f - Hit.Time), Hit);
			}
			else
			{
				FVector Adjusted = (Delta - Hit.Normal * (Delta | Hit.Normal)) * (1.f - Hit.Time);
				if( (Delta | Adjusted) >= 0 )
				{
					FVector OldHitNormal = Hit.Normal;
					DesiredDir = Delta.SafeNormal();
					GWorld->MoveActor(this, Adjusted, Rotation, 0, Hit);
					if (Hit.Time < 1.f)
					{
						SmoothHitWall(Hit.Normal, Hit.Actor);
						TwoWallAdjust(DesiredDir, Adjusted, Hit.Normal, OldHitNormal, Hit.Time);
						GWorld->MoveActor(this, Adjusted, Rotation, 0, Hit);
					}
				}
			}
		}
		return didHit;
	}
}

void AActor::SmoothHitWall(FVector const& HitNormal, AActor *HitActor)
{
	eventHitWall(HitNormal, HitActor, NULL);
}

void AActor::stepUp(const FVector& GravDir, const FVector& DesiredDir, const FVector& Delta, FCheckResult &Hit)
{
	FVector Down = GravDir * UCONST_ACTORMAXSTEPHEIGHT;

	if (Abs(Hit.Normal.Z) < MAXSTEPSIDEZ)
	{
		// step up - treat as vertical wall
		GWorld->MoveActor(this, -1 * Down, Rotation, 0, Hit);
		GWorld->MoveActor(this, Delta, Rotation, 0, Hit);
	}
	else
	{
		 // slide up slope
		FLOAT Dist = Delta.Size();
		GWorld->MoveActor(this, Delta + FVector(0,0,Dist*Hit.Normal.Z), Rotation, 0, Hit);
	}

	if (Hit.Time < 1.f)
	{
		if ( (Abs(Hit.Normal.Z) < MAXSTEPSIDEZ) && (Hit.Time * Delta.SizeSquared() > MINSTEPSIZESQUARED) )
		{
			// try another step
			GWorld->MoveActor(this, Down, Rotation, 0, Hit);
			stepUp(GravDir, DesiredDir, Delta * (1.f - Hit.Time), Hit);
			return;
		}

		// notify script that actor ran into a wall
		processHitWall(Hit);
		if ( Physics == PHYS_Falling )
			return;

		//adjust and try again
		Hit.Normal.Z = 0;	// treat barrier as vertical;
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
	GWorld->MoveActor(this, Down, Rotation, 0, Hit);
}

/**
 * @param Hit Describes the collision.
 * @param TimeSlice Time period for the simulation that produced this hit.  Useful for
 *		  putting Hit.Time in context.  Can be zero in certain situations where it's not appropriate,
 *		  be sure to handle that.
 */
void AActor::processHitWall(FCheckResult const& Hit, FLOAT TimeSlice)
{
	AActor* const HitActor = Hit.Actor;
	if (HitActor != NULL)
	{
		APortalTeleporter* Portal = HitActor->GetAPortalTeleporter();
		if (Portal != NULL && Portal->TransformActor(this))
		{
			return;
		}
		if (!bBlockActors && HitActor->GetAPawn() && !HitActor->IsEncroacher())
		{
			return;
		}
	}
	eventHitWall(Hit.Normal, HitActor, Hit.Component);
}

void AProjectile::processHitWall(FCheckResult const& Hit, FLOAT TimeSlice)
{
	AActor* const HitActor = Hit.Actor;
	if ( HitActor )
	{
		if ( bSwitchToZeroCollision && HitActor->CollisionComponent && !HitActor->CollisionComponent->BlockZeroExtent )
		{
			// ignore hitting walls that don't collide with zero collision projectiles if haven't shrunk yet
			return;
		}
		APortalTeleporter* Portal = HitActor->GetAPortalTeleporter();
		if (Portal != NULL && Portal->TransformActor(this))
		{
			return;
		}
	}
	eventHitWall(Hit.Normal, HitActor, Hit.Component);
}

UBOOL AActor::ShrinkCollision(AActor *HitActor, UPrimitiveComponent* HitComponent, const FVector &StartLocation)
{
	return FALSE;
}

UBOOL AProjectile::ShrinkCollision(AActor *HitActor, UPrimitiveComponent* HitComponent, const FVector &StartLocation)
{
	if ( bSwitchToZeroCollision	)
	{
		bSwitchToZeroCollision = FALSE;
		if ( CylinderComponent
			&& ((CylinderComponent->CollisionHeight != 0.f) || (CylinderComponent->CollisionRadius != 0.f)) )
		{
			FCheckResult Hit(1.f);
			if (GWorld->SinglePointCheck(Hit, StartLocation, FVector(0,0,0), TRACE_AllBlocking | TRACE_StopAtAnyHit  | TRACE_ComplexCollision))
			{
				 // if no hit
				CylinderComponent->SetCylinderSize(0.f,0.f);
				ZeroCollider = HitActor;
				ZeroColliderComponent = HitComponent;
				bCollideComplex = TRUE;
				return TRUE;
			}
		}
	}
	return FALSE;
}

void AProjectile::GrowCollision()
{
	if ( ZeroCollider )
	{
		FCheckResult Hit(1.f);
		AProjectile* DefaultProj = GetClass()->GetDefaultObject<AProjectile>();
		const UCylinderComponent* DefaultCyl = DefaultProj->CylinderComponent;
		check(DefaultCyl != NULL);
		const FLOAT Radius = DefaultCyl->CollisionRadius;
		const FLOAT Height = DefaultCyl->CollisionHeight;
		const FVector Extent(Radius, Radius, Height);
		// Use the CDO's collision mode, not the temporary zero-extent mode.
		const UBOOL bClear = ZeroColliderComponent
			? ZeroColliderComponent->PointCheck(Hit, Location, Extent,
				DefaultProj->bCollideComplex ? TRACE_ComplexCollision : 0)
			: GWorld->BSPPointCheck(Hit, NULL, Location, Extent);
		if (bClear)
		{
			bSwitchToZeroCollision = TRUE;
			ZeroCollider = NULL;
			ZeroColliderComponent = NULL;
			bCollideComplex = DefaultProj->bCollideComplex;
			SetCollisionSize(DefaultCyl->CollisionRadius, DefaultCyl->CollisionHeight);
		}
	}
}

void AActor::processLanded(FVector const& HitNormal, AActor *HitActor, FLOAT remainingTime, INT Iterations)
{
	CheckStillInWorld();

	if ( bDeleteMe )
	{
		return;
	}

	FVector ZoneVel = PhysicsVolume->GetZoneVelocityForActor(this);
	if ( PhysicsVolume->bBounceVelocity && !ZoneVel.IsZero() )
	{
		Velocity = ZoneVel + FVector(0.f, 0.f, 2.f * UCONST_ACTORMAXSTEPHEIGHT);
		return;
	}

	eventLanded(HitNormal, HitActor);
	if ( bDeleteMe )
	{
		return;
	}
	if (Physics == PHYS_Falling)
	{
		setPhysics(PHYS_None, HitActor, HitNormal);
		Velocity = FVector(0,0,0);
	}
	if ( bOrientOnSlope && (Physics == PHYS_None) )
	{
		// rotate properly onto slope
		FCheckResult Hit(1.f);
		FRotator NewRotation = FindSlopeRotation(HitNormal,Rotation);
		GWorld->MoveActor(this, FVector(0,0,0), NewRotation, 0, Hit);
	}
}

void AActor::physFalling(FLOAT deltaTime, INT Iterations)
{
	CheckStillInWorld();

	//bound acceleration, falling object has minimal ability to impact acceleration
	FVector RealAcceleration = Acceleration;
	FCheckResult Hit(1.f);
	FLOAT remainingTime = deltaTime;
	FLOAT timeTick = 0.1f;
	int numBounces = 0;
	GrowCollision();
	FVector OldLocation = Location;

	while ( (remainingTime > 0.f) && (Iterations < 8) )
	{
		Iterations++;
		if (remainingTime > 0.05f)
			timeTick = Min(0.05f, remainingTime * 0.5f);
		else timeTick = remainingTime;

		remainingTime -= timeTick;
		OldLocation = Location;
		bJustTeleported = 0;

		FVector OldVelocity = Velocity;
		FLOAT NetBuoyancy = 0.f;
		FLOAT NetFluidFriction = 0.f;
		GetNetBuoyancy(NetBuoyancy, NetFluidFriction);
		Velocity = OldVelocity * (1.f - NetFluidFriction * timeTick) + Acceleration;
		Velocity.Z += GetGravityZ() * (1.f - NetBuoyancy) * timeTick;

		FVector Adjusted = (Velocity + PhysicsVolume->GetZoneVelocityForActor(this)) * timeTick;

		FVector TmpVelocity = Velocity;

		GWorld->MoveActor(this, Adjusted, Rotation, 0, Hit);

		if (Velocity != TmpVelocity)
		{
			bJustTeleported = TRUE;
		}

		if ( bDeleteMe )
			return;

		// if actor with box collision hit something ,but wants to shrink to zero extent to pass through, then move again
		if ( (Hit.Time < 1.f) && ShrinkCollision(Hit.Actor, Hit.Component, OldLocation) )
		{
			Adjusted = (Velocity + PhysicsVolume->GetZoneVelocityForActor(this)) * timeTick * (1.f - Hit.Time);
			GWorld->MoveActor(this, Adjusted, Rotation, 0, Hit);
			if ( bDeleteMe )
				return;
		}
		if ( Hit.Time < 1.f )
		{
			if (bBounce)
			{
				processHitWall(Hit, timeTick);
				if (bDeleteMe || Physics != PHYS_Falling)
					return;
				else if ( numBounces < 2 )
					remainingTime += timeTick * (1.f - Hit.Time);
				numBounces++;
				bJustTeleported = TRUE; // don't average velocity, since bounced
			}
			else
			{
				if (Hit.Normal.Z >= UCONST_MINFLOORZ)
				{
					// hit the ground
					remainingTime += timeTick * (1.f - Hit.Time);
					if (!bJustTeleported && (Hit.Time > 0.1f) && (Hit.Time * timeTick > 0.003f) )
					{
						Velocity = (Location - OldLocation)/(timeTick * Hit.Time);
					}
					processLanded(Hit.Normal, Hit.Actor, remainingTime, Iterations);
					return;
				}
				else
				{
					// hit a wall
					processHitWall(Hit, timeTick);
					if (bDeleteMe || Physics != PHYS_Falling)
						return;
					FVector OldHitNormal = Hit.Normal;
					FVector Delta = (Adjusted - Hit.Normal * (Adjusted | Hit.Normal)) * (1.f - Hit.Time);
					if( (Delta | Adjusted) >= 0 )
					{
						if ( Delta.Z > 0.f ) // friction slows sliding up slopes
							Delta *= 0.5f;
						GWorld->MoveActor(this, Delta, Rotation, 0, Hit);
						if ( bDeleteMe )
							return;
						if (Hit.Time < 1.f) //hit second wall
						{
							if ( Hit.Normal.Z >= UCONST_MINFLOORZ )
							{
								remainingTime = 0.f;
								processLanded(Hit.Normal, Hit.Actor, remainingTime, Iterations);
								return;
							}
							else
								processHitWall(Hit, timeTick);

							if ( bDeleteMe )
								return;
							FVector DesiredDir = Adjusted.SafeNormal();
							TwoWallAdjust(DesiredDir, Delta, Hit.Normal, OldHitNormal, Hit.Time);
							if ( bDeleteMe )
								return;
							UBOOL bDitch = ( (OldHitNormal.Z > 0) && (Hit.Normal.Z > 0) && (Delta.Z == 0) && ((Hit.Normal | OldHitNormal) < 0) );
							GWorld->MoveActor(this, Delta, Rotation, 0, Hit);
							if ( bDeleteMe )
								return;
							if ( bDitch || (Hit.Normal.Z >= UCONST_MINFLOORZ) )
							{
								remainingTime = 0.f;
								processLanded(Hit.Normal, Hit.Actor, remainingTime, Iterations);
								return;
							}
						}
					}

					// Calculate average velocity based on actual movement after considering collisions
					FLOAT OldVelZ = OldVelocity.Z;
					OldVelocity = (Location - OldLocation)/timeTick;

					// Use average velocity for XY movement (no acceleration except for air control in those axes), but want actual velocity in Z axis
					OldVelocity.Z = OldVelZ;
				}
			}
		}

		if ( !bJustTeleported )
		{
			// refine the velocity by figuring out the average actual velocity over the tick, and then the final velocity.
			// This particularly corrects for situations where level geometry affected the fall.
			Velocity = (Location - OldLocation)/timeTick; //actual average velocity
			if ( (Velocity.Z < OldVelocity.Z) || (OldVelocity.Z >= 0) )
				Velocity = 2.f * Velocity - OldVelocity; //end velocity has 2* accel of avg
			if (Velocity.SizeSquared() > Square(GetTerminalVelocity()))
			{
				Velocity = Velocity.SafeNormal();
				Velocity *= GetTerminalVelocity();
			}
		}
	}

	Acceleration = RealAcceleration;
}

// Ordinary actors stick to the floor without Pawn friction or speed limits.
void AActor::physWalking(FLOAT deltaTime, INT Iterations)
{
	// no z-axis movement while walking
	Acceleration.Z = 0;
	Velocity.Z = 0;

	// do the move
	Velocity += Acceleration * deltaTime;
	AngularVelocity = FVector(0.f);
	FVector Delta = Velocity * deltaTime;
	moveSmooth(Delta);

	// check floor
	FVector GravDir = (GetGravityZ() > 0.f) ? FVector(0.f, 0.f, 1.f) : FVector(0.f, 0.f, -1.f);
	FVector Down = GravDir * (UCONST_ACTORMAXSTEPHEIGHT + MAXSTEPHEIGHTFUDGE);
	FCheckResult Hit(1.f);
	FVector ColLocation = (CollisionComponent != NULL) ? Location + CollisionComponent->Translation : Location;
	GWorld->SingleLineCheck(Hit, this, ColLocation + Down, ColLocation, TRACE_AllBlocking, GetCylinderExtent());
	FLOAT FloorDist = Hit.Time * (UCONST_ACTORMAXSTEPHEIGHT + MAXSTEPHEIGHTFUDGE);
	if (Hit.Normal.Z < UCONST_MINFLOORZ && !Delta.IsNearlyZero() && (Delta | Hit.Normal) < 0)
	{
		// slide down slope
		FVector Slide = FVector(0.f, 0.f, UCONST_ACTORMAXSTEPHEIGHT) - Hit.Normal * (FVector(0.f, 0.f, UCONST_ACTORMAXSTEPHEIGHT) | Hit.Normal);
		GWorld->MoveActor(this, -1 * Slide, Rotation, 0, Hit);
		if (Hit.Actor != Base && Physics == PHYS_Walking)
		{
			SetBase(Hit.Actor, Hit.Normal);
		}
	}
	else if (Hit.Time < 1.f && (Hit.Actor != Base || FloorDist > MAXFLOORDIST))
	{
		// move down to correct position
		GWorld->MoveActor(this, Down, Rotation, 0, Hit);
		if (Hit.Actor != Base && Physics == PHYS_Walking)
		{
			SetBase(Hit.Actor, Hit.Normal);
		}
	}
	else if (FloorDist < MINFLOORDIST)
	{
		// move up to correct position (average of MAXFLOORDIST and MINFLOORDIST above floor)
		GWorld->MoveActor(this, FVector(0.f, 0.f, 0.5f * (MINFLOORDIST + MAXFLOORDIST) - FloorDist), Rotation, 0, Hit);
	}
	else if (Hit.Time >= 1.f || Hit.Normal.Z < UCONST_MINFLOORZ)
	{
		// fall
		eventFalling();
		if (Physics == PHYS_Walking)
		{
			setPhysics(PHYS_Falling); // default if script didn't change physics
		}
	}
}

void AActor::physProjectile( FLOAT DeltaTime, INT Iterations )
{
	CheckStillInWorld();

	FLOAT	RemainingTime	= DeltaTime;
	INT		NumBounces		= 0;
	bJustTeleported			= 0;
	DWORD	MoveFlags		= 0;

	FCheckResult Hit(1.f);
	if( bCollideActors )
	{
		GrowCollision();
	}

	// Apply acceleration
	if( !Acceleration.IsZero() )
	{
		Velocity = Velocity	+ Acceleration * DeltaTime;
		BoundProjectileVelocity();
	}

	while( RemainingTime > 0.f && !bDeleteMe && Physics != PHYS_None )
	{
		Iterations++;

		FVector StartLocation	= Location;
		FLOAT	TimeTick		= RemainingTime;
		FVector Adjusted		= Velocity * TimeTick;
		RemainingTime			= 0.f;
		Hit.Time				= 1.f;

#if !UE3_RETAIL_NATIVE_LOOKUP
		if( bProjectileMoveSingleBlocking )
		{
			MoveFlags |= MOVE_SingleBlocking;
		}
#endif
		GWorld->MoveActor( this, Adjusted, Rotation, MoveFlags, Hit );

		if( bDeleteMe )
		{
			return;
		}

		if( Hit.Time<1.f && !bJustTeleported )
		{
			if( ShrinkCollision(Hit.Actor, Hit.Component, StartLocation) )
			{
				RemainingTime = TimeTick * (1.f - Hit.Time);
			}
			else
			{
				processHitWall(Hit, TimeTick);
				if( bDeleteMe )
				{
					return;
				}
				if( bBounce )
				{
					if( NumBounces < 2 )
					{
						RemainingTime = TimeTick * (1.f - Hit.Time);
					}
					NumBounces++;
					if( Physics == PHYS_Falling )
					{
						physFalling(RemainingTime, Iterations);
						return;
					}
				}
			}
		}
	}
}

void AProjectile::physProjectile(FLOAT DeltaTime, INT Iterations)
{
	Super::physProjectile(DeltaTime, Iterations);

	if (bRotationFollowsVelocity)
	{
		FRotator const NewRot = Velocity.Rotation();
		AngularVelocity = CalcAngularVelocity(Rotation, NewRot, DeltaTime);
		Rotation = NewRot;
	}
}

void AActor::BoundProjectileVelocity()
{
	if ( !Acceleration.IsZero() && (Velocity.SizeSquared() > Acceleration.SizeSquared()) )
	{
		Velocity = Velocity.SafeNormal();
		Velocity *= Acceleration.Size();
	}
}
void AProjectile::BoundProjectileVelocity()
{
#if UE3_RETAIL_NATIVE_LOOKUP
	if (Velocity.SizeSquared() > Square(MaxSpeed))
#else
	if (MaxSpeed > 0.f && Velocity.SizeSquared() > Square(MaxSpeed))
#endif
	{
		Velocity = Velocity.SafeNormal();
		Velocity *= MaxSpeed;

		// bRotationFollowsVelocity implies seeking behavior for accelerating projectiles - don't clear acceleration if seeking
		if ( !bRotationFollowsVelocity )
		{
			// clear acceleration, since have reached max speed
			Acceleration.X = 0.f;
			Acceleration.Y = 0.f;
			Acceleration.Z = 0.f;
		}
	}
}
