/*=============================================================================
	UnAnimPlay.cpp: Skeletal mesh animation  - UAnimNodeSequence implementation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/ 

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "AnimationEncodingFormat.h"
#endif

IMPLEMENT_CLASS(UAnimNodeSequenceBlendBase);
IMPLEMENT_CLASS(UAnimNodeSequenceBlendByAim);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)

static_assert(sizeof(FAnimInfo) == 0x10);
static_assert(sizeof(FAnimBlendInfo) == 0x1c);
static_assert(offsetof(FAnimBlendInfo, AnimInfo) == 0x08);
static_assert(offsetof(FAnimBlendInfo, Weight) == 0x18);
static_assert(offsetof(UAnimNodeSequenceBlendBase, Anims) == 0x140);
static_assert(offsetof(UAnimNodeSequenceBlendByAim, Aim) == 0x14c);
static_assert(offsetof(UAnimNodeSequenceBlendByAim, AnimName_LU) == 0x16c);
static_assert(offsetof(UAnimNodeSequenceBlendByAim, AnimName_RD) == 0x1ac);

void UAnimNodeSequenceBlendBase::InitAnim(USkeletalMeshComponent* MeshComp, UAnimNodeBlendBase* Parent)
{
	Super::InitAnim(MeshComp, Parent);
	CheckAnimsUpToDate();
}

void UAnimNodeSequenceBlendBase::AnimSetsUpdated()
{
	Super::AnimSetsUpdated();
	CheckAnimsUpToDate();
}

void UAnimNodeSequenceBlendBase::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	CheckAnimsUpToDate();
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UAnimNodeSequenceBlendBase::SetAnimInfo(FName SequenceName, FAnimInfo& Info)
{
	if (SequenceName != NAME_None && SkelComponent && SkelComponent->SkeletalMesh)
	{
		if (UAnimSequence* Sequence = SkelComponent->FindAnimSequence(SequenceName))
		{
			Info.AnimSeqName = SequenceName;
			Info.AnimSeq = Sequence;
			Info.AnimLinkupIndex = Sequence->GetAnimSet()->GetMeshLinkupIndex(SkelComponent->SkeletalMesh);
			return;
		}
	}

	Info.AnimSeqName = NAME_None;
	Info.AnimSeq = NULL;
	Info.AnimLinkupIndex = INDEX_NONE;
}

void UAnimNodeSequenceBlendBase::CheckAnimsUpToDate()
{
	UBOOL bPlaybackSequenceFound = FALSE;
	for (INT Index = 0; Index < Anims.Num(); ++Index)
	{
		FAnimBlendInfo& Blend = Anims(Index);
		SetAnimInfo(Blend.AnimName, Blend.AnimInfo);
		if (!bPlaybackSequenceFound && Blend.AnimInfo.AnimSeq)
		{
			SetAnim(Blend.AnimName);
			bPlaybackSequenceFound = AnimSeq != NULL;
		}
	}
}

void UAnimNodeSequenceBlendBase::GetBoneAtoms(FBoneAtomArray& Atoms, const TArray<BYTE>& DesiredBones, FBoneAtom& RootMotionDelta, INT& bHasRootMotion, FCurveKeyArray& CurveKeys)
{
	if (GetCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num()))
	{
		return;
	}

	INT LastIndex = INDEX_NONE;
	for (INT Index = 0; Index < Anims.Num(); ++Index)
	{
		FAnimBlendInfo& Blend = Anims(Index);
		if (Blend.Weight > ZERO_ANIMWEIGHT_THRESH)
		{
			if (Blend.Weight >= 1.f - ZERO_ANIMWEIGHT_THRESH)
			{
				GetAnimationPose(Blend.AnimInfo.AnimSeq, Blend.AnimInfo.AnimLinkupIndex,
					Atoms, DesiredBones, RootMotionDelta, bHasRootMotion, CurveKeys);
				SaveCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num());
				return;
			}
			LastIndex = Index;
		}
	}

	FBoneAtomArray ChildAtoms;
	if (LastIndex != INDEX_NONE)
	{
		ChildAtoms.Add(SkelComponent->SkeletalMesh->RefSkeleton.Num());
	}
	UBOOL bFirstPose = TRUE;
	for (INT Index = 0; Index <= LastIndex; ++Index)
	{
		FAnimBlendInfo& Blend = Anims(Index);
		if (!(Blend.Weight > ZERO_ANIMWEIGHT_THRESH))
		{
			continue;
		}

		FBoneAtom ChildRootMotion;
		GetAnimationPose(Blend.AnimInfo.AnimSeq, Blend.AnimInfo.AnimLinkupIndex,
			ChildAtoms, DesiredBones, ChildRootMotion, bHasRootMotion, CurveKeys);

		// The sequence owner returns root availability per sample, not the blend-base root-weight sum.
		const ScalarRegister Weight(Blend.Weight);
		if (bHasRootMotion)
		{
			if (bFirstPose)
			{
				RootMotionDelta = ChildRootMotion * Weight;
			}
			else
			{
				RootMotionDelta.AccumulateWithShortestRotation(ChildRootMotion, Weight);
			}
			if (Index == LastIndex)
			{
				RootMotionDelta.NormalizeRotation();
			}
		}

		for (INT DesiredIndex = 0; DesiredIndex < DesiredBones.Num(); ++DesiredIndex)
		{
			const INT Bone = DesiredBones(DesiredIndex);
			if (bFirstPose)
			{
				Atoms(Bone) = ChildAtoms(Bone) * Weight;
			}
			else
			{
				Atoms(Bone).AccumulateWithShortestRotation(ChildAtoms(Bone), Weight);
			}
			if (Index == LastIndex)
			{
				Atoms(Bone).NormalizeRotation();
			}
		}
		bFirstPose = FALSE;
	}

	SaveCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num());
}

namespace
{
enum ERetailAimClip
{
	Aim_LU, Aim_LC, Aim_LD, Aim_CU, Aim_CC, Aim_CD, Aim_RU, Aim_RC, Aim_RD, AimClipCount
};

FLOAT ResolveRetailSequenceAimAxis(FLOAT Value, FLOAT Offset, const FVector2D& Range)
{
	if ((!GIsEditor || GIsGame) && Offset != 0.f)
	{
		Value -= Offset;
		while (Value >= 2.f)
		{
			Value -= 4.f;
		}
		while (Value < -2.f)
		{
			Value += 4.f;
		}
	}
	if (Value < 0.f && Range.X != 0.f)
	{
		Value /= Abs(Range.X);
	}
	if (Value > 0.f && Range.Y != 0.f)
	{
		Value /= Range.Y;
	}
	if (Value < -1.f)
	{
		return -1.f;
	}
	if (Value > 1.f)
	{
		return 1.f;
	}
	return Value;
}
}

void UAnimNodeSequenceBlendByAim::CheckAnimsUpToDate()
{
	check(Anims.Num() == AimClipCount);
	const FName ClipNames[AimClipCount] = {
		AnimName_LU, AnimName_LC, AnimName_LD, AnimName_CU, AnimName_CC,
		AnimName_CD, AnimName_RU, AnimName_RC, AnimName_RD
	};
	for (INT Index = 0; Index < AimClipCount; ++Index)
	{
		Anims(Index).AnimName = ClipNames[Index];
	}
	Super::CheckAnimsUpToDate();
}

FVector2D UAnimNodeSequenceBlendByAim::GetAim()
{
	return Aim;
}

void UAnimNodeSequenceBlendByAim::TickAnim(FLOAT DeltaSeconds)
{
	if (bRelevant)
	{
		const FVector2D Input = GetAim();
		FLOAT X = ResolveRetailSequenceAimAxis(Input.X, AngleOffset.X, HorizontalRange);
		FLOAT Y = ResolveRetailSequenceAimAxis(Input.Y, AngleOffset.Y, VerticalRange);
		if ((X < 0.f || X >= 0.f) && (Y < 0.f || Y >= 0.f))
		{
			const UBOOL bLeft = X < 0.f;
			const UBOOL bDown = Y < 0.f;
			const INT X0 = bLeft ? Aim_LU : Aim_CU;
			const INT X1 = bLeft ? Aim_CU : Aim_RU;
			const INT Y0 = bDown ? 2 : 1;
			const INT Y1 = Y0 - 1;
			X += bLeft ? 1.f : 0.f;
			Y += bDown ? 1.f : 0.f;

			for (INT Index = 0; Index < AimClipCount; ++Index)
			{
				Anims(Index).Weight = 0.f;
			}
			Anims(X0 + Y0).Weight = BiLerp(1.f, 0.f, 0.f, 0.f, X, Y);
			Anims(X1 + Y0).Weight = BiLerp(0.f, 1.f, 0.f, 0.f, X, Y);
			Anims(X0 + Y1).Weight = BiLerp(0.f, 0.f, 1.f, 0.f, X, Y);
			Anims(X1 + Y1).Weight = BiLerp(0.f, 0.f, 0.f, 1.f, X, Y);
		}
	}
	Super::TickAnim(DeltaSeconds);
}

FLOAT UAnimNodeSequenceBlendByAim::GetSliderPosition(INT SliderIndex, INT ValueIndex)
{
	return 0.5f + (ValueIndex == 0 ? Aim.X * 0.5f : Aim.Y * -0.5f);
}

void UAnimNodeSequenceBlendByAim::HandleSliderMove(INT SliderIndex, INT ValueIndex, FLOAT NewSliderValue)
{
	if (ValueIndex == 0)
	{
		Aim.X = (NewSliderValue - 0.5f) * 2.f;
	}
	else
	{
		Aim.Y = (NewSliderValue - 0.5f) * -2.f;
	}
}

FString UAnimNodeSequenceBlendByAim::GetSliderDrawValue(INT SliderIndex)
{
	return FString::Printf(TEXT("%0.2f,%0.2f"), Aim.X, Aim.Y);
}

#endif

/**
 * Set custom animation root bone options.
 */
