/*=============================================================================
	UnSkeletalComponentPose.cpp: Component-space pose and controller composition.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "EnginePhysicsClasses.h"
#include "UnAnimTree.h"

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "AnimationEncodingFormat.h"
extern UBOOL GVisualizeSkeletalMeshTickOptimization;
#endif

/**
 * Find the index of bone by name. Looks in the current SkeletalMesh being used by this SkeletalMeshComponent.
 * 
 * @param BoneName Name of bone to look up
 * 
 * @return Index of the named bone in the current SkeletalMesh. Will return INDEX_NONE if bone not found.
 *
 * @see USkeletalMesh::MatchRefBone.
 */
INT USkeletalMeshComponent::MatchRefBone( FName BoneName) const
{
	INT BoneIndex = INDEX_NONE;
	if ( BoneName != NAME_None && SkeletalMesh )
	{
		BoneIndex = SkeletalMesh->MatchRefBone( BoneName );
	}

	return BoneIndex;
}

FVector USkeletalMeshComponent::GetBoneAxis( FName BoneName, BYTE Axis ) const
{
	INT BoneIndex = MatchRefBone(BoneName);
	if (BoneIndex == INDEX_NONE)
	{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		debugf(NAME_Warning, TEXT("USkeletalMeshComponent::execGetBoneAxis : Could not find bone: %s"), *BoneName.ToString());
#endif
		return FVector(0.f, 0.f, 0.f);
	}
	else if (Axis == AXIS_None || Axis == 3 || Axis > 4)
	{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		debugf(NAME_Warning, TEXT("USkeletalMeshComponent::execGetBoneAxis: Invalid axis specified"));
#endif
		return FVector(0.f, 0.f, 0.f);
	}
	else
	{
		INT MatrixAxis;
		if (Axis == AXIS_X)
		{
			MatrixAxis = 0;
		}
		else if (Axis == AXIS_Y)
		{
			MatrixAxis = 1;
		}
		else
		{
			MatrixAxis = 2;
		}
		return GetBoneMatrix(BoneIndex).GetAxis(MatrixAxis).SafeNormal();
	}
}

IMPLEMENT_COMPARE_CONSTREF(BYTE, UnSkeletalComponentPose, { return (A - B); } )

/** Takes sorted array Base and then adds any elements from sorted array Insert which is missing from it, preserving order. */
static void MergeInByteArray(TArray<BYTE>& BaseArray, TArray<BYTE>& InsertArray)
{
	// Then we merge them into the array of required bones.
	INT BaseBonePos = 0;
	INT InsertBonePos = 0;

	// Iterate over each of the bones we need.
	while( InsertBonePos < InsertArray.Num() )
	{
		// Find index of physics bone
		BYTE InsertByte = InsertArray(InsertBonePos);

		// If at end of BaseArray array - just append.
		if( BaseBonePos == BaseArray.Num() )
		{
			BaseArray.AddItem(InsertByte);
			BaseBonePos++;
			InsertBonePos++;
		}
		// If in the middle of BaseArray, merge together.
		else
		{
			// Check that the BaseArray array is strictly increasing, otherwise merge code does not work.
			check( BaseBonePos == 0 || BaseArray(BaseBonePos-1) < BaseArray(BaseBonePos) );

			// Get next required bone index.
			BYTE BaseByte = BaseArray(BaseBonePos);

			// We have a bone in BaseArray not required by Insert. Thats ok - skip.
			if( BaseByte < InsertByte )
			{
				BaseBonePos++;
			}
			// Bone required by Insert is in 
			else if(BaseByte == InsertByte )
			{
				BaseBonePos++;
				InsertBonePos++;
			}
			// Bone required by Insert is missing - insert it now.
			else // BaseByte > InsertByte
			{
				BaseArray.Insert(BaseBonePos);
				BaseArray(BaseBonePos) = InsertByte;

				BaseBonePos++;
				InsertBonePos++;
			}
		}
	}
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)

static_assert(sizeof(USkeletalMeshComponent) == 0x450);
static_assert(offsetof(USkeletalMeshComponent,SpaceBases) == 0x240);
static_assert(offsetof(USkeletalMeshComponent,LocalAtoms) == 0x24c);
static_assert(offsetof(USkeletalMeshComponent,SkelControlIndex) == 0x2b0);
static_assert(offsetof(USkeletalMeshComponent,RootMotionDelta) == 0x3f8);

namespace
{
void ComposeBoneMatrix(TArray<FMatrix>& Bases,const TArray<FMeshBone>& Bones,
	const TArray<FBoneAtom>& Atoms,INT BoneIndex)
{
	const FMatrix Local = Atoms(BoneIndex).ToMatrix();
	Bases(BoneIndex) = BoneIndex == 0 ? Local : Local * Bases(Bones(BoneIndex).ParentIndex);
}

void ApplyBoneScale(FMatrix& Base, FBoneAtom& Atom, FLOAT Scale)
{
	Atom.MultiplyScale(Scale);
	Base = FScaleMatrix(Scale) * Base;
}
}

void USkeletalMeshComponent::ComposeSkeleton(TArray<FBoneAtom>& Atoms,const TArray<BYTE>& Bones)
{
	if (!SkeletalMesh)
	{
		return;
	}

	const UAnimTree* Tree = Cast<UAnimTree>(Animations);
	const UBOOL bRenderedRecently = GWorld->GetTimeSeconds() - LastRenderTime < 1.f;
	const UBOOL bApplyControllers = Tree && !bIgnoreControllers &&
		!(GIsGame && bIgnoreControllersWhenNotRendered && !bRenderedRecently);
	const INT FirstPass = Tree && Tree->PrioritizedSkelBranches.Num() ? 1 : 0;
	const TArray<FMeshBone>& RefBones = SkeletalMesh->RefSkeleton;

	TArray<INT> Affected;
	TArray<FMatrix> Transforms;
	TArray<FLOAT> Scales;

	for (INT Pass = FirstPass; Pass >= 0; --Pass)
	{
		for (INT Index = 0; Index < Bones.Num(); ++Index)
		{
			const INT BoneIndex = Bones(Index);
			if (Tree && Tree->PriorityList.IsValidIndex(BoneIndex) && Tree->PriorityList(BoneIndex) != Pass)
			{
				continue;
			}

			ComposeBoneMatrix(SpaceBases,RefBones,Atoms,BoneIndex);

			if (!bApplyControllers || !SkelControlIndex.Num() || SkelControlIndex(BoneIndex) == MAXBYTE)
			{
				continue;
			}

			for (USkelControlBase* Control = Tree->SkelControlLists(SkelControlIndex(BoneIndex)).ControlHead;
				Control; Control = Control->NextControl)
			{
				if ((!bRenderedRecently && Control->bIgnoreWhenNotRendered) ||
					PredictedLODLevel >= Control->IgnoreAtOrAboveLOD ||
					Control->ControlStrength <= ZERO_ANIMWEIGHT_THRESH)
				{
					continue;
				}

				Affected.Reset();
				Control->GetAffectedBones(BoneIndex,this,Affected);
				if (!Affected.Num())
				{
					continue;
				}

				Transforms.Reset();
				Control->CalculateNewBoneTransforms(BoneIndex,this,Transforms);
				Scales.Reset();
				Control->CalculateNewBoneScales(BoneIndex,this,Scales);
				const FLOAT Alpha = Control->GetControlAlpha();
				if (Alpha <= ZERO_ANIMWEIGHT_THRESH || (!Transforms.Num() && !Scales.Num()))
				{
					continue;
				}

				const UBOOL bFullWeight = Alpha >= (1.f - ZERO_ANIMWEIGHT_THRESH);
				if (Transforms.Num())
				{
					for (INT AffectedIndex = 0; AffectedIndex < Affected.Num(); ++AffectedIndex)
					{
						const INT Bone = Affected(AffectedIndex);
						FMatrix Relative = Transforms(AffectedIndex);
						const INT Parent = RefBones(Bone).ParentIndex;
						if (Bone > 0)
						{
							const INT ControlParent = Affected.FindItemIndex(Parent);
							const FMatrix& ParentTransform = ControlParent == INDEX_NONE ? SpaceBases(Parent) : Transforms(ControlParent);
							Relative = Relative * ParentTransform.Inverse();
						}
						if (bFullWeight)
						{
							Relative.RemoveScaling();
							SpaceBases(Bone) = Bone > 0 ? Relative * SpaceBases(Parent) : Relative;
							Atoms(Bone) = FBoneAtom(FQuat(Relative),Relative.GetOrigin(),1.f);
						}
						else
						{
							Atoms(Bone).Blend(Atoms(Bone),FBoneAtom(Relative),Alpha);
							ComposeBoneMatrix(SpaceBases,RefBones,Atoms,Bone);
						}
					}
				}

				if (Scales.Num())
				{
					for (INT AffectedIndex = 0; AffectedIndex < Affected.Num(); ++AffectedIndex)
					{
						const INT Bone = Affected(AffectedIndex);
						const INT Parent = Bone > 0 ? Affected.FindItemIndex(RefBones(Bone).ParentIndex) : INDEX_NONE;
						const FLOAT ParentScale = Parent == INDEX_NONE ? 1.f : Scales(Parent);
						const FLOAT RelativeScale = ParentScale != 0.f ? Scales(AffectedIndex) / ParentScale : 1.f;
						const FLOAT Scale = bFullWeight ? RelativeScale : Lerp(Atoms(Bone).GetScale(),RelativeScale,Alpha);
						ApplyBoneScale(SpaceBases(Bone),Atoms(Bone),Scale);
					}
				}

				const FLOAT Scale = Lerp(1.f,Control->GetBoneScale(BoneIndex,this),Alpha);
				if (Scale != 1.f)
				{
					ApplyBoneScale(SpaceBases(BoneIndex),Atoms(BoneIndex),Scale);
				}

				for (INT Bone = Affected(0) + 1; Bone < BoneIndex; ++Bone)
				{
					if (!Affected.ContainsItem(Bone))
					{
						ComposeBoneMatrix(SpaceBases,RefBones,Atoms,Bone);
					}
				}
			}
		}
	}
}
void USkeletalMeshComponent::RecalcRequiredBones(INT LODIndex)
{
	RequiredBones = SkeletalMesh->LODModels(LODIndex).RequiredBones;

	if (SkeletalMesh->SkelMirrorTable.Num() == LocalAtoms.Num())
	{
		TArray<BYTE> MirroredBones;
		MirroredBones.Add(RequiredBones.Num());
		for (INT Index = 0; Index < RequiredBones.Num(); ++Index)
		{
			MirroredBones(Index) = SkeletalMesh->SkelMirrorTable(RequiredBones(Index)).SourceIndex;
		}
		Sort<USE_COMPARE_CONSTREF(BYTE,UnSkeletalComponentPose)>(MirroredBones.GetData(),MirroredBones.Num());
		MergeInByteArray(RequiredBones,MirroredBones);
	}

	if (PhysicsAsset)
	{
		TArray<BYTE> PhysicsBones;
		for (INT Index = 0; Index < PhysicsAsset->BodySetup.Num(); ++Index)
		{
			const INT Bone = SkeletalMesh->MatchRefBone(PhysicsAsset->BodySetup(Index)->BoneName);
			if (Bone != INDEX_NONE)
			{
				PhysicsBones.AddItem(Bone);
			}
		}
		Sort<USE_COMPARE_CONSTREF(BYTE,UnSkeletalComponentPose)>(PhysicsBones.GetData(),PhysicsBones.Num());
		MergeInByteArray(RequiredBones,PhysicsBones);
	}

	if (SkeletalMesh->PerPolyCollisionBones.Num())
	{
		TArray<BYTE> CollisionBones;
		for (INT Index = 0; Index < SkeletalMesh->PerPolyCollisionBones.Num(); ++Index)
		{
			const INT Bone = SkeletalMesh->MatchRefBone(SkeletalMesh->PerPolyCollisionBones(Index));
			if (Bone != INDEX_NONE)
			{
				CollisionBones.AddItem(Bone);
			}
		}
		Sort<USE_COMPARE_CONSTREF(BYTE,UnSkeletalComponentPose)>(CollisionBones.GetData(),CollisionBones.Num());
		MergeInByteArray(RequiredBones,CollisionBones);
	}

	UAnimNode::EnsureParentsPresent(RequiredBones,SkeletalMesh);
}

