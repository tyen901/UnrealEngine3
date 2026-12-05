/*=============================================================================
	UnSkelControlSingleBone.cpp: Single-bone skeletal transform controls.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(sizeof(USkelControlSingleBone) == 0xc4);
static_assert(offsetof(USkelControlSingleBone,BoneTranslation) == 0x98);
static_assert(offsetof(USkelControlSingleBone,BoneRotation) == 0xb0);
#endif

IMPLEMENT_CLASS(USkelControlSingleBone)

/*-----------------------------------------------------------------------------
	USkelControlSingleBone
-----------------------------------------------------------------------------*/

void USkelControlSingleBone::GetAffectedBones(INT BoneIndex, USkeletalMeshComponent* SkelComp, TArray<INT>& OutBoneIndices)
{
	check(OutBoneIndices.Num() == 0);
	OutBoneIndices.AddItem(BoneIndex);
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
void USkelControlSingleBone::CalculateNewBoneTransforms(INT BoneIndex,USkeletalMeshComponent* SkelComp,TArray<FSkelControlTransform>& OutBoneTransforms)
{
	FMatrix Bone = SkelComp->SpaceBases(BoneIndex);
	if (bApplyRotation)
	{
		FMatrix ComponentToFrame = SkelComp->CalcComponentToFrameMatrix(BoneIndex,BoneRotationSpace,RotationSpaceBoneName);
		ComponentToFrame.SetOrigin(FVector::ZeroVector);
		const FMatrix FrameToComponent = ComponentToFrame.Inverse();
		const FMatrix RotationInFrame = FRotationMatrix(BoneRotation);
		FMatrix Result = bAddRotation ? Bone * (ComponentToFrame * RotationInFrame * FrameToComponent)
		                              : RotationInFrame * FrameToComponent;
		Result.SetOrigin(Bone.GetOrigin());
		Bone = Result;
	}

	if (bApplyTranslation)
	{
		const FMatrix FrameToComponent = SkelComp->CalcComponentToFrameMatrix(BoneIndex,BoneTranslationSpace,TranslationSpaceBoneName).Inverse();
		if (bAddTranslation)
		{
			Bone.SetOrigin(Bone.GetOrigin() + FVector(FrameToComponent.TransformNormal(BoneTranslation)));
		}
		else
		{
			Bone.SetOrigin(FVector(FrameToComponent.TransformFVector(BoneTranslation)));
		}
	}

	OutBoneTransforms.AddItem(Bone);
}
#else
//
// USkelControlSingleBone::ApplySkelControl
//
void USkelControlSingleBone::CalculateNewBoneTransforms(INT BoneIndex, USkeletalMeshComponent* SkelComp, TArray<FSkelControlTransform>& OutBoneTransforms)
{
	check(OutBoneTransforms.Num() == 0);

	FBoneAtom NewBoneTM = SkelComp->SpaceBases(BoneIndex);

	if( bApplyRotation )
	{
		// SpaceBases are in component space - so we need to calculate the BoneRotationSpace -> Component transform
		FBoneAtom ComponentToFrame = SkelComp->CalcComponentToFrameMatrix(BoneIndex, BoneRotationSpace, RotationSpaceBoneName);
		ComponentToFrame.RemoveScaling();
		ComponentToFrame.SetOrigin( FVector(0.f) );

		FBoneAtom FrameToComponent = ComponentToFrame.InverseSafe();
		FBoneAtom RotInFrame(BoneRotation, FVector::ZeroVector);
	
		// Add to existing rotation
		FBoneAtom RotInComp;
		if( bAddRotation )
		{
			// See if we should remove the mesh rotation from that delta.
			if( bRemoveMeshRotation && BoneRotationSpace == BCS_WorldSpace )
			{
				FBoneAtom MeshRotationActor = FBoneAtom(SkelComp->Rotation, FVector::ZeroVector).Inverse();
				AActor* Owner = SkelComp->GetOwner();
				FBoneAtom ActorToWorld;
				if ( Owner )
				{
					ActorToWorld.SetMatrix(Owner->LocalToWorld());
				}
				else
				{
					ActorToWorld = FBoneAtom::Identity;
				}

				ActorToWorld.RemoveScaling();
				ActorToWorld.SetOrigin( FVector(0.f) );
				RotInFrame = RotInFrame * (ActorToWorld.Inverse() * MeshRotationActor * ActorToWorld);
			}

			RotInComp = NewBoneTM * (ComponentToFrame * RotInFrame * FrameToComponent);
		}
		// Replace current rotation
		else
		{
			RotInComp = RotInFrame * FrameToComponent;
		}
		RotInComp.SetOrigin( NewBoneTM.GetOrigin() );

		NewBoneTM = RotInComp;
	}

	if(bApplyTranslation)
	{
		// We do not remove scaling here - we want to compensate
		FBoneAtom ComponentToFrame = SkelComp->CalcComponentToFrameMatrix(BoneIndex, BoneTranslationSpace, TranslationSpaceBoneName);

		// Add to current transform
		if(bAddTranslation)
		{
			FVector TransInComp = ComponentToFrame.InverseSafe().TransformNormal(BoneTranslation);

			FVector NewOrigin = NewBoneTM.GetOrigin() + TransInComp;
			NewBoneTM.SetOrigin(NewOrigin);
		}
		// Replace current translation
		else
		{
			// Translation in the component reference frame
			FVector TransInComp = ComponentToFrame.InverseSafe().TransformFVector(BoneTranslation);

			NewBoneTM.SetOrigin(TransInComp);
		}
	}

	OutBoneTransforms.AddItem(NewBoneTM);
}

#endif

INT USkelControlSingleBone::GetWidgetCount()
{
	if(bApplyTranslation)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
FSkelControlTransform USkelControlSingleBone::GetWidgetTM(INT WidgetIndex,USkeletalMeshComponent* SkelComp,INT BoneIndex)
{
	const FMatrix FrameToComponent = SkelComp->CalcComponentToFrameMatrix(BoneIndex,BoneTranslationSpace,TranslationSpaceBoneName).Inverse();
	FMatrix WorldFrame = FrameToComponent * SkelComp->LocalToWorld;
	WorldFrame.SetOrigin(FVector(SkelComp->LocalToWorld.TransformFVector(SkelComp->SpaceBases(BoneIndex).GetOrigin())));
	return WorldFrame;
}
#else
FSkelControlTransform USkelControlSingleBone::GetWidgetTM(INT WidgetIndex, USkeletalMeshComponent* SkelComp, INT BoneIndex)
{
	check(WidgetIndex == 0);
	FBoneAtom ComponentToFrame = SkelComp->CalcComponentToFrameMatrix(BoneIndex, BoneTranslationSpace, TranslationSpaceBoneName);
	FBoneAtom LocalToWorld = SkelComp->LocalToWorldBoneAtom;
	FBoneAtom FrameToComponent = ComponentToFrame.InverseSafe() * LocalToWorld;
	FrameToComponent.SetOrigin( LocalToWorld.TransformFVector( SkelComp->SpaceBases(BoneIndex).GetOrigin() ) );

	return FrameToComponent;
}

#endif

void USkelControlSingleBone::HandleWidgetDrag(INT WidgetIndex, const FVector& DragVec)
{
	check(WidgetIndex == 0);
	BoneTranslation += DragVec;
}

#if UE3_RETAIL_TD
namespace UE3::RetailEngine
{
UClass* StaticClassSkelControlSingleBone() { return USkelControlSingleBone::StaticClass(); }
}
#endif