void UAnimNodeSequence::SetRootBoneAxisOption(BYTE AxisX, BYTE AxisY, BYTE AxisZ)
{
	RootBoneOption[0] = AxisX;
	RootBoneOption[1] = AxisY;
	RootBoneOption[2] = AxisZ;

	// Force an update on cached animation, because that affects root bone atom.
	ConditionalClearCachedData();
}

/**
 * Set custom animation root bone options.
 */
void UAnimNodeSequence::SetRootBoneRotationOption(BYTE AxisX, BYTE AxisY, BYTE AxisZ)
{
	RootRotationOption[0] = AxisX; // Roll
	RootRotationOption[1] = AxisY; // Pitch
	RootRotationOption[2] = AxisZ; // Yaw

	// Force an update on cached animation, because that affects root bone atom.
	ConditionalClearCachedData();
}

FLOAT UAnimNodeSequence::GetSliderPosition(INT SliderIndex, INT ValueIndex)
{
	check(0 == SliderIndex && 0 == ValueIndex);

	if( AnimSeq && AnimSeq->SequenceLength > 0.f )
	{
		return (CurrentTime / AnimSeq->SequenceLength);
	}
	return 0.f;
}

void UAnimNodeSequence::HandleSliderMove(INT SliderIndex, INT ValueIndex, FLOAT NewSliderValue)
{
	check(0 == SliderIndex && 0 == ValueIndex);

	if( !AnimSeq || AnimSeq->SequenceLength == 0.f )
	{
		return;
	}

	const FLOAT NewTime = NewSliderValue * AnimSeq->SequenceLength;
	SetPosition(NewTime, FALSE);
}

