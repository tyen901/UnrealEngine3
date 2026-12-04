/*=============================================================================
	UnPhysic.cpp: Actor physics implementation

	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

#include "EngineSequenceClassesProfile.h"
#include "EngineInterpolationClasses.h"
#include "EnginePhysicsClasses.h"

#if 0
	#define DEBUGPHYSONLY(x)		{ ##x }
#else
	#define DEBUGPHYSONLY(x)
#endif

FVector CalcAngularVelocity(FRotator const& OldRot, FRotator const& NewRot, FLOAT DeltaTime);


//======================================================================================
// smooth movement (no real physics)

void AActor::execMoveSmooth( FFrame& Stack, RESULT_DECL )
{
	P_GET_VECTOR(Delta);
	P_FINISH;

	bJustTeleported = 0;
	int didHit = moveSmooth(Delta);

	*(DWORD*)Result = didHit;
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

//======================================================================================

/** Attempts to find a base for this actor; does not modify the actor's base.  HeightBelow is the number of units below center to trace (FindBase uses 8) */
//======================================================================================
FVector AActor::GetAggregateBaseVelocity( AActor* TestBase )
{
	FVector Result(0);

	if( TestBase == NULL )
	{
		TestBase = Base;
	}

	while( TestBase != NULL )
	{
		if( !TestBase->bStatic )
		{
			Result += TestBase->Velocity;
		}
		TestBase = TestBase->Base;
	}

	return Result;
}