void USkeletalMeshComponent::UpdateSkelPose(FLOAT DeltaTime,UBOOL bTickFaceFX)
{
	if (!SkeletalMesh)
	{
		return;
	}

	const INT BoneCount = SkeletalMesh->RefSkeleton.Num();
	const UBOOL bOldIgnoreControllers = bIgnoreControllers;
	if (SpaceBases.Num() != BoneCount)
	{
		SpaceBases.Empty(BoneCount);
		SpaceBases.Add(BoneCount);
		bIgnoreControllers = TRUE;
	}
	if (LocalAtoms.Num() != BoneCount)
	{
		LocalAtoms.Empty(BoneCount);
		LocalAtoms.Add(BoneCount);
	}
	if (!SpaceBases.Num())
	{
		bIgnoreControllers = bOldIgnoreControllers;
		return;
	}

	const UBOOL bRenderedRecently = GWorld->GetTimeSeconds() - LastRenderTime < 1.f;
	const UBOOL bDisableKinematicUpdate = MinDistFactorForKinematicUpdate > 0.f &&
		(MaxDistanceFactor < MinDistFactorForKinematicUpdate || !bRenderedRecently);
	const UBOOL bJustEnabledKinematicUpdate = bNotUpdatingKinematicDueToDistance && !bDisableKinematicUpdate;
	if (bNotUpdatingKinematicDueToDistance != bDisableKinematicUpdate)
	{
		bNotUpdatingKinematicDueToDistance = bDisableKinematicUpdate;
		SetBlockRigidBody(BlockRigidBody);
	}

	if (!bRequiredBonesUpToDate)
	{
		RecalcRequiredBones(PredictedLODLevel);
		bRequiredBonesUpToDate = TRUE;
	}
	if (bSkipAllUpdateWhenPhysicsAsleep && FramesPhysicsAsleep > 5)
	{
		return;
	}

	FBoneAtom ExtractedRootMotion = FBoneAtom::Identity;
	INT bHasRootMotion = FALSE;
	if (Animations && !bForceRefpose)
	{
		FMemMark Mark(GMainThreadMemStack);
		FBoneAtomArray EvaluationAtoms(LocalAtoms);
		FCurveKeyArray CurveKeys;
		++CachedAtomsTag;
		Animations->GetBoneAtoms(EvaluationAtoms,RequiredBones,ExtractedRootMotion,bHasRootMotion,CurveKeys);
		LocalAtoms = EvaluationAtoms;
	}
	else
	{
		UAnimNode::FillWithRefPose(LocalAtoms,RequiredBones,SkeletalMesh->RefSkeleton);
	}

	ProcessRootMotion(DeltaTime,ExtractedRootMotion,bHasRootMotion);
	if (bForceDiscardRootMotion)
	{
		LocalAtoms(0).SetTranslation(FVector::ZeroVector);
		LocalAtoms(0).SetRotation(FQuat::Identity);
	}
	RootBoneTranslation = LocalAtoms(0).GetTranslation() - SkeletalMesh->RefSkeleton(0).BonePos.Position;
	UpdateActiveMorphs();
	if (SkeletalMesh->FaceFXAsset)
	{
		UpdateFaceFX(LocalAtoms,bTickFaceFX);
	}
	ComposeSkeleton(LocalAtoms,RequiredBones);

	if (bJustEnabledKinematicUpdate)
	{
		UpdateRBBonesFromSpaceBases(LocalToWorld,TRUE,TRUE);
	}
	if (PhysicsAssetInstance && bUpdateJointsFromAnimation)
	{
		UpdateRBJointMotors();
	}
	bHasHadPhysicsBlendedIn = FALSE;
	bIgnoreControllers = bOldIgnoreControllers;
}


void USkeletalMeshComponent::InitSkelControls()
{
	SkelControlIndex.Reset();
	UAnimTree* const Tree = Cast<UAnimTree>(Animations);
	if (!SkeletalMesh || !Tree || !Tree->SkelControlLists.Num())
	{
		return;
	}

	const INT BoneCount = SkeletalMesh->RefSkeleton.Num();
	SkelControlIndex.Add(BoneCount);
	appMemset(SkelControlIndex.GetData(),MAXBYTE,BoneCount);
	for (INT ControlIndex = 0; ControlIndex < Tree->SkelControlLists.Num(); ++ControlIndex)
	{
		const INT Bone = SkeletalMesh->MatchRefBone(Tree->SkelControlLists(ControlIndex).BoneName);
		if (Bone != INDEX_NONE && SkelControlIndex(Bone) == MAXBYTE)
		{
			SkelControlIndex(Bone) = ControlIndex;
		}
	}
}

void USkeletalMeshComponent::BuildPrioritizedBranchList(TArray<BYTE>& PriorityList)
{
	if (!SkeletalMesh || !Animations)
	{
		return;
	}

	const UAnimTree* const Tree = Cast<UAnimTree>(Animations);
	if (!Tree)
	{
		return;
	}

	const TArray<FMeshBone>& RefBones = SkeletalMesh->RefSkeleton;
	PriorityList.Empty();
	PriorityList.AddZeroed(RefBones.Num());
	for (INT Index = 0; Index < Tree->PrioritizedSkelBranches.Num(); ++Index)
	{
		const FName Name = Tree->PrioritizedSkelBranches(Index);
		const INT Branch = Name != NAME_None ? SkeletalMesh->MatchRefBone(Name) : INDEX_NONE;
		if (Branch == INDEX_NONE)
		{
			continue;
		}

		INT Parent = Branch;
		do
		{
			PriorityList(Parent) = 1;
			if (Parent == 0)
			{
				break;
			}
			Parent = RefBones(Parent).ParentIndex;
		}
		while (TRUE);

		for (INT Child = Branch + 1; Child < RefBones.Num() && RefBones(Child).ParentIndex >= Branch; ++Child)
		{
			PriorityList(Child) = 1;
		}
	}
}

FMatrix USkeletalMeshComponent::CalcComponentToFrameMatrix(INT BoneIndex,BYTE Space,FName OtherBoneName)
{
	FMatrix Frame;
	switch (Space)
	{
	case BCS_WorldSpace:
		Frame = LocalToWorld;
		break;
	case BCS_ActorSpace:
		Frame = Owner ? LocalToWorld * Owner->LocalToWorld().Inverse() : LocalToWorld;
		break;
	case BCS_ParentBoneSpace:
		Frame = BoneIndex > 0 ? SpaceBases(SkeletalMesh->RefSkeleton(BoneIndex).ParentIndex).Inverse() : FMatrix::Identity;
		break;
	case BCS_BoneSpace:
		Frame = SpaceBases(BoneIndex).Inverse();
		break;
	case BCS_OtherBoneSpace:
		{
			const INT OtherBone = MatchRefBone(OtherBoneName);
			Frame = OtherBone == INDEX_NONE ? FMatrix::Identity : SpaceBases(OtherBone).Inverse();
		}
		break;
	case BCS_ComponentSpace:
	default:
		Frame = FMatrix::Identity;
		break;
	}
	Frame.RemoveScaling();
	return Frame;
}




void USkeletalMeshComponent::TickSkelControls(FLOAT DeltaSeconds)
{
	const UBOOL bRecentlyRendered = GWorld->GetTimeSeconds() - LastRenderTime < 1.f;
	const UAnimTree* const Tree = Cast<UAnimTree>(Animations);
	if (!Tree)
	{
		return;
	}

	for (INT Index = 0; Index < Tree->SkelControlLists.Num(); ++Index)
	{
		for (USkelControlBase* Control = Tree->SkelControlLists(Index).ControlHead; Control; Control = Control->NextControl)
		{
			if (Control->ControlTickTag != TickTag && (bRecentlyRendered || !Control->bIgnoreWhenNotRendered))
			{
				Control->ControlTickTag = TickTag;
				Control->TickSkelControl(DeltaSeconds,this);
			}
		}
	}
}

#else
TArray<INT>				AffectedBones;
TArray<FBoneAtom>	NewBoneTransforms;
TArray<FLOAT>			NewBoneScales;