FString UAnimNodeSequence::GetSliderDrawValue(INT SliderIndex)
{
	check(0 == SliderIndex);

	if( !AnimSeq || AnimSeq->SequenceLength == 0.f )
	{
		return FString::Printf(TEXT("N/A"));
	}

	return FString::Printf(TEXT("Pos: %3.2f%%, Time: %3.2fs"), (CurrentTime/AnimSeq->SequenceLength)*100.f, CurrentTime);
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void UAnimNodeSequence::BeginDestroy()
{
	// make sure we're not still trying to play a camera anim
	if (ActiveCameraAnimInstance)
	{
		StopCameraAnim();
	}

	Super::BeginDestroy();
}

void UAnimNodeSequence::DeferredInitAnim()
{
	Super::DeferredInitAnim();

	SetAnim( AnimSeqName );
}

/** Returns the camera associated with the skelmesh's owner, if any. */
ACamera* UAnimNodeSequence::GetPlayerCamera() const
{
	if (SkelComponent != NULL)
	{
		AActor* const Owner = SkelComponent->GetOwner();

		if (Owner != NULL)
		{
			APawn* const Pawn = Owner->GetAPawn();
			if ( (Pawn != NULL) && (Pawn->Controller != NULL) )
			{
				APlayerController* const PC = Pawn->Controller->GetAPlayerController();

				if (PC != NULL)
				{
					return PC->PlayerCamera;
				}
			}
		}
	}

	return NULL;
}

/** Starts playing any camera anim we want to play in conjunction with this anim. */
void UAnimNodeSequence::StartCameraAnim()
{
	if (CameraAnim != NULL)
	{
		ACamera* Cam = GetPlayerCamera();
		if (Cam)
		{
			// let's be sure we aren't somehow stomping our reference to a playing anim
			if (ActiveCameraAnimInstance != NULL)
			{
				StopCameraAnim();
			}

			// start our desired anim
			ActiveCameraAnimInstance = Cam->PlayCameraAnim(CameraAnim, CameraAnimPlayRate, CameraAnimScale, CameraAnimBlendInTime, CameraAnimBlendOutTime, bLoopCameraAnim, bRandomizeCameraAnimLoopStartTime);
			if (ActiveCameraAnimInstance != NULL)
			{
				// we don't want this deallocated behind our backs.  necessary since we're pooling the instances.
				ActiveCameraAnimInstance->bAutoReleaseWhenFinished = FALSE;
				ActiveCameraAnimInstance->RegisterAnimNode(this);
			}
		}
	}
}

/** Stops playing any active camera anim playing in conjunction with this anim. */
void UAnimNodeSequence::StopCameraAnim()
{
	if (ActiveCameraAnimInstance != NULL)
	{
		ActiveCameraAnimInstance->Stop(TRUE);
		ActiveCameraAnimInstance->bAutoReleaseWhenFinished = TRUE;
		ActiveCameraAnimInstance = NULL;
	}
}

void UAnimNodeSequence::ResetAnimNodeToSource(UAnimNode *SourceNode)
{
	Super::ResetAnimNodeToSource(SourceNode);

	UAnimNodeSequence* SourceSequence = Cast<UAnimNodeSequence>(SourceNode);
	if (SourceSequence)
	{
		bPlaying = SourceSequence->bPlaying;
	}
}

////////////////////////////////
// Actor latent function

/************************************************************************************
 * UAnimNodeSequenceBlendBase
 ***********************************************************************************/

void UAnimNodeSequenceBlendBase::CheckAnimsUpToDate()
{
	// Make sure animations are up to date
	const	INT		NumAnims		= Anims.Num();
			UBOOL	bUpdatedSeqNode = FALSE;

	for(INT i=0; i<NumAnims; i++)
	{
		SetAnimInfo(Anims(i).AnimName, Anims(i).AnimInfo);

		if( !bUpdatedSeqNode && Anims(i).AnimInfo.AnimSeq != NULL )
		{
			// Ensure AnimNodeSequence playback compatibility by setting one animation
			// The node will use this animation for timing and notifies.
			SetAnim(Anims(i).AnimName);
			bUpdatedSeqNode = (AnimSeq != NULL);
		}
	}
}

/** Get AnimInfo total weight */
FLOAT UAnimNodeSequenceBlendBase::GetAnimInfoTotalWeight()
{
	FLOAT TotalWeight = 0.f;
	const INT NumAnims = Anims.Num();
	for(INT i=0; i<NumAnims; i++)
	{
		TotalWeight += Anims(i).Weight;
	}
	return TotalWeight;
}

/**
 * Init anim tree.
 * Make sure animation references are up to date.
 */
void UAnimNodeSequenceBlendBase::InitAnim(USkeletalMeshComponent* MeshComp, UAnimNodeBlendBase* Parent)
{
	START_INITANIM_TIMER
	{
		EXCLUDE_PARENT_TIME
		// Call Super version first, because that's where SkeletalMeshComponent reference is set (see UAnimNode::InitAnim()).
		Super::InitAnim(MeshComp, Parent);
	}

	// Clear references instantly, re-cache in DeferredInitAnim()
	INT const NumAnims = Anims.Num();
	for(INT i=0; i<NumAnims; i++)
	{
		FName OldName = Anims(i).AnimName;
		SetAnimInfo(NAME_None, Anims(i).AnimInfo);
		Anims(i).AnimName = OldName;
	}	

	// Make sure weights sum up to one
	// If all child weights are zero - set the first one to the active child.
	FLOAT const ChildWeightSum = GetAnimInfoTotalWeight();
	if( ChildWeightSum <= ZERO_ANIMWEIGHT_THRESH )
	{
		Anims(0).Weight = 1.f;
	}
}

/** Deferred Initialization, called only when the node is relevant in the tree. */
void UAnimNodeSequenceBlendBase::DeferredInitAnim()
{
	Super::DeferredInitAnim();

	// Make sure animations are up to date
	CheckAnimsUpToDate();
}

/** AnimSets have been updated, update all animations */
void UAnimNodeSequenceBlendBase::AnimSetsUpdated()
{
	Super::AnimSetsUpdated();

	// Clear references instantly, re-cache in DeferredInitAnim()
	INT const NumAnims = Anims.Num();
	for(INT i=0; i<NumAnims; i++)
	{
		FName OldName = Anims(i).AnimName;
		SetAnimInfo(NAME_None, Anims(i).AnimInfo);
		Anims(i).AnimName = OldName;
	}	
}


/**
 * A property has been changed from the editor
 * Make sure animation references are up to date.
 */
void UAnimNodeSequenceBlendBase::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
#if 0
	debugf(TEXT("* PostEditChange on %s"), *GetFName());
#endif

	// Make sure animations are up to date
	CheckAnimsUpToDate();

	Super::PostEditChangeProperty(PropertyChangedEvent);
}


