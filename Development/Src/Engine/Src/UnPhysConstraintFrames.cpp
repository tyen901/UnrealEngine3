/*=============================================================================
	UnPhysConstraintFrames.cpp: Rigid-body constraint reference frames.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EnginePhysicsClasses.h"

#if UE3_RETAIL_NATIVE_LOOKUP
static_assert(offsetof(ARB_ConstraintActor, ConstraintActor1) == 0x1c0);
static_assert(offsetof(ARB_ConstraintActor, ConstraintActor2) == 0x1c4);
static_assert(offsetof(ARB_ConstraintActor, ConstraintSetup) == 0x1c8);
static_assert(offsetof(ARB_ConstraintActor, PulleyPivotActor1) == 0x1d4);
static_assert(offsetof(ARB_ConstraintActor, PulleyPivotActor2) == 0x1d8);
#endif

FMatrix FindBodyMatrix(AActor* Actor, FName BoneName)
{
	if(!Actor)
	{
		return FMatrix::Identity;
	}

	// Jointing to a skeletal mesh component (which isn't using single body physics) - find the bone.
	USkeletalMeshComponent* SkelComp = Cast<USkeletalMeshComponent>(Actor->CollisionComponent);
	if(SkelComp && !SkelComp->bUseSingleBodyPhysics)
	{
		if(BoneName != NAME_None)
		{
			INT BoneIndex = 0;

			if (BoneName != NAME_None)
				BoneIndex = SkelComp->MatchRefBone(BoneName);

			if(BoneIndex != INDEX_NONE)
			{	
				FMatrix BodyTM = SkelComp->GetBoneMatrix(BoneIndex);
				BodyTM.RemoveScaling();
				return BodyTM;
			}
			else
			{
				debugf( TEXT("FindBodyMatrix : Could not find bone '%s'"), *BoneName.ToString() );
				return FMatrix::Identity;
			}
		}
		else
		{
			debugf( TEXT("FindBodyMatrix : Connecting to SkeletalMesh of Actor '%s', but no BoneName specified"), *Actor->GetName() );
			return FMatrix::Identity;
		}
	}
	// Non skeletal (ie single body) case.
	else
	{
		if(Actor->CollisionComponent)
		{
			FMatrix BodyTM = Actor->CollisionComponent->LocalToWorld;
			BodyTM.RemoveScaling();
			return BodyTM;
		}
		else
		{
			debugf( TEXT("FindBodyMatrix : No CollisionComponent for Actor '%s'."), *Actor->GetName() );
			return FMatrix::Identity;
		}
	}
}

/** 
 *	Update the reference frames held inside the ConstraintSetup that indicate the joint location in the reference frame 
 *	of the two connected Actors. You should call this whenever the constraint or either actor moves, or if you change
 *	the connected actors. THis function does nothing though once the joint has bee initialised (InitRBPhys).
 */
void ARB_ConstraintActor::UpdateConstraintFramesFromActor()
{
	check(ConstraintSetup);
	check(ConstraintInstance);

	FMatrix a1TM = FindBodyMatrix(ConstraintActor1, ConstraintSetup->ConstraintBone1);
	a1TM.ScaleTranslation( FVector(U2PScale,U2PScale,U2PScale) );

	FMatrix a2TM = FindBodyMatrix(ConstraintActor2, ConstraintSetup->ConstraintBone2);
	a2TM.ScaleTranslation( FVector(U2PScale,U2PScale,U2PScale) );

	// Calculate position/axis from constraint actor.
	const FRotationMatrix ConMatrix = FRotationMatrix(Rotation);

	// World ref frame
	const FVector wPos = Location * U2PScale;
	const FVector wPri = ConMatrix.GetAxis(0);
	const FVector wOrth = ConMatrix.GetAxis(1);

	if(bUpdateActor1RefFrame)
	{
		const FMatrix a1TMInv = a1TM.Inverse();
		ConstraintSetup->Pos1 = a1TMInv.TransformFVector(wPos);
		ConstraintSetup->PriAxis1 = a1TMInv.TransformNormal(wPri);
		ConstraintSetup->SecAxis1 = a1TMInv.TransformNormal(wOrth);
	}

	if(bUpdateActor2RefFrame)
	{
		const FMatrix a2TMInv = a2TM.Inverse();
		ConstraintSetup->Pos2 = a2TMInv.TransformFVector(wPos);
		ConstraintSetup->PriAxis2 = a2TMInv.TransformNormal(wPri);
		ConstraintSetup->SecAxis2 = a2TMInv.TransformNormal(wOrth);
	}

	if(PulleyPivotActor1)
	{
		ConstraintSetup->PulleyPivot1 = PulleyPivotActor1->Location;
	}

	if(PulleyPivotActor2)
	{
		ConstraintSetup->PulleyPivot2 = PulleyPivotActor2->Location;
	}

	// Update draw component (and hence scene proxy) to reflect new information
	ForceUpdateComponents(FALSE,FALSE);
}