void USkeletalMeshComponent::ApplyControllersForBoneIndex(INT BoneIndex, UBOOL bPrePhysControls, UBOOL bPostPhysControls, const UAnimTree* Tree, UBOOL bRenderedRecently, const BYTE* BoneProcessed)
{
	checkSlow(Tree);

	TArray<BYTE>& ControlIndexMap = (!bPrePhysControls && bPostPhysControls) ? PostPhysSkelControlIndex : SkelControlIndex;

	// Temp relative transform
	FBoneAtom RelativeTransform;

	// If the ControlIndex array is not empty, and we have controllers for this bone, apply it now.
	if( (ControlIndexMap.Num() > 0) && (ControlIndexMap(BoneIndex) != 255) )
	{
		const INT ControlIndex = ControlIndexMap(BoneIndex);
		check( ControlIndex < Tree->SkelControlLists.Num() );

		// Iterate over linked list of controls, calculate desired transforms for each.
		USkelControlBase* Control = Tree->SkelControlLists(ControlIndex).ControlHead;
		while( Control )
		{
			FLOAT const ControlWeight = Control->bControlledByAnimMetada ? Control->ControlStrength * Control->GetControlMetadataWeight() :  Control->ControlStrength;
			UBOOL bCorrectPhysPhase = (Control->bPostPhysicsController == bPostPhysControls) || (!Control->bPostPhysicsController == bPrePhysControls);

			// If rendered recently (or we don't care), at a high enough LOD level, have some weight, and are correctly pre/post physics - process control!
			if( (bRenderedRecently || !Control->bIgnoreWhenNotRendered) && (PredictedLODLevel < Control->IgnoreAtOrAboveLOD) && (ControlWeight > ZERO_ANIMWEIGHT_THRESH) && bCorrectPhysPhase )
			{
				SCOPE_CYCLE_COUNTER(STAT_SkelControl);

				AffectedBones.Reset();
				Control->GetAffectedBones(BoneIndex, this, AffectedBones);

				// Do nothing if we are not going to affect any bones.
				if( AffectedBones.Num() > 0 )
				{
					NewBoneTransforms.Reset();
					Control->CalculateNewBoneTransforms(BoneIndex, this, NewBoneTransforms);
					UBOOL const bTransformingAffectedBones = (NewBoneTransforms.Num() > 0);

#if !FINAL_RELEASE && !SHIPPING_PC_GAME
					if (bTransformingAffectedBones)
					{
						for(INT AffectedIdx=0; AffectedIdx<AffectedBones.Num(); AffectedIdx++)
						{
							const INT AffectedBoneIndex	= AffectedBones(AffectedIdx);
							// Verify that bone controllers are not propagating NaNs.
							if( NewBoneTransforms.IsValidIndex(AffectedIdx) && NewBoneTransforms(AffectedIdx).ContainsNaN() )
							{
								FBoneAtom& TM = NewBoneTransforms(AffectedIdx);

								debugf(TEXT("(ComposeSkeleton) Bad NewBoneTransforms - BoneController: %s (%s), SkelMesh: %s, AffectedIdx: %d, BoneIndex: %d, BoneName: %s"), 
									*Control->GetClass()->GetFName().ToString(), *Control->ControlName.ToString(), *SkeletalMesh->GetName(), 
									AffectedIdx, AffectedBoneIndex, *SkeletalMesh->RefSkeleton(AffectedBoneIndex).Name.ToString());
								TM.DebugPrint();
#if !CONSOLE
								ensure(!TM.ContainsNaN());
#endif

								TM.SetIdentity();
							}
							else if(!NewBoneTransforms.IsValidIndex(AffectedIdx))
							{
								debugf(NAME_Warning,TEXT("Invalid NewBoneTransforms index: %d, BoneController: %s (%s), SkelMesh: %s, BoneIndex: %d, BoneName: %s"),AffectedIdx,*Control->GetClass()->GetFName().ToString(), *Control->ControlName.ToString(),*SkeletalMesh->GetName(),AffectedBoneIndex,*SkeletalMesh->RefSkeleton(AffectedBoneIndex).Name.ToString());
							}
						}
					}
#endif

					NewBoneScales.Reset();
					Control->CalculateNewBoneScales(BoneIndex, this, NewBoneScales);
					UBOOL const bScalingAffectedBones = (NewBoneScales.Num() > 0);

					// Get Alpha for this control. CalculateNewBoneTransforms() may have changed it.
					FLOAT const ControlAlpha = AlphaToBlendType(Control->GetControlAlpha(), Control->BlendType);

					// This allows the SkelControl to do nothing, by returning empty arrays.
					// ControlAlpha can also return 0 to skip applying the controller.
					if( ControlAlpha > ZERO_ANIMWEIGHT_THRESH && (bTransformingAffectedBones || bScalingAffectedBones) )
					{
						// handle skelcontrol pos/rot modifications to bones
						if (bTransformingAffectedBones)
						{
							check( AffectedBones.Num() == NewBoneTransforms.Num() );

							FBoneAtom Parent;
							// Now handle blending control output into skeleton.
							// We basically have to turn each transform back into a local-space FBoneAtom, interpolate between the current FBoneAtom
							// for this bone, then do the regular 'relative to parent' blend maths.

							for(INT AffectedIdx=0; AffectedIdx<AffectedBones.Num(); AffectedIdx++)
							{
								const INT AffectedBoneIndex	= AffectedBones(AffectedIdx);
								const INT ParentIndex		= SkeletalMesh->RefSkeleton(AffectedBoneIndex).ParentIndex;

								// Calculate transform of parent bone
								if( AffectedBoneIndex > 0 )
								{
									// If the parent of this bone is another one affected by this controller,
									// we want to use the new parent transform from the controller as the basis for the relative-space animation atom.
									// If not, use the current SpaceBase matrix for the parent.
									const INT NewBoneTransformIndex = AffectedBones.FindItemIndex(ParentIndex);
									if( NewBoneTransformIndex == INDEX_NONE )
									{
										Parent = SpaceBases(ParentIndex);
									}
									else
									{
										Parent = NewBoneTransforms(NewBoneTransformIndex);
									}
								}
								else
								{
									Parent = FBoneAtom::Identity;
								}


								// Then work out relative transform, and convert to FBoneAtom.
								RelativeTransform = NewBoneTransforms(AffectedIdx) * Parent.InverseSafe();
								// The above code basically inverts any scale parent has
								// For example if parent had scale of 0.5, this will add this bone to have 2, so that the result stays 1. 
								// so copy back original LocalAtoms value to preserve previous scale
								// this section of code is only to get translation, so reserving previous LocalAtoms scale should be fine
								RelativeTransform.SetScale(LocalAtoms(AffectedBoneIndex).GetScale());
								checkSlow(RelativeTransform.IsRotationNormalized());
								checkSlow(!RelativeTransform.ContainsNaN());

								// faster version when we don't need to blend. Copy results directly
								if( ControlAlpha >= (1.f - ZERO_ANIMWEIGHT_THRESH) )
								{
									// We can't just assign NewBoneTransforms to SpaceBases, because we want to inherit scaling from parents.
									if( AffectedBoneIndex > 0 )
									{
										SpaceBases(AffectedBoneIndex) = RelativeTransform * SpaceBases(ParentIndex);
										checkSlow(SpaceBases(AffectedBoneIndex).IsRotationNormalized());
									}
									else
									{
										SpaceBases(AffectedBoneIndex) = RelativeTransform;
									}

									LocalAtoms(AffectedBoneIndex) = RelativeTransform;
								}
								else
								{
									// Set the new FBoneAtom to be a blend between the current one, and the one from the controller.
									LocalAtoms(AffectedBoneIndex).Blend(LocalAtoms(AffectedBoneIndex), RelativeTransform, ControlAlpha);
#ifdef _DEBUG
									// Check that all bone atoms coming from animation are normalized
									check( LocalAtoms(AffectedBoneIndex).IsRotationNormalized() );
									check( !LocalAtoms(AffectedBoneIndex).ContainsNaN() );
#endif

									// Then do usual hierarchical blending stuff (just like in ComposeSkeleton).
									if( AffectedBoneIndex > 0 )
									{
										SpaceBases(AffectedBoneIndex) = LocalAtoms(AffectedBoneIndex) * SpaceBases(ParentIndex);
									}
									else
									{
										SpaceBases(0) = LocalAtoms(0);
									}
								}
#ifdef _DEBUG
								// Check that all bone atoms coming from animation are normalized
								checkSlow( LocalAtoms(AffectedBoneIndex).IsRotationNormalized() );
								checkSlow( SpaceBases(AffectedBoneIndex).IsRotationNormalized() );

								checkSlow( !LocalAtoms(AffectedBoneIndex).ContainsNaN() );
								checkSlow( !SpaceBases(AffectedBoneIndex).ContainsNaN() );
#endif
							}
						}

						// handle scaling separately for now.  loops through affected bones again, but
						// should be a rarely used code path
						if (bScalingAffectedBones)
						{
							check( AffectedBones.Num() == NewBoneScales.Num() );

							for(INT AffectedIdx=0; AffectedIdx<AffectedBones.Num(); AffectedIdx++)
							{
								const INT AffectedBoneIndex	= AffectedBones(AffectedIdx);
								const INT ParentIndex		= SkeletalMesh->RefSkeleton(AffectedBoneIndex).ParentIndex;

								FLOAT ParentScale = 1.f;
								{
									if( AffectedBoneIndex > 0 )
									{
										// If the parent of this bone is another one affected by this controller,
										// we want to use the new parent transform from the controller as the basis for the relative-space animation atom.
										// If not, use the current SpaceBase matrix for the parent.
										const INT ParentBoneIndex = AffectedBones.FindItemIndex(ParentIndex);
										if( ParentBoneIndex != INDEX_NONE )
										{
											ParentScale = NewBoneScales(ParentBoneIndex);
										}
									}
								}

								FLOAT FinalScale, FinalRelScale;
								if( ControlAlpha >= (1.f - ZERO_ANIMWEIGHT_THRESH) )
								{
									// faster version when we don't need to blend. Copy results directly
									FinalScale = NewBoneScales(AffectedIdx);
									FinalRelScale = (ParentScale == 0.f) ? 1.f : FinalScale / ParentScale;
								}
								else
								{
									// else, need to blend.  Just doing lerp here for now, instead of pushing through 
									// the FBoneAtom.Blend() call.
									FLOAT const RelScale = (ParentScale == 0.f) ? 1.f : NewBoneScales(AffectedIdx) / ParentScale;
									FinalRelScale = Lerp(LocalAtoms(AffectedBoneIndex).GetScale(), RelScale, ControlAlpha);
									FinalScale = FinalRelScale * ParentScale;
								}

								// apply the scaling
								LocalAtoms(AffectedBoneIndex).MultiplyScale(FinalRelScale);
								SpaceBases(AffectedBoneIndex).MultiplyScale(FinalRelScale);
							}
						}

						FLOAT const BoneScale = Lerp(1.f, Control->GetBoneScale(BoneIndex, this), ControlAlpha);

						// Apply bone scaling.
						if( BoneScale != 1.f )
						{
							LocalAtoms(BoneIndex).MultiplyScale(BoneScale);
							SpaceBases(BoneIndex).MultiplyScale(BoneScale);
						}

						// Find the earliest bone in bones array affected by this controller. 
						// Because parents are always before children in AffectedBones, this will always be the first element.
						if ((BoneProcessed != NULL) && (AffectedBones.Num() > 1))
						{
							// For any bones between that bone and the one we updated, that was not affected by the bone controller, we need to refresh it.
							for(INT UpdateBoneIndex = AffectedBones(0) + 1; UpdateBoneIndex < BoneIndex; UpdateBoneIndex++)
							{
								if( BoneProcessed[UpdateBoneIndex] && !AffectedBones.ContainsItem(UpdateBoneIndex) )
								{
									SpaceBases(UpdateBoneIndex) = LocalAtoms(UpdateBoneIndex);
									const INT UpdateParentIndex = SkeletalMesh->RefSkeleton(UpdateBoneIndex).ParentIndex;
									SpaceBases(UpdateBoneIndex) *= SpaceBases(UpdateParentIndex);
									checkSlow( SpaceBases(UpdateBoneIndex).IsRotationNormalized() );
									checkSlow( !SpaceBases(UpdateBoneIndex).ContainsNaN() );
								}
							}
						}
					}
				} // if ((BoneProcessed != NULL) && (AffectedBones.Num() > 1))
			} // if( Control->ControlStrength > KINDA_SMALL_NUMBER )

			Control = Control->NextControl;
		}
	}
}


/**
 * Take the LocalAtoms array (translation vector, rotation quaternion and scale vector) and update the array of component-space bone transformation matrices (SpaceBases).
 * It will work down hierarchy multiplying the component-space transform of the parent by the relative transform of the child.
 * This code also applies any per-bone rotators etc. as part of the composition process
 */
void USkeletalMeshComponent::ComposeSkeleton()
{
	SCOPE_CYCLE_COUNTER(STAT_SkelComposeTime);

	if( !SkeletalMesh )
	{
		return;
	}

	PREFETCH(SkeletalMesh->RefSkeleton.GetTypedData());

	// See if we need to refresh required bones array for multi-pass compose.
	if( bUpdateComposeSkeletonPasses )
	{
		BuildComposeSkeletonPasses();
		bUpdateComposeSkeletonPasses = FALSE;
	}

	check( SkeletalMesh->RefSkeleton.Num() == LocalAtoms.Num() );
	check( SkeletalMesh->RefSkeleton.Num() == SpaceBases.Num() );
	check( SkeletalMesh->RefSkeleton.Num() == BoneVisibilityStates.Num() );

	const UAnimTree* Tree = Cast<UAnimTree>(Animations);

	const INT NumBones = LocalAtoms.Num();

	/** Keep track of which bones have been processed for fast look up */
	BYTE BoneProcessed[MAX_BONES];
	appMemzero(BoneProcessed, NumBones * sizeof(BYTE));

	// Cache this once
	AWorldInfo* WorldInfo = GWorld->GetWorldInfo();

	// If bIgnoreControllersWhenNotRendered is true, set bForceIgnore if the Owner has not been drawn recently.
	const UBOOL bRenderedRecently	= (GIsGame && bRecentlyRendered) || GIsEditor;
	const UBOOL bForceIgnore		= GIsGame && bIgnoreControllersWhenNotRendered && !bRenderedRecently;

// 	debugf(TEXT("(ComposeSkeleton) [%3.3f] SkelMesh: %s"), GWorld->GetWorldInfo()->TimeSeconds, *SkeletalMesh->GetName());

	// Special case here - if we have no physics, or are in editor (not PIE), update pre _and_ post phys controls now, because BlendInPhysics won't be run
	UBOOL bDoPostPhysControls = ( !DoesBlendPhysics() ) || (GIsEditor && !GIsGame);

	UBOOL bApplyControllers = Tree && !bIgnoreControllers && !bForceIgnore;

	// Build in 3 passes.
	FBoneAtom* LocalTransformsData = LocalAtoms.GetTypedData(); 
	FBoneAtom* SpaceBasesData = SpaceBases.GetTypedData();
	for(INT i=0; i<ComposeOrderedRequiredBones.Num(); i++)
	{
		const INT BoneIndex = ComposeOrderedRequiredBones(i);
		PREFETCH(SpaceBasesData + BoneIndex);

		// Mark bone as processed
		BoneProcessed[BoneIndex] = 1;

		if( BoneIndex != 0 )
		{
			// For all bones below the root, final component-space transform is relative transform * component-space transform of parent.
			const INT ParentIndex = SkeletalMesh->RefSkeleton(BoneIndex).ParentIndex;
			PREFETCH(SpaceBasesData + ParentIndex);

			// Check the precondition that Parents occur before Children in the RequiredBones array.
			checkSlow(BoneProcessed[ParentIndex] == 1);

			FBoneAtom::Multiply(SpaceBasesData + BoneIndex, LocalTransformsData + BoneIndex, SpaceBasesData + ParentIndex);
		}
		else
		{
			// For root bone, just read bone atom as component-space transform.
			SpaceBases(0) = LocalAtoms(0);
		}

		// If we have an AnimTree, and we are not ignoring controllers, apply any SkelControls in the tree now.
		if( bApplyControllers )
		{
			ApplyControllersForBoneIndex(BoneIndex, TRUE, bDoPostPhysControls, Tree, bRenderedRecently, BoneProcessed);
		}

		checkSlow( SpaceBases(BoneIndex).IsRotationNormalized() );
		checkSlow( !SpaceBases(BoneIndex).ContainsNaN() );
	}
}


/** 
 *	Iterate over all SkelControls in the AnimTree (Animations) calling InitSkelControl. 
 *	Also sets up the SkelControlIndex array indicating which SkelControl to apply when we reach certain bones.
 */