/** 
 * Set a new animation by name.
 * This will find the UAnimationSequence by name, from the list of AnimSets specified in the SkeletalMeshComponent and cache it.
 */
void UAnimNodeSequenceBlendBase::SetAnimInfo(FName InSequenceName, FAnimInfo& InAnimInfo)
{
	UBOOL bFailed = FALSE;

#if 0
	debugf(TEXT("** SetAnimInfo %s on %s"), *InSequenceName, *GetFName());
#endif

	// if not valid, reset
	if( InSequenceName == NAME_None || !SkelComponent || !SkelComponent->SkeletalMesh )
	{
		bFailed = TRUE;
	}

	if( !bFailed )
	{
		InAnimInfo.AnimSeq = SkelComponent->FindAnimSequence(InSequenceName);
		if( InAnimInfo.AnimSeq != NULL )
		{
			InAnimInfo.AnimSeqName = InSequenceName;
			
			UAnimSet* AnimSet = InAnimInfo.AnimSeq->GetAnimSet();

			InAnimInfo.AnimLinkupIndex = AnimSet->GetMeshLinkupIndex(SkelComponent->SkeletalMesh);

			check(InAnimInfo.AnimLinkupIndex != INDEX_NONE);
			check(InAnimInfo.AnimLinkupIndex < AnimSet->LinkupCache.Num());

			FAnimSetMeshLinkup* AnimLinkup = &AnimSet->LinkupCache(InAnimInfo.AnimLinkupIndex);

			check(AnimLinkup->BoneToTrackTable.Num() == SkelComponent->SkeletalMesh->RefSkeleton.Num());

#if !FINAL_RELEASE
			// If we're tracing animation usage, set bHasBeenUsed to be TRUE
			extern UBOOL GShouldTraceAnimationUsage;
			if ( GShouldTraceAnimationUsage )
			{
				if ( InAnimInfo.AnimSeq->bHasBeenUsed == FALSE )
				{
					InAnimInfo.AnimSeq->bHasBeenUsed = TRUE;
				}
			}
#endif
		}
		else
		{
			bFailed = TRUE;
		}
	}

	if( bFailed )
	{
		// See if we should bypass the error message
		const UBOOL bDisableWarning = bDisableWarningWhenAnimNotFound || (SkelComponent && SkelComponent->bDisableWarningWhenAnimNotFound);

		// If InSequenceName == NAME_None, it's not really error... it was intentional! :)
		if( InSequenceName != NAME_None && !bDisableWarning )
		{
			AActor* Owner = SkelComponent ? SkelComponent->GetOwner() : NULL;

			debugf(NAME_Warning, TEXT("%s - Failed, with animsequence '%s' on SkeletalMeshComponent: '%s' whose owner is: '%s' and is of type '%s'"), 
				*GetName(), 
				*InSequenceName.ToString(), 
				SkelComponent ? *SkelComponent->GetName() : TEXT("None"),
				Owner ? *Owner->GetName() : TEXT("None"),
				SkelComponent ? *SkelComponent->TemplateName.ToString() : TEXT("None")
				);
		}

		InAnimInfo.AnimSeqName		= NAME_None;
		InAnimInfo.AnimSeq			= NULL;
		InAnimInfo.AnimLinkupIndex	= INDEX_NONE;
	}
}