static UBOOL IsRigidBodyPhysics(BYTE Physics)
{
	if( Physics == PHYS_RigidBody )
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void APawn::setPhysics(BYTE NewPhysics, AActor* NewFloor, FVector NewFloorV)
{
	// make sure we validate our new floor on initial entry of the walking physics
	if (Physics != PHYS_Walking && NewPhysics == PHYS_Walking)
	{
		bForceFloorCheck = TRUE;
	}

	Super::setPhysics(NewPhysics, NewFloor, NewFloorV);
}
#endif

/* AActor::stepUp() used by MoveSmooth() to move smoothly up steps

*/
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

/*
CanCrouchWalk()
Used by AI to determine if could continue moving forward by crouching
*/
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
	return false;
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
		UCylinderComponent* DefaultCyl = DefaultProj->CylinderComponent;
		if ( DefaultCyl != NULL &&
			// Collide against the component that was hit.  If NULL, assume BSP.
			ZeroColliderComponent
				? ZeroColliderComponent->PointCheck(Hit, Location, FVector(DefaultCyl->CollisionRadius,DefaultCyl->CollisionRadius,DefaultCyl->CollisionHeight), DefaultProj->bCollideComplex ? TRACE_ComplexCollision : 0 )
				: GWorld->BSPPointCheck(Hit, NULL, Location, FVector(DefaultCyl->CollisionRadius,DefaultCyl->CollisionRadius,DefaultCyl->CollisionHeight))
			)
		{
			ZeroCollider = NULL;
			ZeroColliderComponent = NULL;
			bSwitchToZeroCollision = TRUE;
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
	
	DEBUGPHYSONLY(debugf(TEXT("%3.3f [%s] physFlying OriginalMove: %s, Adjusted: %s"), GWorld->GetTimeSeconds(), *GetName(), *(Velocity*deltaTime).ToString(), *Adjusted.ToString());)
	
	FCheckResult Hit(1.f);
	GWorld->MoveActor(this, Adjusted, Rotation, 0, Hit);

	if( Hit.Time < 1.f )
	{
		DEBUGPHYSONLY(debugf(TEXT("-- hit %s"),Hit.Actor != NULL ? *Hit.Actor->GetName() : TEXT("NULL"));)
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
		DEBUGPHYSONLY( debugf(TEXT("%3.3f [%s] physFlying Adjusted velocity to: %s, DeltaMove: %s"), GWorld->GetTimeSeconds(), *GetName(), *Velocity.ToString(), *(Velocity*deltaTime).ToString()); )
	}
}


/** PhysWalking for Actors is a fast mini version of pawn walking physics
 * it doesn't emulate friction, a max speed, or anything
 * all it does is force the object to stick to the ground and climb up/down small steps
 */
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

/* PhysProjectile is tailored for projectiles
*/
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
		//debugf(TEXT("%s has acceleration!"),*GetName());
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
		
		if( bProjectileMoveSingleBlocking )
		{
			MoveFlags |= MOVE_SingleBlocking;
		}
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
	if ( MaxSpeed > 0.f && Velocity.SizeSquared() > MaxSpeed * MaxSpeed )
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

/*
physSpider()

*/
#ifdef __GNUG__
int APawn::checkFloor(FVector Dir, FCheckResult &Hit)
#else
inline int APawn::checkFloor(FVector Dir, FCheckResult &Hit)
#endif
{
	GWorld->SingleLineCheck(Hit, 0, Location - MaxStepHeight * Dir, Location, TRACE_World, GetCylinderExtent());
	if (Hit.Time < 1.f)
	{
		SetBase(Hit.Actor, Hit.Normal);
		return 1;
	}
	return 0;
}

/* findNewFloor()
Helper function used by PHYS_Spider for determining what wall or floor to crawl on
*/
int APawn::findNewFloor(FVector OldLocation, FLOAT deltaTime, FLOAT remainingTime, int Iterations)
{
	//look for floor
	FCheckResult Hit(1.f);
	//debugf("Find new floor for %s", GetFullName());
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

	if ( (Floor | Hit.Normal) < 0.1 )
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
		const FVector newMoveDir = (Delta - Delta.ProjectOnTo(Floor)).SafeNormal() * Dist;
		GWorld->MoveActor(this, newMoveDir, Rotation, 0, Hit);
	}

	if (Hit.Time < 1.f)
	{
		if ( ((Floor | Hit.Normal) < 0.1) && (Hit.Time * Delta.SizeSquared() > MINSTEPSIZESQUARED) )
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

	//-------------------------------------------------------------------------------------------
	//Perform the move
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
		FVector subLoc = Location;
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

/** 
 * Use a movement track to update the current position and rotation.
 * Returns TRUE if actor actual moved, FALSE otherwise.
 */
UBOOL AActor::MoveWithInterpMoveTrack(UInterpTrackMove* MoveTrack, UInterpTrackInstMove* MoveInst, FLOAT CurInterpTime, FLOAT DeltaTime)
{
	FVector		NewPos = Location;
	FRotator	NewRot = Rotation;

	// Is the track enabled?
	UBOOL bIsTrackEnabled = !MoveTrack->IsDisabled();
	UInterpGroupInst* GrInst = Cast<UInterpGroupInst>( MoveInst->GetOuter() );
	if( GrInst != NULL )
	{
		USeqAct_Interp* Seq = Cast<USeqAct_Interp>( GrInst->GetOuter() );
		if( Seq != NULL )
		{
			if( MoveTrack->ActiveCondition == ETAC_GoreEnabled && !Seq->bShouldShowGore ||
				MoveTrack->ActiveCondition == ETAC_GoreDisabled && Seq->bShouldShowGore )
			{
				bIsTrackEnabled = FALSE;
			}
		}
	}


	if( !bIsTrackEnabled )
	{
		CurInterpTime = 0.0f;	
	}

	if (MoveTrack->GetLocationAtTime(MoveInst, CurInterpTime, NewPos, NewRot) == FALSE)
	{
		return FALSE;
	}

	FVector OldLocation = Location;
	FRotator OldRotation = Rotation;

	// Allow subclasses to adjust position
	AdjustInterpTrackMove(NewPos, NewRot, DeltaTime, MoveTrack->RotMode == IMR_Ignore);

	FCheckResult Hit(1.f);
	GWorld->MoveActor(this, NewPos - Location, NewRot, 0, Hit);

//	debugf(TEXT("[%s(%f)] OldLocation %s, NewPos %s, NewLocation %s"), *GetName(), CurInterpTime, *OldLocation.ToString(), *NewPos.ToString(), *Location.ToString());
	// wait until movement is done, now do rotation
	if ( MoveTrack->RotMode == IMR_Ignore )
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		physicsRotation(DeltaTime);
#else
		FVector OldVelocity = Velocity;
		physicsRotation(DeltaTime, OldVelocity);
#endif
	}

	// set velocity for our desired move (so any events that get triggered, such as encroachment, know where we were trying to go)
	if(DeltaTime > KINDA_SMALL_NUMBER)
	{
		Velocity = (Location - OldLocation) / DeltaTime;
		AngularVelocity = CalcAngularVelocity(OldRotation, NewRot, DeltaTime);
	}
	else
	{
		Velocity = FVector(0.f);
		AngularVelocity = FVector(0.f);
	}

	// Did we actually move this frame?
	UBOOL bMovingNow = ((OldRotation != Rotation) || (OldLocation != Location));

	// If based on something - update the RelativeLocation and RelativeRotation so that its still correct with the new position.
	AActor* BaseActor = GetBase();
	if (BaseActor)
	{
		FMatrix BaseTM;
		// Look at bone we are attached to if attached to a skeletal mesh component
		if(BaseSkelComponent)
		{
			INT BoneIndex = BaseSkelComponent->MatchRefBone(BaseBoneName);
			if(BoneIndex != INDEX_NONE)
			{
				BaseTM = BaseSkelComponent->GetBoneMatrix(BoneIndex);
			}
			else
			{
				BaseTM = FRotationTranslationMatrix(BaseActor->Rotation, BaseActor->Location);
			}
		}
		// Not skeletal case - just use actor transform.
		else
		{
			BaseTM = FRotationTranslationMatrix(BaseActor->Rotation, BaseActor->Location);
		}

		FMatrix InvBaseTM = BaseTM.InverseSafe();
		FRotationTranslationMatrix ActorTM(Rotation,Location);

		FMatrix RelTM = ActorTM * InvBaseTM;
		RelativeLocation = RelTM.GetOrigin();
		RelativeRotation = RelTM.Rotator();
	}

	return bMovingNow;
}

/** 
 * Adjust Position/Rotation for Interp Track Move .
 * When Pawn is moving via InterpTrack, adjust Collision Height.
 * And set DesiredRotation to be Rot so that it doesn't keep re-correcting it.
 * If you override this, make sure to call the super or fix up the z position manually.
 */
void APawn::AdjustInterpTrackMove(FVector& Pos, FRotator& Rot, FLOAT DeltaTime, UBOOL bIgnoreRotation)
{
	// if cylinder component exists, adjust up to collision height
	if (CylinderComponent)
	{
		Pos.Z += CylinderComponent->CollisionHeight;

		// Only set rotation if the calling function wanted to
		if (!bIgnoreRotation)
		{
			SetDesiredRotation(Rot, FALSE, FALSE, 0.f);
		}
	}
}