void USkeletalMeshComponent::InitSkelControls()
{
	// Initialize the SkelControls and the SkelControlIndex array.
	SkelControlIndex.Reset();
	PostPhysSkelControlIndex.Reset();
	SkelControlTickArray.Reset();

	UAnimTree* Tree = Cast<UAnimTree>(Animations);
	if(SkeletalMesh && Tree && Tree->SkelControlLists.Num() > 0)
	{
		INT NumBones = SkeletalMesh->RefSkeleton.Num();

		// Allocate SkelControlIndex array and initialize all elements to '255' - which indicates 'no control'.
		SkelControlIndex.Add(NumBones);
		appMemset( &SkelControlIndex(0), 0xFF, sizeof(BYTE) * NumBones );

		INT NumControls = Tree->SkelControlLists.Num();
		check(NumControls < 255);

		// For each list, store index of head struct at the bone where it should be applied.
		TickTag++;
		for(INT ControlIndex = 0; ControlIndex < NumControls; ControlIndex++)
		{
			INT BoneIndex = SkeletalMesh->MatchRefBone(Tree->SkelControlLists(ControlIndex).BoneName);
			if(BoneIndex != INDEX_NONE)
			{
				if(SkelControlIndex(BoneIndex) != 255)
				{
					debugf(NAME_DevAnim,TEXT("SkelControl: Trying To Control Bone Which Already Has Control List.") );
				}
				else
				{
					// Save index of SkelControl.
					SkelControlIndex(BoneIndex) = ControlIndex;

					// Now look for controls flagged as 'post physics'
					UBOOL bContainsPostPhysControl = FALSE;
					USkelControlBase* Control = Tree->SkelControlLists(ControlIndex).ControlHead;
					while( Control )
					{
						// Keep track of the controllers. Make sure they're not added twice!
						// Because one controller can be applied to different bones!
						if( Control->ControlTickTag != TickTag )
						{
							Control->ControlTickTag = TickTag;
							SkelControlTickArray.AddItem(Control);
						}

						if(Control->bPostPhysicsController)
						{
							bContainsPostPhysControl = TRUE;
						}

						Control = Control->NextControl;
					}

					// If we found one, add it to the 'post physics controller' map
					if(bContainsPostPhysControl)
					{
						// If mapping has not been allocated yet, do it now
						if(PostPhysSkelControlIndex.Num() == 0)
						{
							PostPhysSkelControlIndex.Add(NumBones);
							appMemset( &PostPhysSkelControlIndex(0), 0xFF, sizeof(BYTE) * NumBones );
						}

						PostPhysSkelControlIndex(BoneIndex) = ControlIndex;
					}
				}
			}
		}
	}
}

/** 
 *	Utility function for calculating transform from the component reference frame to the desired reference frame specified by the enum. 
 */
FBoneAtom USkeletalMeshComponent::CalcComponentToFrameMatrix(INT BoneIndex, BYTE Space, FName OtherBoneName)
{
	if( Space == BCS_WorldSpace )
	{
		return LocalToWorldBoneAtom;
	}
	else if( Space == BCS_ActorSpace )
	{
		if( Owner )
		{
			FBoneAtom ComponentToFrame;
			ComponentToFrame.SetMatrix(LocalToWorld * Owner->LocalToWorld().Inverse());
			return ComponentToFrame;
		}
		else
		{
			return LocalToWorldBoneAtom;
		}
	}
	else if( Space == BCS_ComponentSpace )
	{
		return FBoneAtom::Identity;
	}
	else if( Space == BCS_ParentBoneSpace )
	{
		if( BoneIndex == 0 )
		{
			return FBoneAtom::Identity;
		}
		else
		{
			const INT ParentIndex = SkeletalMesh->RefSkeleton(BoneIndex).ParentIndex;
			return SpaceBases(ParentIndex).InverseSafe();
		}
	}
	else if( Space == BCS_BoneSpace )
	{
		return SpaceBases(BoneIndex).InverseSafe();
	}
	else if( Space == BCS_OtherBoneSpace )
	{
		INT const OtherBoneIndex = MatchRefBone(OtherBoneName);
		if( OtherBoneIndex != INDEX_NONE )
		{
			return SpaceBases(OtherBoneIndex).InverseSafe();
		}
		else
		{
			debugf(NAME_DevAnim,TEXT("GetFrameMatrix: Invalid BoneName: %s  for Mesh: %s"), *OtherBoneName.ToString(), *SkeletalMesh->GetFName().ToString() );
			return FBoneAtom::Identity;
		}
	}
	// if based on base mesh, look for EffectorSpaceBoneName in basemesh's bones or sockets
	else if( Space == BCS_BaseMeshSpace && OtherBoneName != NAME_None )
	{
		// get base's skel mesh - support Pawn, SkeletalmeshActor
		AActor* BaseActor = Owner ? Owner->GetBase(): NULL;
		if( BaseActor )
		{
			USkeletalMeshComponent* BaseSkelMesh = NULL;
			// If it's a pawn, query for the proper skeletal mesh component
			APawn* BasePawn = BaseActor->GetAPawn();
			if( BasePawn )
			{
				BaseSkelMesh = BasePawn->GetMeshForSkelControlLimbTransform(this);
			}
			else if( BaseActor->IsA(ASkeletalMeshActor::StaticClass()) )
			{
				BaseSkelMesh = CastChecked<ASkeletalMeshActor>(BaseActor)->SkeletalMeshComponent;
			}

			if( BaseSkelMesh && BaseSkelMesh->SkeletalMesh )
			{
				FRotator BaseLocalTargetRotation;
				FVector BaseLocalTargetLocation;
				FBoneAtom BaseTargetComponentToFrame;

				// Check if the socket exists and grab the world location if possible
				if( BaseSkelMesh->SkeletalMesh->FindSocket(OtherBoneName) == NULL ||
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
					BaseSkelMesh->GetSocketWorldLocationAndRotation(OtherBoneName, BaseLocalTargetLocation, BaseLocalTargetRotation) == FALSE )
#else
					BaseSkelMesh->GetSocketWorldLocationAndRotation(OtherBoneName, BaseLocalTargetLocation, &BaseLocalTargetRotation) == FALSE )
#endif
				{
					// No socket, try to get the bone transform
					INT const BoneIndex = BaseSkelMesh->MatchRefBone(OtherBoneName);
					if( BoneIndex != INDEX_NONE )
					{
						BaseTargetComponentToFrame = BaseSkelMesh->GetBoneAtom(BoneIndex);
					}
					else
					{
						BaseTargetComponentToFrame = FBoneAtom::Identity;
					}
				}
				else
				{
					BaseTargetComponentToFrame = FBoneAtom(BaseLocalTargetRotation, BaseLocalTargetLocation);
				}

				return (BaseTargetComponentToFrame * LocalToWorldBoneAtom.InverseSafe()).InverseSafe();
			}
		}
	}
	else
	{
		debugf(NAME_DevAnim,TEXT("GetFrameMatrix: Unknown Frame %d  for Mesh: %s"), Space, *SkeletalMesh->GetFName().ToString() );
		return FBoneAtom::Identity;
	}

	// Fallback/default
	return FBoneAtom::Identity;
}

/** Utility function to get both Component<->Frame transforms. To avoid incurring Double Inverse in a row. */



/** 
 *	Utility for iterating over all SkelControls in the Animations AnimTree of this SkeletalMeshComponent.
 *	Assumes that bTickStatus has already been toggled outside of this function.
 */
void USkeletalMeshComponent::TickSkelControls(FLOAT DeltaSeconds)
{
	SCOPE_CYCLE_COUNTER(STAT_SkelControlTickTime);

	UAnimTree* RESTRICT AnimTree = Cast<UAnimTree>(Animations);
	if( AnimTree )
	{
		INT const NumSkelControls = SkelControlTickArray.Num();
#if CONSOLE
		// prefetch the initial iteration
		if( NumSkelControls > 0 )
		{
			BYTE* RESTRICT Address = (BYTE* RESTRICT)SkelControlTickArray(0);
			CONSOLE_PREFETCH(Address);
			CONSOLE_PREFETCH_NEXT_CACHE_LINE(Address);
		}
#endif

		for(INT i=0; i<NumSkelControls; i++)
		{
			USkelControlBase* Control = SkelControlTickArray(i);

#if CONSOLE
			// prefetch the next iteration
			if( i+1 < NumSkelControls )
			{
				BYTE* RESTRICT Address = (BYTE* RESTRICT)SkelControlTickArray(i+1);
				CONSOLE_PREFETCH(Address);
				CONSOLE_PREFETCH_NEXT_CACHE_LINE(Address);
			}
#endif

			Control->TickSkelControl(DeltaSeconds, this);
		}
	}
}

/** Recalculates the RequiredBones array in this SkeletalMeshComponent based on current SkeletalMesh, LOD and PhysicsAsset. */
void USkeletalMeshComponent::RecalcRequiredBones(INT LODIndex)
{
	// The list of bones we want is taken from the predicted LOD level.
	FStaticLODModel& LODModel = SkeletalMesh->LODModels(LODIndex);
	if (LODInfo.IsValidIndex(LODIndex))
	{
		const FSkelMeshComponentLODInfo& MeshCompLODInfo = LODInfo(LODIndex);

		// The LODModel.RequiredBones array only includes bones that are desired for that LOD level.
		// They are also in strictly increasing order, which also infers parents-before-children.
		if (MeshCompLODInfo.bAlwaysUseInstanceWeights && MeshCompLODInfo.InstanceWeightUsage == IWU_FullSwap)
		{
			check(MeshCompLODInfo.InstanceWeightIdx < LODModel.VertexInfluences.Num());
			RequiredBones = LODModel.VertexInfluences(MeshCompLODInfo.InstanceWeightIdx).RequiredBones;
		}
		else
		{
			RequiredBones = LODModel.RequiredBones;
		}
	}
	else
	{
		RequiredBones = LODModel.RequiredBones;
	}

	// If we have a PhysicsAsset, we also need to make sure that all the bones used by it are always updated, as its used
	// by line checks etc. We might also want to kick in the physics, which means having valid bone transforms.
	if(PhysicsAsset)
	{
		TArray<BYTE> PhysAssetBones;
		for(INT i=0; i<PhysicsAsset->BodySetup.Num(); i++ )
		{
			INT PhysBoneIndex = SkeletalMesh->MatchRefBone( PhysicsAsset->BodySetup(i)->BoneName );
			if(PhysBoneIndex != INDEX_NONE)
			{
				PhysAssetBones.AddItem(PhysBoneIndex);
			}	
		}

		// Then sort array of required bones in hierarchy order
		Sort<USE_COMPARE_CONSTREF(BYTE, UnSkeletalComponentPose)>( &PhysAssetBones(0), PhysAssetBones.Num() );

		// Make sure all of these are in RequiredBones.
		MergeInByteArray(RequiredBones, PhysAssetBones);
	}

	// Make sure that bones with per-poly collision are also always updated.
	if(SkeletalMesh->PerPolyCollisionBones.Num() > 0)
	{
		TArray<BYTE> PerPolyCollisionBones;
		for(INT i=0; i<SkeletalMesh->PerPolyCollisionBones.Num(); i++ )
		{
			INT PerPolyBoneIndex = SkeletalMesh->MatchRefBone( SkeletalMesh->PerPolyCollisionBones(i) );
			if(PerPolyBoneIndex != INDEX_NONE)
			{
				PerPolyCollisionBones.AddItem(PerPolyBoneIndex);
			}	
		}

		// Once again, sort and merge.
		Sort<USE_COMPARE_CONSTREF(BYTE, UnSkeletalComponentPose)>( &PerPolyCollisionBones(0), PerPolyCollisionBones.Num() );
		MergeInByteArray(RequiredBones, PerPolyCollisionBones);
	}

	// Purge invisible bones and their children
	// this has to be done before mirror table check/phsysics body checks
	// mirror table/phys body ones has to be calculated
	{
		check(BoneVisibilityStates.Num() == SkeletalMesh->RefSkeleton.Num());

		INT VisibleBoneWriteIndex = 0;
		for (INT i = 0; i < RequiredBones.Num(); ++i)
		{
			BYTE CurBoneIndex = RequiredBones(i);

			// Current bone visible?
			if (BoneVisibilityStates(CurBoneIndex) == BVS_Visible)
			{
				RequiredBones(VisibleBoneWriteIndex++) = CurBoneIndex;
			}
		}

		// Remove any trailing junk in the RequiredBones array
		const INT NumBonesHidden = RequiredBones.Num() - VisibleBoneWriteIndex;
		if (NumBonesHidden > 0)
		{
			RequiredBones.Remove(VisibleBoneWriteIndex, NumBonesHidden);
		}
	}

	// Add in any bones that may be required when mirroring.
	// JTODO: This is only required if there are mirroring nodes in the tree, but hard to know...
	if(SkeletalMesh->SkelMirrorTable.Num() == LocalAtoms.Num())
	{
		TArray<BYTE> MirroredDesiredBones;
		MirroredDesiredBones.Add(RequiredBones.Num());

		// Look up each bone in the mirroring table.
		for(INT i=0; i<RequiredBones.Num(); i++)
		{
			MirroredDesiredBones(i) = SkeletalMesh->SkelMirrorTable(RequiredBones(i)).SourceIndex;
		}

		// Sort to ensure strictly increasing order.
		Sort<USE_COMPARE_CONSTREF(BYTE, UnSkeletalComponentPose)>(&MirroredDesiredBones(0), MirroredDesiredBones.Num());

		// Make sure all of these are in RequiredBones, and 
		MergeInByteArray(RequiredBones, MirroredDesiredBones);
	}

	// Ensure that we have a complete hierarchy down to those bones.
	UAnimNode::EnsureParentsPresent(RequiredBones, SkeletalMesh);

	// Required Bones array updated, we need to update the ones for 3 pass composing.
	bUpdateComposeSkeletonPasses = TRUE;
}
#endif