/** Update animation usage **/
void UAnimNodeSequenceBlendBase::UpdateAnimationUsage( FLOAT DeltaSeconds )
{
#if !FINAL_RELEASE
	extern UBOOL GShouldTraceAnimationUsage;
	if ( GShouldTraceAnimationUsage )
	{
		if ( SkelComponent && SkelComponent->bRecentlyRendered && AnimSeq )
		{
			for(INT i=0; i<Anims.Num(); i++)
			{
				if ( Anims(i).AnimInfo.AnimSeq )
				{
					Anims(i).AnimInfo.AnimSeq->UseScore += NodeTotalWeight*Anims(i).Weight*DeltaSeconds*Min(SkelComponent->MaxDistanceFactor, 1.f);
//					debugf(TEXT("%s : %s(%s) - Score(%0.6f), DisplayFactor(%0.2f)"), *SkelComponent->GetOwner()->GetName(), *Anims(i).AnimInfo.AnimSeq->GetAnimSet()->GetName(), *Anims(i).AnimInfo.AnimSeq->SequenceName.GetNameString(), Anims(i).AnimInfo.AnimSeq->UseScore, SkelComponent->MaxDistanceFactor);
				}
			}
		}
	}
#endif
}

/**
 * Blends together the animations of this node based on the Weight in each element of the Anims array.
 *
 * @param	Atoms			Output array of relative bone transforms.
 * @param	DesiredBones	Indices of bones that we want to return. Note that bones not in this array will not be modified, so are not safe to access! 
 *							This array must be in strictly increasing order.
 */
void UAnimNodeSequenceBlendBase::GetBoneAtoms(FBoneAtomArray& Atoms, const TArray<BYTE>& DesiredBones, FBoneAtom& RootMotionDelta, INT& bHasRootMotion, FCurveKeyArray& CurveKeys)
{
	START_GETBONEATOM_TIMER

	// See if results are cached.
	if( GetCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num()) )
	{
		return;
	}

	const INT NumAnims = Anims.Num();

#if !FINAL_RELEASE
	if( NumAnims == 0 )
	{
		debugf(TEXT("UAnimNodeSequenceBlendBase::GetBoneAtoms - %s - Anims array is empty!"), *GetName());
		RootMotionDelta.SetIdentity();
		bHasRootMotion	= 0;
		FillWithRefPose(Atoms, DesiredBones, SkelComponent->SkeletalMesh->RefSkeleton);
		return;
	}
#endif

#if !FINAL_RELEASE
	FLOAT TotalWeight = GetAnimInfoTotalWeight();

	// Check all children weights sum to 1.0
	if( Abs(TotalWeight - 1.f) > ZERO_ANIMWEIGHT_THRESH )
	{
		check( FALSE );
		debugf(TEXT("WARNING: UAnimNodeSequenceBlendBase (%s) has Children weights which do not sum to 1.0."), *GetName());

		for(INT i=0; i<NumAnims; i++)
		{
			debugf(TEXT("Pose: %d Weight: %f"), i, Anims(i).Weight);
		}

		debugf(TEXT("Total Weight: %f"), TotalWeight);
		//@todo - adjust first node weight to 

		RootMotionDelta.SetIdentity();
		bHasRootMotion	= 0;
		FillWithRefPose(Atoms, DesiredBones, SkelComponent->SkeletalMesh->RefSkeleton);
		return;
	}
