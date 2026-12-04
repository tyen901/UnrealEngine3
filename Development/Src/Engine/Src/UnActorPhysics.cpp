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