FMatrix USkeletalMeshComponent::GetBoneMatrix(DWORD BoneIdx) const
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (ParentAnimComponent)
	{
		if (BoneIdx < static_cast<DWORD>(ParentBoneMap.Num()))
		{
			const INT ParentBoneIndex = ParentBoneMap(BoneIdx);
			if (ParentBoneIndex != INDEX_NONE && ParentBoneIndex < ParentAnimComponent->SpaceBases.Num())
			{
				return ParentAnimComponent->SpaceBases(ParentBoneIndex) * LocalToWorld;
			}
		}
	}
	else if (BoneIdx < static_cast<DWORD>(SpaceBases.Num()))
	{
		return SpaceBases(BoneIdx) * LocalToWorld;
	}

	return FMatrix::Identity;
#else
	// Handle case of use a ParentAnimComponent - get bone matrix from there.
	if(ParentAnimComponent)
	{
		if(BoneIdx < (DWORD)ParentBoneMap.Num())
		{
			INT ParentBoneIndex = ParentBoneMap(BoneIdx);

			// If ParentBoneIndex is valid, grab matrix from ParentAnimComponent.
			if(	ParentBoneIndex != INDEX_NONE && 
				ParentBoneIndex < ParentAnimComponent->SpaceBases.Num())
			{
				return ParentAnimComponent->SpaceBases(ParentBoneIndex).ToMatrix() * LocalToWorld;
			}
			else
			{
#if !PS3 // will be caught on PC, hopefully
				debugf(NAME_Warning, TEXT("GetBoneMatrix : ParentBoneIndex(%d) out of range of ParentAnimComponent->SpaceBases for %s owned by %s (%s)"), BoneIdx, *GetName(), *Owner->GetName(), *SkeletalMesh->GetFName().ToString());
#endif
				return FMatrix::Identity;
			}
		}
		else
		{
#if !PS3 // will be caught on PC, hopefully
			debugf( NAME_Warning, TEXT("GetBoneMatrix : BoneIndex(%d) out of range of ParentBoneMap for %s (%s)"), BoneIdx, *this->GetFName().ToString(), *SkeletalMesh->GetFName().ToString() );
#endif
			return FMatrix::Identity;
		}
	}
	else
	{
		if( SpaceBases.Num() && BoneIdx < (DWORD)SpaceBases.Num() )
		{
			return SpaceBases(BoneIdx).ToMatrix() * LocalToWorld;
		}
		else
		{
#if !PS3 // will be caught on PC, hopefully
			debugf( NAME_Warning, TEXT("GetBoneMatrix : BoneIndex(%d) out of range of SpaceBases for %s (%s) owned by %s"), BoneIdx, *this->GetFName().ToString(), this->SkeletalMesh?*this->SkeletalMesh->GetFullName():TEXT("NULL"), this->Owner?*this->Owner->GetFName().ToString():TEXT("NULL") );
#endif
			return FMatrix::Identity;
		}
	}
#endif
}

void USkeletalMeshComponent::execGetBoneMatrix( FFrame& Stack, RESULT_DECL )
{
	P_GET_INT(BoneIdx);
	P_FINISH;

	*(FMatrix*)Result = GetBoneMatrix(BoneIdx);
}

/** Script-exposed InitSkelControls function. */
void USkeletalMeshComponent::execInitSkelControls( FFrame& Stack, RESULT_DECL )
{
	P_FINISH;

	InitSkelControls();
}
IMPLEMENT_FUNCTION(USkeletalMeshComponent,INDEX_NONE,execInitSkelControls);