#endif

	// Find index of the last child with a non-zero weight.
	INT LastChildIndex = INDEX_NONE;
	for(INT i=0; i<NumAnims; i++)
	{
		if( Anims(i).Weight > ZERO_ANIMWEIGHT_THRESH )
		{
			// If this is the only child with any weight, pass Atoms array into it directly.
			if( Anims(i).Weight >= (1.f - ZERO_ANIMWEIGHT_THRESH) )
			{
				GetAnimationPose(Anims(i).AnimInfo.AnimSeq, Anims(i).AnimInfo.AnimLinkupIndex, Atoms, DesiredBones, RootMotionDelta, bHasRootMotion, CurveKeys);
				SaveCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num());
				return;
			}
			LastChildIndex = i;
		}
	}
	check(LastChildIndex != INDEX_NONE);

	// We don't allocate this array until we need it.
	FBoneAtomArray ChildAtoms;
	UBOOL bNoChildrenYet = TRUE;

	// Children Curve Keys for blending later
	FArrayCurveKeyArray	ChildrenCurveKeys;
	ChildrenCurveKeys.AddZeroed(Anims.Num());

	// Root Motion
	FBoneAtom ExtractedRootMotion;

	// Iterate over each child getting its atoms, scaling them and adding them to output (Atoms array)
	for(INT i=0; i<=LastChildIndex; i++)
	{
		ScalarRegister VAnimWeight(Anims(i).Weight);

		// If this child has non-zero weight, blend it into accumulator.
		if( Anims(i).Weight > ZERO_ANIMWEIGHT_THRESH )
		{
			// Do need to request atoms, so allocate array here.
			if( ChildAtoms.Num() == 0 )
			{
				const INT NumAtoms = SkelComponent->SkeletalMesh->RefSkeleton.Num();
				check(NumAtoms == Atoms.Num());
				ChildAtoms.Add(NumAtoms);
			}

			check(ChildAtoms.Num() == Atoms.Num());

			// Get Animation pose
			GetAnimationPose(Anims(i).AnimInfo.AnimSeq, Anims(i).AnimInfo.AnimLinkupIndex, ChildAtoms, DesiredBones, ExtractedRootMotion, bHasRootMotion, ChildrenCurveKeys(i));

			if( bHasRootMotion )
			{
				// Accumulate weighted Root Motion
				if( bNoChildrenYet )
				{
					RootMotionDelta = ExtractedRootMotion * VAnimWeight;
				}
				else
				{
					RootMotionDelta.AccumulateWithShortestRotation(ExtractedRootMotion, VAnimWeight);
				}

				// If Last Child, normalize rotation quaternion
				if( i == LastChildIndex )
				{
					RootMotionDelta.NormalizeRotation();
				}
		
#if 0 // Debug Root Motion
				if( !RMD.GetTranslation().IsZero() )
				{
					const FVector RDTW = RMD.GetTranslation() * Anims(i).Weight;
					debugf(TEXT("%3.2f %s: Added weighted root motion translation: %3.2f, vect: %s"), GWorld->GetTimeSeconds(), *GetFName(), RDTW.Size(), *RDTW.ToString());
				}
#endif
			}

			for(INT j=0; j<DesiredBones.Num(); j++)
			{
				const INT BoneIndex = DesiredBones(j);

				// We just write the first childrens' atoms into the output array. Avoids zero-ing it out.
				if( bNoChildrenYet )
				{
					Atoms(BoneIndex) = ChildAtoms(BoneIndex) * VAnimWeight;
				}
				else
				{
					// To ensure the 'shortest route', we make sure the dot product between the accumulator and the incoming child atom is positive.
					Atoms(BoneIndex).AccumulateWithShortestRotation(ChildAtoms(BoneIndex), VAnimWeight);
				}

				// If last child - normalize the rotation quaternion now.
				if( i == LastChildIndex )
				{
					Atoms(BoneIndex).NormalizeRotation();
				}
			}

			bNoChildrenYet = FALSE;
		}
	}

	if (GIsEditor || SkelComponent->bRecentlyRendered)
	{
		FCurveKeyArray NewCurveKeys;
		// returns result of blending
		if ( ChildrenCurveKeys.Num() > 1 &&  BlendCurveWeights(ChildrenCurveKeys, NewCurveKeys)  > 0 )
		{
			CurveKeys += NewCurveKeys;
		}
		else if (ChildrenCurveKeys.Num() == 1)
		{
			CurveKeys += ChildrenCurveKeys(0);
		}

#if WITH_EDITORONLY_DATA
	#if !FINAL_RELEASE
		if ( GIsEditor )
		{
			if (ChildrenCurveKeys.Num() == 1)
			{
				LastUpdatedAnimMorphKeys = ChildrenCurveKeys(0);
			}
			else
			{
				LastUpdatedAnimMorphKeys = NewCurveKeys;
			}
		}
	#endif
#endif // WITH_EDITORONLY_DATA
	}

	SaveCachedResults(Atoms, RootMotionDelta, bHasRootMotion, CurveKeys, DesiredBones.Num());
}

