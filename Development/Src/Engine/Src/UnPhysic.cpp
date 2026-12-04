/*=============================================================================
	UnPhysic.cpp: Actor physics implementation

	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

#include "EngineSequenceClassesProfile.h"
#include "EngineInterpolationClasses.h"
#include "EnginePhysicsClasses.h"

FVector CalcAngularVelocity(FRotator const& OldRot, FRotator const& NewRot, FLOAT DeltaTime);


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