/** Uses the current AnimTree to update the ActiveMorphs array of morph targets to apply to the SkeletalMesh. */
void USkeletalMeshComponent::UpdateActiveMorphs()
{
	ActiveMorphs.Empty();

	// update tree first
	UAnimTree* AnimTree = Cast<UAnimTree>(Animations);
	if(AnimTree)
	{
		AnimTree->GetTreeActiveMorphs( ActiveMorphs );
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// if refpose, do not include animation morph data
	if ( !bForceRefpose )
	{
		// add activecurve morphs to active morphs
		// do not overwrite anything that exists in tree morphs
		if ( ActiveCurveMorphs.Num() > 0 )
		{
			// update material here 
			// temporarily doing this until we consolidate the tree morphs
			// for now, I wouldn't like to over
			// some of tree morphs
			UBOOL bSameFound;
			for ( INT I=0; I<ActiveCurveMorphs.Num(); ++I )
			{
				bSameFound = FALSE;
				// I don't want to overwrite target info if tree already uses this
				// So check if Target is same or not, if same target, then do not add to the list
				for ( INT J=0;J<ActiveMorphs.Num(); ++J )
				{
					if ( ActiveCurveMorphs(I).Target == ActiveMorphs(J).Target )
					{
						debugf( NAME_DevAnim, TEXT("ERROR: Same Morph Target (%s) is used in the morph node. Ignoring animation morph data."), *ActiveCurveMorphs(I).Target->GetFName().GetNameString());
						bSameFound = TRUE;
						break;
					}
				}

				// if not used by tree, then update material and add to ActiveMorphs
				if ( bSameFound == FALSE )
				{
					if ( ActiveCurveMorphs(I).Target )
					{
						UpdateMorphTargetMaterial(ActiveCurveMorphs(I).Target, ActiveCurveMorphs(I).Weight );
						ActiveMorphs.AddItem(ActiveCurveMorphs(I));
					}
				}
			}
		}
	}
#endif
}

#if PERF_ENABLE_INITANIM_STATS
static FName NAME_BuildParentNodesArray = FName(TEXT("InitAnimTree_BuildParentNodesArray"));
static FName NAME_InitMorphTargets = FName(TEXT("InitAnimTree_InitMorphTargets"));
static FName NAME_InitSkelControls = FName(TEXT("InitAnimTree_InitSkelControls"));
static FName NAME_PostInitAnimTree = FName(TEXT("InitAnimTree_PostInitAnimTree"));
static FName NAME_BuildTickArray_Setup = FName(TEXT("InitAnimTree_BuildTickArray_Setup"));
static FName NAME_InitMorphNodes = FName(TEXT("InitAnimTree_InitMorphNodes"));
#endif

void USkeletalMeshComponent::InitAnimTree(UBOOL bForceReInit)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if ((!bForceReInit && bAnimTreeInitialised) || !Animations)
	{
		return;
	}

	UAnimTree* const Tree = Cast<UAnimTree>(Animations);
	TArray<UAnimNode*> Nodes;
	Animations->GetNodes(Nodes,TRUE);
	for (INT Index = 0; Index < Nodes.Num(); ++Index)
	{
		UAnimNode* const Node = Nodes(Index);
		Node->ParentNodes.Empty();
		Node->SkelComponent = NULL;
		Node->NodeTickTag = TickTag;
		Node->NodeTotalWeight = 0.f;
	}

	Animations->InitAnim(this,NULL);
	++TickTag;
	AnimTickArray.Reset(Nodes.Num());
	AnimTickArray.AddItem(Animations);
	Animations->NodeTickTag = TickTag;
	Animations->BuildTickArray(AnimTickArray);

	if (Tree)
	{
		Tree->InitTreeMorphNodes(this);
	}
	InitSkelControls();

	if (Tree && Owner)
	{
		Owner->eventPostInitAnimTree(this);
	}
	bAnimTreeInitialised = TRUE;
#else
	// If not already initialized (or we are forcing a re-init), and we have an AnimTree
	if( (bForceReInit || !bAnimTreeInitialised) && Animations && (ParentAnimComponent == NULL || bUpdateMorphWhenParentAnimComponentExists))
	{
#if PERF_ENABLE_INITANIM_STATS
		InitAnimStats.Empty();
		InitAnimStatsTMap.Empty();

		DOUBLE Start = appSeconds();
#endif
#define CAPTURE_INITANIMTREE_PERF 0
#if CAPTURE_INITANIMTREE_PERF
		FString AnimTreeName = *AnimTreeTemplate->GetPathName();
		FString CheckName = FString::Printf(TEXT("AT_MarcusLayered"));
		debugf(TEXT("CAPTURE_INITANIMTREE_PERF AnimTreeName: %s, CheckName: %s"), *AnimTreeName, *CheckName);
		UBOOL bDoIt = AnimTreeName.InStr(CheckName) != INDEX_NONE;
		if( bDoIt == TRUE )
		{
			GCurrentTraceName = NAME_Game;
		}
		else
		{
			GCurrentTraceName = NAME_None;
		}

		appStartCPUTrace( NAME_Game, FALSE, TRUE, 40, NULL );
#endif
		// If its an AnimTree, initialize the MorphNodes.
		UAnimTree* Tree = Cast<UAnimTree>(Animations);

		// See if we need to rebuild animtree tick
		UBOOL const bRebuildAnimTickArray = (Tree) ? Tree->bRebuildAnimTickArray: FALSE;

		if ( bRebuildAnimTickArray && Tree )
		{
			TArray<UAnimNode*> OldAnimNodes;
			// go around clear all child links
			Tree->GetNodes(OldAnimNodes, TRUE);
			for ( INT I=0; I<OldAnimNodes.Num(); ++I )
			{
				// if slot node
				if ( OldAnimNodes(I)->IsA(UAnimNodeSlot::StaticClass()) )
				{
					UAnimNodeSlot * SlotNode = Cast<UAnimNodeSlot>(OldAnimNodes(I));
					if ( SlotNode )
					{
						// clear child
						for (INT I=1; I<SlotNode->Children.Num() ; ++I)
						{
							SlotNode->Children(I).Anim = NULL;
						}
					}
				}
			}

			Tree->bRebuildAnimTickArray = FALSE;
		}

		// See if our template already has built the parent node array. Otherwise we have to do it here.
		UBOOL const bParentNodeArrayBuilt = Tree ? (Tree->bParentNodeArrayBuilt && !bRebuildAnimTickArray) : FALSE;

		// Estimate number of nodes for our allocations
		INT NodeCount = AnimTickArray.Num();
		UBOOL const bAlreadyHasAnimTickArray = (GIsGame && Tree && Tree->AnimTickArray.Num() > 0 && !bRebuildAnimTickArray);

		if( bAlreadyHasAnimTickArray )
		{	
			// Copy the AnimTickArray from our Tree...
			AnimTickArray = Tree->AnimTickArray;
			NodeCount = AnimTickArray.Num();
		}

		// If Parent Node array hasn't been already built, then build it now.
		// In the editor, always rebuild it, as we maybe we adding/removing nodes.
		if( !bParentNodeArrayBuilt || (GIsEditor && !GIsGame) )
		{
			INITANIM_CUSTOM(NAME_BuildParentNodesArray);
			// Traverse Tree a first time to build the ParentNodes array in each node.
			// Hopefully we can serialize this in the future.
			UAnimNode::CurrentSearchTag++;
			Animations->BuildParentNodesArray();

			// Keep track that ParentNodes array is up to date, so we don't have to do it in-game at run time.
			if( Tree )
			{
				Tree->bParentNodeArrayBuilt = TRUE;
			}
		}

		// Trigger DeferredAnimInit call on relevant nodes
		InitTag = Animations->NodeInitTag + 1;

		// Build array in tick order. Start by adding root node and call from there.
		// Only do this in editor, or if we don't have a template to get this data from.
		if( (GIsEditor && !GIsGame) || !bAlreadyHasAnimTickArray )
		{
			INITANIM_CUSTOM(NAME_BuildTickArray_Setup)

			TickTag++;

			AnimTickArray.Empty(NodeCount);
			Animations->TickArrayIndex = AnimTickArray.AddItem(Animations);

			// Do initialization on Root Node
			Animations->SkelComponent = this;
			Animations->NodeTickTag = TickTag;
			{
				EXCLUDE_PARENT_TIME
				// Traverse the tree a second time, build tick order array, and call InitAnim on all the nodes
				Animations->BuildTickArray(AnimTickArray);
			}

			// Update our nodecount here, in case we didn't have it before.
			NodeCount = AnimTickArray.Num();

			// Back up our AnimTickArray in our Tree node, so we don't have to keep building it.
			if( Tree )
			{
				Tree->AnimTickArray = AnimTickArray;
			}
		}

		// Reset those arrays as well.
		AnimTickRelevancyArray.Empty(NodeCount);
		AnimTickRelevancyArray.AddZeroed(NodeCount);
		AnimTickWeightsArray.Empty(NodeCount);
		AnimTickWeightsArray.Add(NodeCount);

		// Call InitAnim on all of the nodes
		// This needs to be done once the ParentNodes array is setup, as some initialization code calls IsChildOf().
		{
			for(INT i=0; i<NodeCount; i++)
			{
				AnimTickArray(i)->SkelComponent = this;
				AnimTickArray(i)->NodeTickTag = TickTag;
				AnimTickArray(i)->InitAnim(this, NULL);
			}
		}

		// init morph targets
		{
			INITANIM_CUSTOM(NAME_InitMorphTargets);
			InitMorphTargets();

			if( Tree )
			{
				EXCLUDE_PARENT_TIME
				INITANIM_CUSTOM(NAME_InitMorphNodes);
				// Keep track of how many nodes we have
				Tree->InitTreeMorphNodes(this);
			}
		}
		
		// Initialize the skeletal controls on the tree.
		{
			INITANIM_CUSTOM(NAME_InitSkelControls);
			InitSkelControls();
		}

		// if there's an Owner, notify it that our AnimTree was initialized so it can cache references to controllers and such
		if( Tree != NULL && Owner != NULL )
		{
			INITANIM_CUSTOM(NAME_PostInitAnimTree);
			Owner->eventPostInitAnimTree(this);
		}

		bAnimTreeInitialised = TRUE;

#if CAPTURE_INITANIMTREE_PERF
		appStopCPUTrace( NAME_Game );
#endif
#if PERF_ENABLE_INITANIM_STATS
		debugf(TEXT("InitAnimTree: %f (%s using %s)"), (appSeconds() - Start) * 1000.f, *GetPathName(), *SkeletalMesh->GetPathName());

		// Sort results (slowest first)
		Sort<USE_COMPARE_CONSTREF(FAnimNodeTimeStat,UnSkeletalComponent)>( &InitAnimStats(0), InitAnimStats.Num() );

		debugf(TEXT(" ======= InitAnim - TIMING - %s %s"), *GetPathName(), SkeletalMesh?*SkeletalMesh->GetName():TEXT("NONE"));
		FLOAT TotalBlendTime = 0.f;
		for(INT i=0; i<InitAnimStats.Num(); i++)
		{
			debugf(TEXT("%fms\t%s"), InitAnimStats(i).NodeExclusiveTime * 1000.f, *InitAnimStats(i).NodeName.ToString());
			TotalBlendTime += InitAnimStats(i).NodeExclusiveTime;
		}
		debugf(TEXT(" ======= Total Exclusive Time: %fms"), TotalBlendTime * 1000.f);
#endif
	}
#endif
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
void USkeletalMeshComponent::DeleteAnimTree()
{
	Animations = NULL;
	AnimTickArray.Empty();
}

void USkeletalMeshComponent::SetAnimTreeTemplate(UAnimTree* NewTemplate)
{
	DeleteAnimTree();
	if (NewTemplate)
	{
		Animations = NewTemplate->CopyAnimTree(this);
		if (Animations)
		{
			InitAnimTree(TRUE);
			AnimTreeTemplate = NewTemplate;
			return;
		}
	}
	AnimTreeTemplate = NULL;
}
#else
void USkeletalMeshComponent::DeleteAnimTree()
{
	// make sure any playing camera anims are cleaned up
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	UINT const NumAnimNodes = AnimTickArray.Num();
	for(UINT i=0; i<NumAnimNodes; i++)
	{
		UAnimNodeSequence* const SeqNode = Cast<UAnimNodeSequence>(AnimTickArray(i));
		if (SeqNode && SeqNode->ActiveCameraAnimInstance)
		{
			SeqNode->StopCameraAnim();
		}
	}
#endif

	// make sure skel component to be released from pool
	UAnimNodeSlot::ReleaseSequenceNodes(this);

	UAnimTree* RESTRICT Tree			= Cast<UAnimTree>(Animations);
	if (Tree)
	{	
		// Return it to the object pool if needed
		Tree->ReturnToPool();
	}

	// Just release the reference to the existing AnimTree. GC will take care of actually freeing the AnimNodes, 
	// as this should have been the only reference to them!
	Animations = NULL;

	// Clear flag
	bAnimTreeInitialised = FALSE;

	// Also clear refs to nodes in tree.
	AnimTickArray.Empty();
	AnimAlwaysTickArray.Empty();
	SkelControlTickArray.Empty();

	// clear morph target index map
	MorphTargetIndexMap.Empty();
	ActiveMorphs.Empty();
	ActiveCurveMorphs.Empty();
}

/**
 *	Set the AnimTree, residing in a package, to use as the template for this SkeletalMeshComponent.
 *	The AnimTree that is passed in is copied and assigned to the Animations pointer in the SkeletalMeshComponent.
 *	NB. This will destroy the currently instanced AnimTree, so it important you don't have any references to it or nodes within it!
 */
void USkeletalMeshComponent::SetAnimTreeTemplate(UAnimTree* NewTemplate)
{
	// If there is a tree instanced at the moment - destroy it.
	DeleteAnimTree();
	checkSlow(Animations == NULL);

	if (NewTemplate != NULL)
	{
		// Copy template and assign to Animations pointer.
		if (NewTemplate->bEnablePooling)
		{	
			// If we're pooling, set owner to world instead of self
			Animations = NewTemplate->CopyAnimTree(GWorld, TRUE);
		}
		else
		{
			Animations = NewTemplate->CopyAnimTree(this);
		}

		if( Animations != NULL )
		{
			// Remember the new template
			AnimTreeTemplate = NewTemplate;
			// If successful, initialize the new tree.
			InitAnimTree(TRUE);
		}
		else
		{
			debugf(NAME_DevAnim,TEXT("Failed to instance AnimTree Template: %s"), *NewTemplate->GetName() );
			AnimTreeTemplate = NULL;
		}
	}
	else
	{
		AnimTreeTemplate = NULL;
	}

	// Let our own know that we've updated our AnimTree, if it needs to update any node caching information
	AActor* Owner = GetOwner();
	if( Owner )
	{
		Owner->eventAnimTreeUpdated(this);
	}
}
#endif

/** Script-exposed SetAnimTreeTemplate function. */
void USkeletalMeshComponent::execSetAnimTreeTemplate( FFrame& Stack, RESULT_DECL )
{
	P_GET_OBJECT(UAnimTree, NewTemplate);
	P_FINISH;

	SetAnimTreeTemplate(NewTemplate);
}
IMPLEMENT_FUNCTION(USkeletalMeshComponent,INDEX_NONE,execSetAnimTreeTemplate);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
void USkeletalMeshComponent::Tick(FLOAT DeltaTime)
{
	if (GWorld->GetGameInfo()->IsTdPaused())
	{
		return;
	}

	DeltaTime *= Owner ? Owner->CustomTimeDilation : 1.f;
	if (MeshObject && Animations && GWorld->HasBegunPlay())
	{
		TickAnimNodes(DeltaTime);
		TickSkelControls(DeltaTime);
	}

	const UBOOL bRecentlyRendered = LastRenderTime > GWorld->GetTimeSeconds() - 1.f;
	if (ClothSim)
	{
		if (bAutoFreezeClothWhenNotRendered)
		{
			const UBOOL bFreeze = !bRecentlyRendered || ClothDynamicBlendWeight <= 0.f;
			if (bFreeze != bClothFrozen)
			{
				SetClothFrozen(bFreeze);
			}
		}
		if (!bClothFrozen)
		{
			UpdateClothWindForces(DeltaTime);
		}
	}

	const UBOOL bNeedsTransform = NeedsUpdateTransform();
	const UBOOL bUpdateKinematics = !bUseSingleBodyPhysics && PhysicsAssetInstance &&
		bUpdateKinematicBonesFromAnimation && !bNotUpdatingKinematicDueToDistance;
	FMatrix ParentTransform = FMatrix::Identity;
	if ((bUpdateKinematics || bForceUpdateAttachmentsInTick) && bNeedsTransform && Owner)
	{
		ParentTransform = AttachedToSkelComponent ? AttachedToSkelComponent->CalcAttachedSkelCompMatrix(this) : Owner->LocalToWorld();
	}

	const UBOOL bLODChanged = UpdateLODStatus();
	if (Owner && Owner->Physics == PHYS_RigidBody && (BodyInstance || PhysicsAssetInstance) && !RigidBodyIsAwake())
	{
		++FramesPhysicsAsleep;
	}
	else
	{
		FramesPhysicsAsleep = 0;
	}

	if (((bRecentlyRendered || bUpdateSkelWhenNotRendered) && !(bForceRefpose && bOldForceRefPose)) || bLODChanged)
	{
		if (!ParentAnimComponent && !bNoSkeletonUpdate)
		{
			UpdateSkelPose(DeltaTime);
		}

		if (bForceUpdateAttachmentsInTick)
		{
			if (bNeedsTransform && Owner)
			{
				ConditionalUpdateTransform(ParentTransform);
			}
			else
			{
				ConditionalUpdateTransform();
			}
		}
		else
		{
			BeginDeferredUpdateTransform();
		}
	}
	bOldForceRefPose = bForceRefpose;

	if (bUpdateKinematics)
	{
		const FMatrix Transform = bNeedsTransform && Owner ? CalcCurrentLocalToWorld(ParentTransform) : LocalToWorld;
		UpdateRBBonesFromSpaceBases(Transform,FALSE,FALSE);
	}
}
#else
void USkeletalMeshComponent::Tick(FLOAT DeltaTime)
{
	INC_DWORD_STAT(STAT_SkelComponentTickCount);

	SCOPE_CYCLE_COUNTER(STAT_SkelComponentTickTime);

	AWorldInfo* WorldInfo = GWorld->GetWorldInfo();

	// See if this mesh was rendered recently.
	bRecentlyRendered = !WorldInfo || (LastRenderTime > WorldInfo->TimeSeconds - 1.0f);
	// SkelMeshComp to use for optimizations. For attachments, use our base skeletalmeshcomponent. So everything is in sync.
	USkeletalMeshComponent* BaseSkelMeshComp = AttachedToSkelComponent ? AttachedToSkelComponent : this;

    // Adjust this based on LOD, distance, etc
    SkipRateForTickAnimNodesAndGetBoneAtoms = 0;
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// Do not perform distance based optimizations during cinematics. Art team is responsible for performance.
	if( WorldInfo && !WorldInfo->bInteractiveMode && bUseTickOptimization )
	{
		if( !bRecentlyRendered )
		{
			SkipRateForTickAnimNodesAndGetBoneAtoms = 4;
		}
		else if( MaxDistanceFactor > .3 )
		{
			SkipRateForTickAnimNodesAndGetBoneAtoms = 0;
		}
		else if( MaxDistanceFactor > .15 )
		{
			SkipRateForTickAnimNodesAndGetBoneAtoms = 1;
		}
		else if( MaxDistanceFactor > .075 )
		{
			SkipRateForTickAnimNodesAndGetBoneAtoms = 2;
		}
		else 
		{
			SkipRateForTickAnimNodesAndGetBoneAtoms = 3;
		}
		
		// Be more aggressive if in split screen
		const UBOOL bInSplitScreen = GEngine->IsSplitScreen();
		if( bInSplitScreen )
		{
			SkipRateForTickAnimNodesAndGetBoneAtoms++;
		}

		// we will only adjust LastDropRate once a second (with random variation), then keep using that for a second
		if( WorldInfo->TimeSeconds - LastDropRateChange > 1.0f )
		{
			LastDropRateChange = WorldInfo->TimeSeconds + appFrand()* 0.5f - 0.25f; // randomize this a bit
			LastDropRate = WorldInfo->bDropDetail ? 1 : 0;
		}
		SkipRateForTickAnimNodesAndGetBoneAtoms += LastDropRate;

		APawn* PawnOwner = BaseSkelMeshComp->Owner ? BaseSkelMeshComp->Owner->GetAPawn() : NULL;
		if( PawnOwner )
		{
			// Locally controlled human player - never skip a beat there.
			if( PawnOwner->IsHumanControlled() && PawnOwner->IsLocallyControlled() )
			{
				SkipRateForTickAnimNodesAndGetBoneAtoms = 0;
			}
			//  We can be more aggressive with dead Pawns.
			else if( !PawnOwner->IsAliveAndWell() )
			{
				SkipRateForTickAnimNodesAndGetBoneAtoms++;
			}
		}

		// 4 is max right now for non rendered and 3 for rendered, we're losing too much beyond that point @ 30FPS.
		SkipRateForTickAnimNodesAndGetBoneAtoms = Min<FLOAT>(SkipRateForTickAnimNodesAndGetBoneAtoms, bRecentlyRendered ? 3 : 4);
	}

#if !FINAL_RELEASE
	// Visualize skeletal meshes using colored glow.
	if( GVisualizeSkeletalMeshTickOptimization )
	{
		UDynamicLightEnvironmentComponent* DynLightEnv = Cast<UDynamicLightEnvironmentComponent>( LightEnvironment );
		if( DynLightEnv )
		{
			// If we are sharing this light environment don't override the color. We'll just let the master SkelMesh drive the color for its attachments.
			if( !AttachedToSkelComponent || (AttachedToSkelComponent->LightEnvironment != DynLightEnv) )
			{
				FLinearColor NewColor = FLinearColor(0,0,0,1);
				switch( SkipRateForTickAnimNodesAndGetBoneAtoms )
				{
					case 2 : // Green
						NewColor.G = 10;
						break;

					case 3 : // Yellow
						NewColor.R = 10;
						NewColor.G = 10;
						break;

					case 4 : // Red
						NewColor.R = 10;
						break;

					default:
						// no glow
						break;
				}

				if( DynLightEnv->AmbientGlow != NewColor )
				{
					DynLightEnv->AmbientGlow = NewColor;
					DynLightEnv->ResetEnvironment();
				}
			}
		}
	}
#endif // !FINAL_RELEASE
#endif

	INT EffectiveSkipRateForTickAnimNodesAndGetBoneAtoms = SkipRateForTickAnimNodesAndGetBoneAtoms;
	// Leave this at one for the existing tweakable optimizations, LowUpdateFrameRate and AnimationLODFrameRate
	INT EffectiveSkipRateForGetBoneAtoms = 1;
	{
		if (!BaseSkelMeshComp->bRecentlyRendered)
		{
			EffectiveSkipRateForGetBoneAtoms = Max<FLOAT>( EffectiveSkipRateForGetBoneAtoms, BaseSkelMeshComp->LowUpdateFrameRate);
		}

		if (BaseSkelMeshComp->MaxDistanceFactor < BaseSkelMeshComp->AnimationLODDistanceFactor)
		{
			EffectiveSkipRateForGetBoneAtoms = Max<FLOAT>( EffectiveSkipRateForGetBoneAtoms, BaseSkelMeshComp->AnimationLODFrameRate);
		}
	}

	// don't skip if we are doing root motion
	if (RootMotionMode != RMM_Ignore || PreviousRMM != RMM_Ignore || RootMotionRotationMode != RMRM_Ignore)
	{
		EffectiveSkipRateForTickAnimNodesAndGetBoneAtoms = 0;
		EffectiveSkipRateForGetBoneAtoms = 0;
	}

	// Update FrameCount.
	TickCount++;
	INT FrameCount = TickCount;
#if !UE3_RETAIL_NATIVE_LOOKUP
	{
		AActor* ActorOwner = BaseSkelMeshComp->Owner;
		if( ActorOwner )
		{
			// Spread the load per Owner.
			if( (ActorOwner->SkelMeshCompTickTag == 0) && WorldInfo )
			{
				ActorOwner->SkelMeshCompTickTag = (++WorldInfo->SkelMeshCompTickTagCount);
			}

			FrameCount += ActorOwner->SkelMeshCompTickTag;
		}
	}
#endif

	// periodic frame skip
	bSkipTickAnimNodes = FALSE;
	bSkipGetBoneAtoms = FALSE;
	{
		if ( EffectiveSkipRateForTickAnimNodesAndGetBoneAtoms > 1 )
		{
			if ((FrameCount % EffectiveSkipRateForTickAnimNodesAndGetBoneAtoms) > 0)
			{
				bSkipTickAnimNodes = TRUE;
				bSkipGetBoneAtoms = TRUE;
			}
		}
		else if ( EffectiveSkipRateForGetBoneAtoms > 1 )
		{
			if ((FrameCount % EffectiveSkipRateForGetBoneAtoms) > 0)
			{
				bSkipGetBoneAtoms = TRUE;
			}
		}

		// Never skip ticking AnimNodes for human controlled pawns on server.
		// Gameplay depends on animations for events to do special moves, to be able to fire, etc.
		// So we don't want to delay those and keep network play and replication to client as responsive as possible.
		// This only matters to this mesh, not BaseSkelMeshComp.
		APawn* PawnOwner = Owner ? Owner->GetAPawn() : NULL;
		if( bSkipTickAnimNodes && PawnOwner && PawnOwner->IsHumanControlled() )
		{
			bSkipTickAnimNodes = FALSE;
		}
	}

	// Interpolate if we are skipping and we are visible
	bInterpolateBoneAtoms = bRecentlyRendered && ((EffectiveSkipRateForTickAnimNodesAndGetBoneAtoms > 1) || (EffectiveSkipRateForGetBoneAtoms > 1));

	// Skip component ticking altogether if not visible and skipping TickAnimNodes.
	if( bSkipTickAnimNodes && bSkipGetBoneAtoms && !bRecentlyRendered &&
		bRequiredBonesUpToDate && // and we have the right set of bones
		SkeletalMesh && SkeletalMesh->RefSkeleton.Num() == LocalAtoms.Num() && SkeletalMesh->RefSkeleton.Num() == SpaceBases.Num() ) // and the arrays are the right size
	{
		ComponentDroppedDeltaTime += DeltaTime;
		return;
	}
	// Otherwise tick...
	DeltaTime += ComponentDroppedDeltaTime;
	ComponentDroppedDeltaTime = 0.f;

	FLOAT TimeDilation = GetOwner() ? GetOwner()->CustomTimeDilation : 1.f;

#if PERF_SHOW_SKELETAL_MESH_COMPONENT_TICK_TIME || LOOKING_FOR_PERF_ISSUES
	const DOUBLE TickStart = appSeconds();	
	DOUBLE UpdatePoseTotal = 0.0;
	DOUBLE TickNodesTotal = 0.0;
	DOUBLE UpdateTransformTotal = 0.0;
	DOUBLE UpdateRBTotal = 0.0;
#endif

	// If in-game, tick all animation channels in our anim nodes tree. Dont want to play animation in level editor.
	const UBOOL bHasBegunPlay = GWorld->HasBegunPlay();

	if( !bSkipTickAnimNodes  )
	{
		if( Animations && bHasBegunPlay && !bNoSkeletonUpdate && IsAttached() )
		{
			SCOPE_CYCLE_COUNTER(STAT_AnimTickTime);
#if PERF_SHOW_SKELETAL_MESH_COMPONENT_TICK_TIME || LOOKING_FOR_PERF_ISSUES
			TickNodesTotal -= appSeconds();
#endif

			// we should not tick anim nodes if we are have not been rendered recently and are not updating when skel is not rendered (aka bUpdateSkelWhenNotRendered = FALSE )
			const UBOOL bShouldTickAnimNodes = (bRecentlyRendered || bTickAnimNodesWhenNotRendered);
			
			if( bShouldTickAnimNodes == TRUE )
			{
				INC_DWORD_STAT(STAT_SkelComponentTickNodesCount);
				TickAnimNodes((DeltaTime + AccumulatedDroppedDeltaTime) * TimeDilation);
			}

			// skel controls always need to be ticked.  And then on the specific skel control there is a flag to not update
			// if it has not been recently rendered.  We still pay the iteration cost.
			TickSkelControls((DeltaTime + AccumulatedDroppedDeltaTime) * TimeDilation);

#if PERF_SHOW_SKELETAL_MESH_COMPONENT_TICK_TIME || LOOKING_FOR_PERF_ISSUES
			TickNodesTotal += appSeconds();
			TickNodesTotal *= 1000.f;
#endif
		}
		AccumulatedDroppedDeltaTime = 0.0f;
	}
	else
	{
		AccumulatedDroppedDeltaTime += DeltaTime;
	}
	DeltaTime *= TimeDilation;

	// If we have cloth, apply wind forces to make it flutter, each frame.
	if(ClothSim)
	{
		// Do 'auto freeezing'
		if( bAutoFreezeClothWhenNotRendered )
		{
			// If we have not been rendered for a while, or we are fully animated, freeze cloth
			if ( !bRecentlyRendered || (ClothDynamicBlendWeight <= 0.0f) )
			{
				if ( !bClothFrozen )
				{
					SetClothFrozen(TRUE);
				}
			}
			else if ( bClothFrozen )
			{
				SetClothFrozen(FALSE);
			}
		}

		// If not frozen - update wind forces.
		if(!bClothFrozen)
		{
			UpdateClothWindForces(DeltaTime);
		}
	}

	if(SoftBodySim)
	{
		if(bAutoFreezeSoftBodyWhenNotRendered)
		{
			// If we have not been rendered for a while, and are not yet frozen, do it now
			if(!bRecentlyRendered && !bSoftBodyFrozen)
			{
				SetSoftBodyFrozen(TRUE);
			}
			// If we have been rendered recently, and are still frozen, unfreeze.
			else if(bRecentlyRendered && bSoftBodyFrozen)
			{
				SetSoftBodyFrozen(FALSE);
			}
		}
	}

	// Save this off before we call BeginDeferredUpdateTransform.
	const UBOOL bNeedsUpdateTransform = NeedsUpdateTransform();

	// See if we are going to need to update kinematics
	const UBOOL bUpdateKinematics = (!bUseSingleBodyPhysics && PhysicsAssetInstance && bUpdateKinematicBonesFromAnimation && !bNotUpdatingKinematicDueToDistance);

	// If we need it, find the up-to-date transform for this component. 
	FMatrix ParentTransform = FMatrix::Identity;
	// Work with an updated LocalToWorld matrix, as we might need one for bone controllers
	if( bNeedsUpdateTransform && Owner )
	{
		// We have a special case for when its attached to another SkelComp.
		if( AttachedToSkelComponent )
		{
			ParentTransform = AttachedToSkelComponent->CalcAttachedSkelCompMatrix(this);
		}
		else
		{
			ParentTransform = Owner->LocalToWorld();
		}
		
		// Update CachedParentToWorld
		SetParentToWorld(ParentTransform);
		// Updates LocalToWorld matrix based on CachedParentToWorld
		SetTransformedToWorld();
	}

	// Update component's LOD settings
	const UBOOL bLODHasChanged = UpdateLODStatus();

	// We can skip doing some work when using PHYS_RigidBody and we have physics that are asleep
	if(Owner && Owner->Physics == PHYS_RigidBody && (BodyInstance || PhysicsAssetInstance))
	{
		// Update count of how long physics for this actor has been asleep.
		const UBOOL bAsleep = !RigidBodyIsAwake();
		if(bAsleep)
		{
			FramesPhysicsAsleep++;
		}
		else
		{
			FramesPhysicsAsleep = 0;
		}
	}
	else
	{
		FramesPhysicsAsleep = 0;
	}

	// update the instanced influence weights if needed
	for (INT LODIdx=0; LODIdx<LODInfo.Num(); LODIdx++)
	{
		if( LODInfo(LODIdx).bNeedsInstanceWeightUpdate )
		{
			UpdateInstanceVertexWeights(LODIdx);
		}
	}

	// If we have been recently rendered, and bForceRefPose has been on for at least a frame, or the LOD changed, update bone matrices.
	if(((bRecentlyRendered || bUpdateSkelWhenNotRendered) && !(bForceRefpose && bOldForceRefPose)) || bLODHasChanged)
	{
		// Do not update bones if we are taking bone transforms from another SkelMeshComp
		if(!ParentAnimComponent && !bNoSkeletonUpdate)
		{
#if PERF_SHOW_SKELETAL_MESH_COMPONENT_TICK_TIME || LOOKING_FOR_PERF_ISSUES
			DOUBLE UpdatePoseStart = appSeconds();
#endif
			// Update the mesh-space bone transforms held in SpaceBases array from animation data.
			UpdateSkelPose( DeltaTime ); 

#if PERF_SHOW_SKELETAL_MESH_COMPONENT_TICK_TIME || LOOKING_FOR_PERF_ISSUES
			UpdatePoseTotal = (appSeconds() - UpdatePoseStart) * 1000.f;
#endif
		}
		else if (bUpdateMorphWhenParentAnimComponentExists)
		{
			UpdateMorph( DeltaTime );
		}


#if PERF_SHOW_SKELETAL_MESH_COMPONENT_TICK_TIME || LOOKING_FOR_PERF_ISSUES
		UpdateTransformTotal -= appSeconds();
#endif

		// If desired, force attachments into the correct position now.
		if( bForceUpdateAttachmentsInTick )
		{
			if( bNeedsUpdateTransform && Owner )
			{
				ConditionalUpdateTransform(ParentTransform);
			}
			else
			{
				ConditionalUpdateTransform();
			}
			UpdateChildComponents();
		}
		// Otherwise, make sure that we do call UpdateTransform later this frame, as that is where transforms are sent to rendering thread
		else
		{
			BeginDeferredUpdateTransform();
		}

#if PERF_SHOW_SKELETAL_MESH_COMPONENT_TICK_TIME || LOOKING_FOR_PERF_ISSUES		
		UpdateTransformTotal += appSeconds();
		UpdateTransformTotal *= 1000.f;
#endif
	}

	// Update bOldForceRefPose
	bOldForceRefPose = bForceRefpose;

	// If desired, update physics bodies associated with skeletal mesh component to match.
	// should not be in the above bUpdateSkelWhenNotRendered block so that physics gets properly updated if the bodies are moving due to other sources (e.g. actor movement)
	if( bUpdateKinematics )
	{
#if PERF_SHOW_SKELETAL_MESH_COMPONENT_TICK_TIME || LOOKING_FOR_PERF_ISSUES
		UpdateRBTotal -= appSeconds();
#endif

		UpdateRBBonesFromSpaceBases(LocalToWorld, FALSE, FALSE);

#if PERF_SHOW_SKELETAL_MESH_COMPONENT_TICK_TIME || LOOKING_FOR_PERF_ISSUES
		UpdateRBTotal += appSeconds();
		UpdateRBTotal *= 1000.f;
#endif
	}

	// Update fixed vertices in cloth to match graphics location.
	UpdateFixedClothVerts();

#if PERF_SHOW_SKELETAL_MESH_COMPONENT_TICK_TIME || LOOKING_FOR_PERF_ISSUES
	const DOUBLE TickTotal = (appSeconds() - TickStart) * 1000.f;
	if( GShouldLogOutAFrameOfSkelCompTick == TRUE )
	{
		static bool bShouldLogColumnHeadings = TRUE;
		if( bShouldLogColumnHeadings == TRUE )
		{
			bShouldLogColumnHeadings = FALSE;
			debugf(NAME_DevAnim,TEXT( "SkelMeshComp: Name SkelMeshName Owner TickTotal UpdatePoseTotal TickNodesTotal UpdateTransformTotal UpdateRBTotal" ) );
		}

		debugf(NAME_DevAnim,TEXT( "SkelMeshComp: %s %s %s %f %f %f %f %f" ), *this->GetPathName(), *SkeletalMesh->GetPathName(), *GetNameSafe(GetOwner()), TickTotal, UpdatePoseTotal, TickNodesTotal, UpdateTransformTotal, UpdateRBTotal );
	}
#endif
#if WITH_APEX
	TickApexClothing(DeltaTime);
#endif

#if !FINAL_RELEASE
	extern UBOOL GShouldLogOutAFrameOfSkelMeshLODs;
	if( GShouldLogOutAFrameOfSkelMeshLODs == TRUE )
	{
		if (SkeletalMesh)
		{		
			SkeletalMesh->DebugVerifySkeletalMeshLOD();
		}
	}

#if WITH_FACEFX_SDK
	extern UBOOL GShouldLogOutAFrameOfFaceFXDebug;
	extern UBOOL GShouldTraceFaceFX;
	if ( GShouldLogOutAFrameOfFaceFXDebug == TRUE )
	{
		if ( GShouldTraceFaceFX == TRUE )
		{
			// Once trace, please turn the log off since this does not need to be done for every skeletalmesh
			TraceFaceFX( TRUE );

			debugf(TEXT("============================================================"));
			GShouldLogOutAFrameOfFaceFXDebug = FALSE;
		}
	}

	extern UBOOL GShouldLogOutAFrameOfFaceFXBones;
	if ( GShouldLogOutAFrameOfFaceFXBones == TRUE )
	{
		DebugVerifyFaceFXBoneList();
	}
#endif

#endif // !FINAL_RELEASE
}
#endif

void USkeletalMeshComponent::TickAnimNodes(FLOAT DeltaTime)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	++TickTag;
	Animations->TotalWeightAccumulator = 1.f;
	for (INT Index = 0; Index < AnimTickArray.Num(); ++Index)
	{
		AnimTickArray(Index)->PreTickAnim();
	}

	for (INT Index = 0; Index < AnimTickArray.Num(); ++Index)
	{
		UAnimNode* const Node = AnimTickArray(Index);
		Node->bJustBecameRelevant = FALSE;
		Node->NodeTotalWeight = Min(Node->TotalWeightAccumulator,1.f);
		Node->TotalWeightAccumulator = 0.f;
		UBOOL bJustCeasedRelevant = FALSE;
		if (!Node->bRelevant && Node->NodeTotalWeight > ZERO_ANIMWEIGHT_THRESH)
		{
			Node->OnBecomeRelevant();
			Node->bRelevant = TRUE;
			Node->bJustBecameRelevant = TRUE;
		}
		else if (Node->bRelevant && Node->NodeTotalWeight <= ZERO_ANIMWEIGHT_THRESH)
		{
			Node->OnCeaseRelevant();
			Node->bRelevant = FALSE;
			bJustCeasedRelevant = TRUE;
		}

		if ((Node->bRelevant || bJustCeasedRelevant || !Node->bSkipTickWhenZeroWeight)
			&& (!bPauseAnims || Node->bTickDuringPausedAnims))
		{
			Node->NodeTickTag = TickTag;
			Node->TickAnim(DeltaTime);
		}
	}

	if (!bPauseAnims)
	{
		if (UAnimTree* Tree = Cast<UAnimTree>(Animations))
		{
			Tree->UpdateAnimNodeSeqGroups(DeltaTime);
		}
	}
	for (INT Index = 0; Index < AnimTickArray.Num(); ++Index)
	{
		AnimTickArray(Index)->PostTickAnim();
	}
#else
	// before start ticking, clear unused for released node from last tick
	// I can't do after tick since other component is still referencing - i.e. sound notifier
	UAnimNodeSlot::FlushReleasedSequenceNodes(this);

	// Get AnimTree, and if we are using saved pose, skip ticking altogether
	UAnimTree* RESTRICT AnimTree = Cast<UAnimTree>(Animations);
	if( AnimTree && AnimTree->bUseSavedPose && ParentAnimComponent )
	{
		return;
	}

	// SyncGroup pre tick update
	if( AnimTree )
	{
		AnimTree->SyncGroupPreTickUpdate();
	}

	check( AnimTickArray.Num() == AnimTickWeightsArray.Num() && AnimTickRelevancyArray.Num() == AnimTickArray.Num() );
	const INT AnimNodeCount = AnimTickArray.Num();

	// Reset weights
	appMemzero((BYTE*)AnimTickWeightsArray.GetData(), AnimNodeCount * sizeof(FLOAT));

	TickTag++;
	check(Animations->SkelComponent == this);

	AnimTickWeightsArray(0) = 1.f;

	for(INT i=0; i<AnimNodeCount; ++i)
	{
		INT& bRelevant = AnimTickRelevancyArray(i);
		const FLOAT& NodeWeight = AnimTickWeightsArray(i);

		// Call final blend relevancy notifications
		if( !bRelevant )
		{
			// Node not relevant, skip to next one
			if( NodeWeight <= ZERO_ANIMWEIGHT_THRESH )
			{
				continue;
			}
			// node becoming relevant this frame.
			else
			{
				bRelevant = TRUE;

				UAnimNode* Node = AnimTickArray(i);
				Node->bRelevant = TRUE;
				Node->bJustBecameRelevant = TRUE;
				Node->OnBecomeRelevant();
			}
		}
		else
		{
			UAnimNode* Node = AnimTickArray(i);

			if( NodeWeight <= ZERO_ANIMWEIGHT_THRESH )
			{
				bRelevant = FALSE;

				// Node is not going to be ticked, but still update NodeTickTag, if we do things in OnCeaseRelevant that rely on that.
				Node->NodeTickTag = TickTag;
				Node->OnCeaseRelevant();
				Node->bRelevant = FALSE;
				Node->bJustBecameRelevant = FALSE;
				// Update the node's new weight too.
				Node->NodeTotalWeight = NodeWeight;

				// not relevant, not going to be ticked, go to next one.
				continue;
			}

			Node->bJustBecameRelevant = FALSE;
		}

		// Clear just became relevant flag
		UAnimNode* Node = AnimTickArray(i);
		// Set proper weight on the node.
		Node->NodeTotalWeight = NodeWeight;

		// Call Deferred InitAnim if we have to.
		if( Node->NodeInitTag != InitTag )
		{
			Node->NodeInitTag = InitTag;
			Node->DeferredInitAnim();
		}

		// If we are not skipping because of zero weight, call the Tick function.
		// Also check if all anims are paused, or this is ticked anyway
		if( !bPauseAnims || Node->bTickDuringPausedAnims )
		{
			Node->NodeTickTag = TickTag;

#if !FINAL_RELEASE && PERF_SHOW_ANIMNODE_TICK_TIMES
			DOUBLE Start = 0.f;
			if( GShouldLogOutAFrameOfSkelCompTick )
			{
				Start = appSeconds();
			}
#endif

			// Call Tick() on node, to update child weights.
			Node->TickAnim(DeltaTime);

#if !FINAL_RELEASE && PERF_SHOW_ANIMNODE_TICK_TIMES
			if( GShouldLogOutAFrameOfSkelCompTick )
			{
				DOUBLE End = appSeconds();
				debugf(TEXT("-- %s - %s:\t%fms"), SkeletalMesh?*SkeletalMesh->GetName():TEXT("None"), *Node->GetName(), (End-Start)*1000.f);
			}
#endif
		}
	}

	// Handle Nodes that should always be ticked even when not relevant.
	INT NumAlwaysTickNode = AnimAlwaysTickArray.Num();
	for(INT i=0; i<AnimAlwaysTickArray.Num(); i++)
	{
		UAnimNode* Node = AnimAlwaysTickArray(i);

		// Call Deferred InitAnim if we have to.
		if( Node->NodeInitTag != InitTag )
		{
			Node->NodeInitTag = InitTag;
			Node->DeferredInitAnim();
		}

		// Only tick nodes which haven't been ticked previously.
		if( Node->NodeTickTag != TickTag )
		{
			Node->NodeTickTag = TickTag;
			Node->TickAnim(DeltaTime);

			// If NodeCount changed, one or more nodes have been removed.
			// Restart from beginning in that case.
			if( NumAlwaysTickNode != AnimAlwaysTickArray.Num() )
			{
				i = 0;
				// Set new size
				NumAlwaysTickNode = AnimAlwaysTickArray.Num();
			}
		}
	}

	// After all nodes have been ticked, and weights have been updated, take another pass for AnimNodeSequence groups.
	// (Anim Synchronization, and notification groups).
	if( AnimTree && !bPauseAnims)
	{
		SCOPE_CYCLE_COUNTER(STAT_AnimSyncGroupTime);
		AnimTree->UpdateAnimNodeSeqGroups(DeltaTime);
	}
#endif
}

/** Update the PredictedLODLevel and MaxDistanceFactor in the component from its MeshObject. */