/** 
* Resolve conflicts for blend curve weights if same morph target exists 
*
* @param	InChildrenCurveKeys	Array of curve keys for children. The index should match up with Children.
* @param	OutCurveKeys		Result output after blending is resolved
* 
* @return	Number of new addition to OutCurveKeys
*/
INT UAnimNodeSequenceBlendBase::BlendCurveWeights(const FArrayCurveKeyArray& InChildrenCurveKeys, FCurveKeyArray& OutCurveKeys)
{
	check(InChildrenCurveKeys.Num() == Anims.Num());

	// Make local version so that I can edit
	FArrayCurveKeyArray ChildrenCurveKeys = InChildrenCurveKeys;
	extern const FLOAT MinMorphBlendWeight;

	TMap<FName, FLOAT> CurveKeyMap;

	// if same target found, accumulate 
	// technically you can have one TArray for holding all childrens' key, but 
	// just in case in future we need to know which children has which information
	for (INT I=0; I<ChildrenCurveKeys.Num(); ++I)
	{
		const FCurveKeyArray& LocalCurveKeyArray = ChildrenCurveKeys(I);

		if ( Anims(I).Weight > MinMorphBlendWeight )
		{
			const FLOAT ChildBlendWeight = Anims(I).Weight; 

			for (INT J=0; J<LocalCurveKeyArray.Num(); ++J)
			{
				if ( LocalCurveKeyArray(J).Weight > MinMorphBlendWeight )
				{
					FLOAT * Weight = CurveKeyMap.Find(LocalCurveKeyArray(J).CurveName);
					// if the weight is found, add
					if ( Weight ) 
					{
						*Weight += LocalCurveKeyArray(J).Weight*ChildBlendWeight;
					}
					else // otherwise, add to the map
					{
						CurveKeyMap.Set(LocalCurveKeyArray(J).CurveName, LocalCurveKeyArray(J).Weight*ChildBlendWeight);
					}
				}
			}
		}
	}

	INT TotalKeys=0;
	// now iterate through and add to the array
	for (TMap<FName, FLOAT>::TConstIterator Iter(CurveKeyMap); Iter; ++Iter)
	{
		if ( Iter.Value() > MinMorphBlendWeight )
		{
//			debugf(TEXT("NodeName:%s, CurveName:%s, Value:%0.2f"), *NodeName.GetNameString(), *Iter.Key().GetNameString(), Iter.Value());
			OutCurveKeys.AddItem(FCurveKey(Iter.Key(), Iter.Value()));
			++TotalKeys;
		}
	}

	return TotalKeys;
}


/************************************************************************************
 * UAnimNodeSequenceBlendByAim
 ***********************************************************************************/

void UAnimNodeSequenceBlendByAim::CheckAnimsUpToDate()
{
	// Make sure animations are properly set
	Anims(0).AnimName = AnimName_LU;
	Anims(1).AnimName = AnimName_LC;
	Anims(2).AnimName = AnimName_LD;
	Anims(3).AnimName = AnimName_CU;
	Anims(4).AnimName = AnimName_CC;
	Anims(5).AnimName = AnimName_CD;
	Anims(6).AnimName = AnimName_RU;
	Anims(7).AnimName = AnimName_RC;
	Anims(8).AnimName = AnimName_RD;

	Super::CheckAnimsUpToDate();
}

/** Override this function in a subclass, and return normalized Aim from Pawn. */
FVector2D UAnimNodeSequenceBlendByAim::GetAim() 
{ 
	return Aim;
}

void UAnimNodeSequenceBlendByAim::TickAnim(FLOAT DeltaSeconds)
{
	// Get Normalized Aim.
	FVector2D SafeAim = GetAim();

	const UBOOL bAimChanged = (SafeAim != PreviousAim);
	if( bAimChanged )
	{
		// Reset cached bone atoms to force an update of the node.
		ConditionalClearCachedData();
		PreviousAim = SafeAim;
	}

	// Update weights to blend animations together
	if( bAimChanged || bJustBecameRelevant )
	{
		// Add in rotation offset, but not in the editor
		if( !GIsEditor || GIsGame )
		{
			if( AngleOffset.X != 0.f )
			{
				SafeAim.X = UnWindNormalizedAimAngle(SafeAim.X - AngleOffset.X);
			}
			if( AngleOffset.Y != 0.f )
			{
				SafeAim.Y = UnWindNormalizedAimAngle(SafeAim.Y - AngleOffset.Y);
			}
		}

		// Scale by range
		if( SafeAim.X < 0.f )
		{
			if( HorizontalRange.X != 0.f )
			{
				SafeAim.X = SafeAim.X / Abs(HorizontalRange.X);
			}
			else
			{
				SafeAim.X = 0.f;
			}
		}
		else
		{
			if( HorizontalRange.Y != 0.f )
			{
				SafeAim.X = SafeAim.X / HorizontalRange.Y;
			}
			else
			{
				SafeAim.X = 0.f;
			}
		}

		if( SafeAim.Y < 0.f )
		{
			if( VerticalRange.X != 0.f )
			{
				SafeAim.Y = SafeAim.Y / Abs(VerticalRange.X);
			}
			else
			{
				SafeAim.Y = 0.f;
			}
		}
		else
		{
			if( VerticalRange.Y != 0.f )
			{
				SafeAim.Y = SafeAim.Y / VerticalRange.Y;
			}
			else
			{
				SafeAim.Y = 0.f;
			}
		}

		// Make sure we're using values within legal range.
		SafeAim.X = Clamp<FLOAT>(SafeAim.X, -1.f, +1.f);
		SafeAim.Y = Clamp<FLOAT>(SafeAim.Y, -1.f, +1.f);

		if( SafeAim.X >= 0.f && SafeAim.Y >= 0.f ) // Up Right
		{
			// Calculate weight of each relevant animation
			Anims(4).Weight = BiLerp(1.f, 0.f, 0.f, 0.f, SafeAim.X, SafeAim.Y);
			Anims(7).Weight = BiLerp(0.f, 1.f, 0.f, 0.f, SafeAim.X, SafeAim.Y);
			Anims(3).Weight = BiLerp(0.f, 0.f, 1.f, 0.f, SafeAim.X, SafeAim.Y);
			Anims(6).Weight = BiLerp(0.f, 0.f, 0.f, 1.f, SafeAim.X, SafeAim.Y);

			// The rest is set to zero
			Anims(0).Weight = 0.f;
			Anims(1).Weight = 0.f;
			Anims(2).Weight = 0.f;
			Anims(5).Weight = 0.f;
			Anims(8).Weight = 0.f;
		}
		else if( SafeAim.X >= 0.f && SafeAim.Y < 0.f ) // Bottom Right
		{
			SafeAim.Y += 1.f;

			// Calculate weight of each relevant animation
			Anims(5).Weight = BiLerp(1.f, 0.f, 0.f, 0.f, SafeAim.X, SafeAim.Y);
			Anims(8).Weight = BiLerp(0.f, 1.f, 0.f, 0.f, SafeAim.X, SafeAim.Y);
			Anims(4).Weight = BiLerp(0.f, 0.f, 1.f, 0.f, SafeAim.X, SafeAim.Y);
			Anims(7).Weight = BiLerp(0.f, 0.f, 0.f, 1.f, SafeAim.X, SafeAim.Y);

			// The rest is set to zero
			Anims(0).Weight = 0.f;
			Anims(1).Weight = 0.f;
			Anims(2).Weight = 0.f;
			Anims(3).Weight = 0.f;
			Anims(6).Weight = 0.f;
		}
		else if( SafeAim.X < 0.f && SafeAim.Y >= 0.f ) // Up Left
		{
			SafeAim.X += 1.f;

			// Calculate weight of each relevant animation
			Anims(1).Weight = BiLerp(1.f, 0.f, 0.f, 0.f, SafeAim.X, SafeAim.Y);
			Anims(4).Weight = BiLerp(0.f, 1.f, 0.f, 0.f, SafeAim.X, SafeAim.Y);
			Anims(0).Weight = BiLerp(0.f, 0.f, 1.f, 0.f, SafeAim.X, SafeAim.Y);
			Anims(3).Weight = BiLerp(0.f, 0.f, 0.f, 1.f, SafeAim.X, SafeAim.Y);

			// The rest is set to zero
			Anims(2).Weight = 0.f;
			Anims(5).Weight = 0.f;
			Anims(6).Weight = 0.f;
			Anims(7).Weight = 0.f;
			Anims(8).Weight = 0.f;
		}
		else if( SafeAim.X < 0.f && SafeAim.Y < 0.f ) // Bottom Left
		{
			SafeAim.X += 1.f;
			SafeAim.Y += 1.f;

			// Calculate weight of each relevant animation
			Anims(2).Weight = BiLerp(1.f, 0.f, 0.f, 0.f, SafeAim.X, SafeAim.Y);
			Anims(5).Weight = BiLerp(0.f, 1.f, 0.f, 0.f, SafeAim.X, SafeAim.Y);
			Anims(1).Weight = BiLerp(0.f, 0.f, 1.f, 0.f, SafeAim.X, SafeAim.Y);
			Anims(4).Weight = BiLerp(0.f, 0.f, 0.f, 1.f, SafeAim.X, SafeAim.Y);

			// The rest is set to zero
			Anims(0).Weight = 0.f;
			Anims(3).Weight = 0.f;
			Anims(6).Weight = 0.f;
			Anims(7).Weight = 0.f;
			Anims(8).Weight = 0.f;
		}
	}

	Super::TickAnim(DeltaSeconds);
}


FLOAT UAnimNodeSequenceBlendByAim::GetSliderPosition(INT SliderIndex, INT ValueIndex)
{
	check(SliderIndex == 0);
	check(ValueIndex == 0 || ValueIndex == 1);

	if( ValueIndex == 0 )
	{
		return (0.5f * Aim.X) + 0.5f;
	}
	else
	{
		return ((-0.5f * Aim.Y) + 0.5f);
	}
}

void UAnimNodeSequenceBlendByAim::HandleSliderMove(INT SliderIndex, INT ValueIndex, FLOAT NewSliderValue)
{
	check(SliderIndex == 0);
	check(ValueIndex == 0 || ValueIndex == 1);

	if( ValueIndex == 0 )
	{
		Aim.X = (NewSliderValue - 0.5f) * 2.f;
	}
	else
	{
		Aim.Y = (NewSliderValue - 0.5f) * -2.f;
	}
}

FString UAnimNodeSequenceBlendByAim::GetSliderDrawValue(INT SliderIndex)
{
	check(SliderIndex == 0);
	return FString::Printf(TEXT("%0.2f,%0.2f"), Aim.X, Aim.Y);
}

#endif
