/*=============================================================================
	UnAnimLifecycle.cpp: Sequence play state and latent animation completion.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"

IMPLEMENT_CLASS(UAnimNode);
IMPLEMENT_CLASS(UAnimNodeBlendBase);
IMPLEMENT_CLASS(UAnimNodeSequence);
INT UAnimNode::CurrentSearchTag = 0;
UBOOL UAnimNode::bNodeSearching = FALSE;

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "UnCoreNative.h"
#include "UnAnimParentTraversal.inl"

static_assert(sizeof(FAnimNotifyEvent) == 0x10);
static_assert(offsetof(FAnimNotifyEvent, Notify) == 0x04);
static_assert(sizeof(UAnimNode) == 0xbc);
static_assert(sizeof(FAnimBlendChild) == 0x40);
static_assert(offsetof(FAnimBlendChild, Anim) == 0x08);
static_assert(offsetof(FAnimBlendChild, TotalWeight) == 0x10);
static_assert(sizeof(UAnimNodeBlendBase) == 0xcc);
static_assert(offsetof(UAnimNodeBlendBase, Children) == 0xbc);
static_assert(offsetof(UAnimNode, SkelComponent) == 0x44);
static_assert(offsetof(UAnimNode, CachedRootMotionDelta) == 0x68);
static_assert(offsetof(UAnimNode, NodeTickTag) == 0x90);
static_assert(sizeof(UAnimNodeSequence) == 0x140);
static_assert(offsetof(UAnimNodeSequence, Rate) == 0xc4);
static_assert(offsetof(UAnimNodeSequence, CurrentTime) == 0x110);
static_assert(offsetof(UAnimNodeSequence, PreviousTime) == 0x114);
static_assert(offsetof(UAnimNodeSequence, AnimSeq) == 0x118);
static_assert(offsetof(AActor, LatentSeqNode) == 0xe0);
static_assert(EPOLL_FinishAnim == 385);

namespace
{
struct FAnimNodeNativeEntry
{
	const TCHAR* Name;
	Native Callback;
};

template <INT Count>
const Native* FindAnimNodeCallback(const TCHAR* Name,const FAnimNodeNativeEntry (&Entries)[Count])
{
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name,Entry.Name) == 0)
		{
			return &Entry.Callback;
		}
	}
	return NULL;
}

const Native* FindAnimNodeNative(const TCHAR* Name)
{
	static const FAnimNodeNativeEntry Entries[] = {
		{TEXT("intUAnimNodeexecStopAnim"),static_cast<Native>(&UAnimNode::execStopAnim)},
		{TEXT("intUAnimNodeexecPlayAnim"),static_cast<Native>(&UAnimNode::execPlayAnim)},
		{TEXT("intUAnimNodeexecFindAnimNode"),static_cast<Native>(&UAnimNode::execFindAnimNode)},
	};
	return FindAnimNodeCallback(Name,Entries);
}

const Native* FindAnimNodeBlendBaseNative(const TCHAR* Name)
{
	static const FAnimNodeNativeEntry Entries[] = {
		{TEXT("intUAnimNodeBlendBaseexecStopAnim"),static_cast<Native>(&UAnimNodeBlendBase::execStopAnim)},
		{TEXT("intUAnimNodeBlendBaseexecPlayAnim"),static_cast<Native>(&UAnimNodeBlendBase::execPlayAnim)},
	};
	return FindAnimNodeCallback(Name,Entries);
}

const Native* FindAnimNodeSequenceNative(const TCHAR* Name)
{
    static const FAnimNodeNativeEntry Entries[] = {
#define RETAIL_SEQUENCE_NATIVE(Function) { TEXT("intUAnimNodeSequence" #Function), static_cast<Native>(&UAnimNodeSequence::Function) }
        RETAIL_SEQUENCE_NATIVE(execGetTimeLeft),
        RETAIL_SEQUENCE_NATIVE(execGetAnimPlaybackLength),
        RETAIL_SEQUENCE_NATIVE(execGetGlobalPlayRate),
        RETAIL_SEQUENCE_NATIVE(execFindNormalizedPositionFromGroupRelativePosition),
        RETAIL_SEQUENCE_NATIVE(execGetNormalizedPosition),
        RETAIL_SEQUENCE_NATIVE(execSetPosition),
        RETAIL_SEQUENCE_NATIVE(execStopAnim),
        RETAIL_SEQUENCE_NATIVE(execPlayAnim),
        RETAIL_SEQUENCE_NATIVE(execSetAnim),
#undef RETAIL_SEQUENCE_NATIVE
    };
    return FindAnimNodeCallback(Name,Entries);
}
}

void InitializeRetailAnimNodeRegistrant(INT& Lookup)
{
	UAnimNode::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup,FindAnimNodeNative);
}

void InitializeRetailAnimNodeBlendBaseRegistrant(INT& Lookup)
{
	UAnimNodeBlendBase::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup,FindAnimNodeBlendBaseNative);
}

void InitializeRetailAnimNodeSequenceRegistrant(INT& Lookup)
{
    UAnimNodeSequence::StaticClass();
    RegisterRetailNativeLookupProvider(Lookup, FindAnimNodeSequenceNative);
}
#endif

void UAnimNodeSequence::ConditionalClearCachedData()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	CachedBoneAtoms.Reset();
#else
	CachedBoneAtoms.Empty();
	CachedCurveKeys.Empty();
	CachedNumDesiredBones = 0;
#endif
}

void UAnimNodeSequence::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	SetAnim( AnimSeqName );

	if(SkelComponent && SkelComponent->IsAttached())
	{
		SkelComponent->UpdateSkelPose();
		SkelComponent->ConditionalUpdateTransform();
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UAnimNodeSequence::InitAnim( USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* Parent )
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Super::InitAnim(meshComp, Parent);
	SetAnim(AnimSeqName);
#else
	START_INITANIM_TIMER
	{
		EXCLUDE_PARENT_TIME
		Super::InitAnim( meshComp, Parent );
	}

	// Clear reference to Animation data instantly, but keep AnimSeqName.
	// DeferredInitAnim will re-set references if needed
	FName OldName = AnimSeqName;
	SetAnim(NAME_None);
	// Make sure cached data is cleared too.
	CachedNumDesiredBones = 0;
	AnimSeqName = OldName;

	if (ActiveCameraAnimInstance != NULL)
	{
		StopCameraAnim();
	}
#endif
}

void UAnimNodeSequence::AnimSetsUpdated()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Super::AnimSetsUpdated();
	SetAnim(AnimSeqName);
#else
	// Clear reference to Animation data instantly, but keep AnimSeqName.
	// DeferredInitAnim will re-set references if needed
	FName OldName = AnimSeqName;
	SetAnim(NAME_None);
	// Make sure cached data is cleared too.
	CachedNumDesiredBones = 0;
	AnimSeqName = OldName;
#endif
}

void UAnimNodeSequence::SetAnim(FName InSequenceName)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (bIsIssuingNotifies && AnimSeqName != InSequenceName)
	{
		return;
	}
	AnimSeqName = InSequenceName;
	AnimSeq = NULL;
	AnimLinkupIndex = INDEX_NONE;
	ConditionalClearCachedData();

	if (SkelComponent && SkelComponent->SkeletalMesh && AnimSeqName != NAME_None)
	{
		AnimSeq = SkelComponent->FindAnimSequence(AnimSeqName);
		if (AnimSeq)
		{
			AnimLinkupIndex = AnimSeq->GetAnimSet()->GetMeshLinkupIndex(SkelComponent->SkeletalMesh);
		}
	}
#else
	if (0)
	{
		debugf(TEXT("** SetAnim %s, on %s"), *InSequenceName.ToString(), *GetFName().ToString());
	}

	// Abort if we are in the process of firing notifies, as this can cause a crash.
	//
	//	Unless the animation is the same. This can happen if a new skeletal mesh is set, then it forces all
	// animations to be recached. If the animation is the same, then it's safe to update it.
	// Note that it can be set to NAME_None if the AnimSet has been removed as well.
// jmarshall - we won't be changing the skeleton on animation updates.
/*
	if( bIsIssuingNotifies && AnimSeqName != InSequenceName )
	{
		debugf( TEXT("UAnimNodeSequence::SetAnim : Not safe to call SetAnim from inside a Notify. AnimName: %s, Owner: %s"), *InSequenceName.ToString(), *SkelComponent->GetOwner()->GetName() );
		return;
	}
*/
// jmarshall end
	// Track AnimSeq changes, so we can update the metadata classes only when really needed.
	UAnimSequence* OldAnimSeq = AnimSeq;

	AnimSeqName		= InSequenceName;
	AnimSeq			= NULL;
	AnimLinkupIndex = INDEX_NONE;

	bool bSkipAnimUpdate = FALSE;
	if( InSequenceName == NAME_None || !SkelComponent || !SkelComponent->SkeletalMesh )
	{
		// Skip update, we don't have everything we need.
		bSkipAnimUpdate = TRUE;
	}

	if( !bSkipAnimUpdate )
	{
		AnimSeq = SkelComponent->FindAnimSequence(AnimSeqName);
		if( AnimSeq != NULL )
		{
			UAnimSet* AnimSet = AnimSeq->GetAnimSet();
			AnimLinkupIndex = AnimSet->GetMeshLinkupIndex( SkelComponent->SkeletalMesh );

			check(AnimLinkupIndex != INDEX_NONE);
			check(AnimLinkupIndex < AnimSet->LinkupCache.Num());

			FAnimSetMeshLinkup* AnimLinkup = &AnimSet->LinkupCache(AnimLinkupIndex);

			check( AnimLinkup->BoneToTrackTable.Num() == SkelComponent->SkeletalMesh->RefSkeleton.Num() );

#if !FINAL_RELEASE
			// If we're tracing animation usage, set bHasBeenUsed to be TRUE
			extern UBOOL GShouldTraceAnimationUsage;
			if ( GShouldTraceAnimationUsage )
			{
				if ( AnimSeq->bHasBeenUsed == FALSE )
				{
					AnimSeq->bHasBeenUsed = TRUE;
				}
			}
#endif
		}
		else if( !bDisableWarningWhenAnimNotFound && !SkelComponent->bDisableWarningWhenAnimNotFound )
		{
			debugf( NAME_DevAnim, TEXT("%s - Failed to find animsequence '%s' on SkeletalMeshComponent: %s whose owner is: %s using mesh: %s" ),
				   *GetName(),
				   *InSequenceName.ToString(),
				   *SkelComponent->GetName(),
				   *GetNameSafe(SkelComponent->GetOwner()),
				   *SkelComponent->SkeletalMesh->GetPathName()
				   );
		}
	}

	// If we have changed AnimSeq, update MetaData
	if( OldAnimSeq != AnimSeq )
	{
		// Animation updated, clear cached data
		ConditionalClearCachedData();

		// AnimMetadata AnimUnSet
		if( OldAnimSeq )
		{
			for(INT Index=0; Index<OldAnimSeq->MetaData.Num(); Index++)
			{
				UAnimMetaData* AnimMetadata = OldAnimSeq->MetaData(Index);
				if( AnimMetadata )
				{
					AnimMetadata->AnimUnSet(this);
				}
			}
		}

		// AnimMetadata AnimSet
		if( AnimSeq )
		{
			for(INT Index=0; Index<AnimSeq->MetaData.Num(); Index++)
			{
				UAnimMetaData* AnimMetadata = AnimSeq->MetaData(Index);
				if( AnimMetadata )
				{
					AnimMetadata->AnimSet(this);
				}
			}
		}
	}
#endif
}

void UAnimNodeSequence::TickAnim(FLOAT DeltaSeconds)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (SynchGroupName == NAME_None)
	{
		PreviousTime = CurrentTime;
		if (bPlaying && AnimSeq)
		{
			const FLOAT MoveDelta = SkelComponent->GlobalAnimRateScale * AnimSeq->RateScale * Rate * DeltaSeconds;
			AdvanceBy(MoveDelta,DeltaSeconds,!SkelComponent->bUseRawData);
		}
	}
#else

	// If this node is part of a group, animation is going to be advanced in a second pass, once all weights have been calculated in the tree.
	if( SynchGroupName == NAME_None )
	{
		// Keep track of PreviousTime before any update. This is used by Root Motion.
		PreviousTime = CurrentTime;

		// Can only do something if we are currently playing a valid AnimSequence
		if( bPlaying && AnimSeq )
		{
			// Time to move forwards by - DeltaSeconds scaled by various factors.
			const FLOAT MoveDelta = Rate * AnimSeq->RateScale * SkelComponent->GlobalAnimRateScale * DeltaSeconds;
			AdvanceBy(MoveDelta, DeltaSeconds, (SkelComponent->bUseRawData) ? FALSE : TRUE);
		}
	}
	else if( AnimSeq )
	{
		UAnimTree* RootNode = Cast<UAnimTree>(SkelComponent->Animations);
		if( RootNode )
		{
			INT const GroupIndex = RootNode->GetGroupIndex(SynchGroupName);
			if( GroupIndex != INDEX_NONE )
			{
				FAnimGroup& AnimGroup = RootNode->AnimGroups(GroupIndex);

				// Update SyncMaster node
				if( bSynchronize && !bForceAlwaysSlave &&
					(!AnimGroup.SynchMaster || (AnimGroup.SynchMaster->NodeTotalWeight < NodeTotalWeight)) )
				{
					UBOOL bAlreadyHadMasterNode = (AnimGroup.SynchMaster != NULL);
					AnimGroup.SynchMaster = this;

					// If this node just became relevant, then it hasn't been sync'd yet.
					// So make sure it is sync'd with the groups' position now.
					if( bAlreadyHadMasterNode && bJustBecameRelevant )
					{
						FLOAT const NewTime = AnimGroup.SynchMaster->FindGroupPosition(AnimGroup.SynchPctPosition);
						SetPosition(NewTime, FALSE);
					}
				}

				// Update NotifyMaster node
				if( !bNoNotifies &&
					(!AnimGroup.NotifyMaster || (AnimGroup.NotifyMaster->NodeTotalWeight < NodeTotalWeight)) )
				{
					AnimGroup.NotifyMaster = this;
				}

				// Add this node to our Update Queue for this frame
				AnimGroup.SeqNodes.AddItem(this);
			}
		}
	}

	// AnimMetadata Update
	if( AnimSeq )
	{
		for(INT Index=0; Index<AnimSeq->MetaData.Num(); Index++)
		{
			UAnimMetaData* AnimMetadata = AnimSeq->MetaData(Index);
			if( AnimMetadata )
			{
				AnimMetadata->TickMetaData(this);
			}
		}
	}

	if (ActiveCameraAnimInstance != NULL)
	{
		// check and see if we still have a camera associated with our skeletal mesh
		ACamera* const Cam = GetPlayerCamera();
		if ( Cam && bPlaying && bRelevant )
		{
			// associated camera anims are weighted the same as this node
			ActiveCameraAnimInstance->ApplyTransientScaling(NodeTotalWeight);
		}
		else
		{
			StopCameraAnim();
		}
	}
	else if ( CameraAnim && bPlaying && bLoopCameraAnim && bRelevant )
	{
		// looping camera anims should always be playing, so make sure it's on whenever
		// note: nonlooping camera anims will play when the real anim starts
		StartCameraAnim();
	}
#endif
}

#if !FINAL_RELEASE && !defined(UE3_RETAIL_NATIVE_LOOKUP)
void UAnimNodeSequence::UpdateAnimationUsage( FLOAT DeltaSeconds )
{
	extern UBOOL GShouldTraceAnimationUsage;
	if ( GShouldTraceAnimationUsage )
	{
		if ( bRelevant && SkelComponent && SkelComponent->bRecentlyRendered && AnimSeq )
		{
			AnimSeq->UseScore += NodeTotalWeight*DeltaSeconds*Min(SkelComponent->MaxDistanceFactor, 1.0f);
//			debugf(TEXT("%s: %s(%s) - Score(%0.6f), DisplayFactor(%0.2f)"), *SkelComponent->GetOwner()->GetName(), *AnimSeq->GetAnimSet()->GetName(), *AnimSeq->SequenceName.GetNameString(), AnimSeq->UseScore, SkelComponent->MaxDistanceFactor);
		}
	}
}
#endif

void UAnimNodeSequence::AdvanceBy(FLOAT MoveDelta, FLOAT DeltaSeconds, UBOOL bFireNotifies)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (!AnimSeq || MoveDelta == 0.f || DeltaSeconds == 0.f)
	{
		return;
	}
	ConditionalClearCachedData();

	const UBOOL bCanFireNotify = (SynchGroupName != NAME_None && bRelevant) || NodeTotalWeight >= NotifyWeightThreshold;
	if (bFireNotifies && Abs(MoveDelta) > 0.f && !bNoNotifies && bCanFireNotify)
	{
		if (MoveDelta < 0.f)
		{
			const FLOAT OriginalTime = CurrentTime;
			CurrentTime = AnimSeq->SequenceLength - CurrentTime;
			IssueNotifies(-MoveDelta);
			CurrentTime = OriginalTime;
		}
		else
		{
			IssueNotifies(MoveDelta);
		}
		if (!AnimSeq)
		{
			return;
		}
	}

	CurrentTime += MoveDelta;
	const FLOAT Length = AnimSeq->SequenceLength;
	if (CurrentTime > Length || CurrentTime < 0.f)
	{
		if (bLooping)
		{
			CurrentTime = appFmod(CurrentTime,Length);
			if (CurrentTime < 0.f)
			{
				CurrentTime += Length;
			}
			return;
		}

		const FLOAT MoveRate = MoveDelta / DeltaSeconds;
		if (CurrentTime > Length)
		{
			const FLOAT ExcessTime = (CurrentTime - Length) / MoveRate;
			CurrentTime = Length;
			bPlaying = FALSE;
			OnAnimEnd(DeltaSeconds - ExcessTime,ExcessTime);
		}
		else
		{
			const FLOAT ExcessTime = CurrentTime / Abs(MoveRate);
			CurrentTime = 0.f;
			bPlaying = FALSE;
			OnAnimEnd(DeltaSeconds + ExcessTime,ExcessTime);
		}
	}
#else
	if( !AnimSeq || MoveDelta == 0.f || DeltaSeconds == 0.f )
	{
		return;
	}

#if !FINAL_RELEASE
	// update animation usage
	UpdateAnimationUsage( DeltaSeconds );
#endif

	// If animation has only 1 frame, then no need to clear it.
	if( AnimSeq->NumFrames > 1 )
	{
		// Animation updated, clear cached data.
		ConditionalClearCachedData();
	}

	// Before we actually advance the time, issue any notifies (if desired).
	if( !bNoNotifies && bFireNotifies && MoveDelta != 0.f )
	{
		// Can fire notifies if part of a synchronization group and node is relevant.
		// then bFireNotifies tells us if we should actually fire notifies or not.
		const UBOOL bCanFireNotifyGroup		= SynchGroupName != NAME_None && bRelevant;

		// If not part of a group then we check for the weight threshold.
		const UBOOL	bCanFireNotifyNoGroup	= (NodeTotalWeight >= NotifyWeightThreshold);

		if( bCanFireNotifyGroup || bCanFireNotifyNoGroup )
		{
			IssueNotifies(MoveDelta);

			// If a notification cleared the animation, stop here, don't crash.
			if( !AnimSeq )
			{
				return;
			}
		}
	}

	// Then update internal time.
	CurrentTime	+= MoveDelta;

	// so we need to check to see what the actual EndTime of the Anim is (e.g. if we passed one in)
	const FLOAT RealEndTime = EndTime > 0.0f ? EndTime : AnimSeq->SequenceLength;

	// See if we passed the end of the animation.
	if( CurrentTime > RealEndTime )
	{
		// Find Rate of this movement.
		const FLOAT MoveRate = MoveDelta / DeltaSeconds;

		// figure out by how much we've reached beyond end of animation.
		// This is useful for transitions. It is made independent from play rate
		// So we can transition properly between animations of different play rates
		const FLOAT ExcessTime = (CurrentTime - RealEndTime) / MoveRate;
		const FLOAT PlayedTime = DeltaSeconds - ExcessTime;

		OnAnimComplete( PlayedTime, ExcessTime );
		// If we are looping, wrap over.
		if( bLooping )
		{
			CurrentTime	= appFmod(CurrentTime, RealEndTime);
		}
		// If not, snap time to end of sequence and stop playing.
		else
		{
			CurrentTime = RealEndTime;
			StopAnim();

			// Notify that animation finished playing
			OnAnimEnd( PlayedTime, ExcessTime);
		}
	}
	// See if we passed before the beginning of the animation
	else if( CurrentTime < 0.f )
	{
		// If we are looping, wrap over.
		if( bLooping )
		{
			CurrentTime	= appFmod(CurrentTime, RealEndTime);
			if( CurrentTime < 0.f )
			{
				CurrentTime += RealEndTime;
			}
		}
		// If not, snap time to beginning of sequence and stop playing.
		else
		{
			// Find Rate of this movement.
			const FLOAT MoveRate = MoveDelta / DeltaSeconds;

			// figure out by how much we've reached beyond beginning of animation.
			// This is useful for transitions.
			const FLOAT ExcessTime = CurrentTime / Abs(MoveRate);
			CurrentTime = 0.f;
			StopAnim();

			// Notify that animation finished playing
			OnAnimEnd(DeltaSeconds + ExcessTime, ExcessTime);
		}
	}
#endif
}

void UAnimNodeSequence::OnAnimEnd(FLOAT PlayedTime, FLOAT ExcessTime)
{
	// When we hit the end and stop, issue notifies to parent AnimNodeBlendBase
	for(INT i=0; i<ParentNodes.Num(); i++)
	{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		ParentNodes(i)->OnChildAnimEnd(this, PlayedTime, ExcessTime);
#else
		if (ParentNodes(i)->NodeEndEventTick!=SkelComponent->TickTag)
		{
			ParentNodes(i)->OnChildAnimEnd(this, PlayedTime, ExcessTime);
			ParentNodes(i)->NodeEndEventTick=SkelComponent->TickTag;
		}
#endif
	}

	if( bForceRefposeWhenNotPlaying && !SkelComponent->bForceRefpose)
	{
		SkelComponent->SetForceRefPose(TRUE);
	}

	if( bCauseActorAnimEnd && SkelComponent->GetOwner() )
	{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		if( GIsEditor && !GIsPlayInEditorWorld )
		{
			SkelComponent->GetOwner()->OnEditorAnimEnd( this, PlayedTime, ExcessTime );
		}
#endif

		SkelComponent->GetOwner()->eventOnAnimEnd(this, PlayedTime, ExcessTime);
	}
}

void UAnimNodeSequence::IssueNotifies(FLOAT DeltaTime)
{
	// If no sequence - do nothing!
	if(!AnimSeq)
	{
		return;
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// If the owning actor is tagged to NOT do anim notifies, then don't!
	if (SkelComponent != NULL)
	{
		ASkeletalMeshActor* const Owner = Cast<ASkeletalMeshActor>(SkelComponent->GetOwner());
		if (Owner != NULL)
		{
			if (Owner->bShouldDoAnimNotifies == FALSE)
			{
				return;
			}
		}
	}

#endif

	// Do nothing if there are no notifies to play.
	const INT NumNotifies = AnimSeq->Notifies.Num();
	if(NumNotifies == 0)
	{
		return;
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if(DeltaTime < 0.0f)
	{
		IssueNegativeRateNotifies(DeltaTime);
		return;
	}

#endif

	// Total interval we're about to proceed CurrentTime forward  (right after this IssueNotifies routine)
	FLOAT TimeToGo = DeltaTime;

	// First, find the next notify we are going to hit.
	INT NextNotifyIndex = INDEX_NONE;
	FLOAT TimeToNextNotify = BIG_NUMBER;
	FLOAT WorkTime = BIG_NUMBER;
	// Note - if there are 2 notifies with the same time, it starts with the lower index one.
	for(INT i=0; i<NumNotifies; i++)
	{
		FLOAT NotifyEventTime = AnimSeq->Notifies(i).Time;
		FLOAT TryTimeToNotify = NotifyEventTime - CurrentTime;
		if(TryTimeToNotify < 0.0f)
		{
			if(!bLooping)
			{
				// Not interested in notifies before current time if not looping.
				continue;
			}
			else
			{
				// Correct TimeToNextNotify as it lies before WorkTime.
				TryTimeToNotify += AnimSeq->SequenceLength;
			}
		}

		// Check to find soonest one.
		if(TryTimeToNotify < TimeToNextNotify)
		{
			TimeToNextNotify = TryTimeToNotify;
			NextNotifyIndex = i;
			WorkTime = NotifyEventTime;
		}
	}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	// A seek with no following marker must not change an outer dispatch's guard.
	if (NextNotifyIndex == INDEX_NONE)
	{
		return;
	}
	const DOUBLE NotifyTimeThreshold = SMALL_NUMBER;
#else
	const DOUBLE NotifyTimeThreshold = 0.0;
#endif

	// Keep walking the original clip if a callback refreshes the node.
	UAnimSequence* AnimSeqNotify = AnimSeq;

	// Set flag to show we are firing notifies.
	bIsIssuingNotifies = TRUE;

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// Separate pass to look for any notifies with an active duration
	// NOTE: durations are clamped to the sequence length, so we can opt out of the looping edge cases
	for(INT i=0; i<NumNotifies; i++)
	{
		// Check to see if this is a notify with a duration
		if (AnimSeq->Notifies(i).Duration > 0.f)
		{
			const FLOAT AnimNotifyStartTime = AnimSeq->Notifies(i).Time;
			const FLOAT AnimNotifyEndTime = AnimNotifyStartTime + AnimSeq->Notifies(i).Duration;
			//debugf(TEXT("notify: current %.4f, delta %.4f, end %.4f"),CurrentTime,DeltaTime,AnimNotifyEndTime);
			if ((CurrentTime < AnimNotifyEndTime) && (CurrentTime > AnimNotifyStartTime))
			{
				UAnimNotify* AnimNotify = AnimSeq->Notifies(i).Notify;
				if (AnimNotify != NULL)
				{
					AnimNotify->NotifyTick(this,CurrentTime,Min<FLOAT>(DeltaTime,AnimSeq->Notifies(i).Duration), AnimSeq->Notifies(i).Duration);
					if (CurrentTime + DeltaTime >= AnimNotifyEndTime)
					{
						AnimNotify->NotifyEnd(this,CurrentTime);
					}
					if (AnimSeq != AnimSeqNotify)
					{
						//debugf(NAME_Warning,TEXT("Animation sequence changed from notify, aborting further duration notifies"));
						break;
					}
				}
			}
		}
	}

#endif

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// If there is no potential next notify, do nothing.
	// This can only happen if there are no notifies (and we would have returned at start) or the anim is not looping.
	if(NextNotifyIndex == INDEX_NONE)
	{
		bIsIssuingNotifies = FALSE;
		check(!bLooping);
		return;
	}
#endif

	// Wind current time to first notify.
	TimeToGo -= TimeToNextNotify;

	// Then keep walking forwards until we run out of time.
	while (TimeToGo > NotifyTimeThreshold)
	{
		//debugf( TEXT("NOTIFY: %d %s %f"), NextNotifyIndex, *(AnimSeqNotify->Notifies(NextNotifyIndex).Comment.ToString()), TimeToGo );

		// Execute this notify. NextNotifyIndex will be the soonest notify inside the current TimeToGo interval.
		UAnimNotify* AnimNotify = AnimSeqNotify->Notifies(NextNotifyIndex).Notify;
		if( AnimNotify )
		{
			// Call Notify function
			AnimNotify->Notify( this );
		}

		// Then find the next one.
		NextNotifyIndex = (NextNotifyIndex + 1) % NumNotifies; // Assumes notifies are ordered.
		TimeToNextNotify = AnimSeqNotify->Notifies(NextNotifyIndex).Time - WorkTime;

		// Wrap if necessary.
		if( NextNotifyIndex == 0 )
		{
			if( !bLooping )
			{
				// If not looping, nothing more to do if notify is before current working time.
				bIsIssuingNotifies = FALSE;
				return;
			}
			else
			{
				// Correct TimeToNextNotify as it lies before WorkTime.
				TimeToNextNotify += AnimSeqNotify->SequenceLength;
			}
		}

		// Wind on to next notify.
		TimeToGo -= TimeToNextNotify;
		WorkTime = AnimSeqNotify->Notifies(NextNotifyIndex).Time;
	}

	bIsIssuingNotifies = FALSE;
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void UAnimNodeSequence::IssueNegativeRateNotifies(FLOAT DeltaTime)
{
	// If no sequence - do nothing!
	if(!AnimSeq)
	{
		return;
	}

	// Do nothing if there are no notifies to play.
	const INT NumNotifies = AnimSeq->Notifies.Num();
	if(NumNotifies == 0)
	{
		return;
	}

	//shouldn't be here if this hits, should be using the normal IssueNotifies
	check(DeltaTime<=0.0f);

	// Total interval we're about to proceed CurrentTime forward  (right after this IssueNotifies routine)
	FLOAT TimeToGo = DeltaTime;

	// First, find the next notify we are going to hit.
	INT NextNotifyIndex = INDEX_NONE;
	FLOAT TimeToNextNotify = BIG_NUMBER;
	FLOAT WorkTime = BIG_NUMBER;

	// Note - if there are 2 notifies with the same time, it starts with the lower index one.
	for(INT i=NumNotifies-1; i>=0; i--)
	{
		FLOAT NotifyEventTime = AnimSeq->Notifies(i).Time;
		FLOAT TryTimeToNotify = CurrentTime - NotifyEventTime;
		if(TryTimeToNotify < 0.0f)
		{
			if(!bLooping)
			{
				// Not interested in notifies before current time if not looping.
				continue;
			}
			else
			{
				// Correct TimeToNextNotify as it lies before WorkTime.
				TryTimeToNotify += AnimSeq->SequenceLength;
			}
		}

		// Check to find soonest one.
		if(TryTimeToNotify < TimeToNextNotify)
		{
			TimeToNextNotify = TryTimeToNotify;
			NextNotifyIndex = i;
			WorkTime = NotifyEventTime;
		}
	}

	// If there is no potential next notify, do nothing.
	// This can only happen if there are no notifies (and we would have returned at start) or the anim is not looping.
	if(NextNotifyIndex == INDEX_NONE)
	{
		check(!bLooping);
		return;
	}

	// Wind current time to first notify.
	TimeToGo += TimeToNextNotify;

	// Set flag to show we are firing notifies.
	bIsIssuingNotifies = TRUE;
	// Backup SeqNode, in case it gets changed during a notify, so we can process them all.
	UAnimSequence* AnimSeqNotify = AnimSeq;

	// Then keep walking forwards until we run out of time.
	while( TimeToGo < 0.0f )
	{
		//debugf( TEXT("NOTIFY: %d %s %f"), NextNotifyIndex, *(AnimSeqNotify->Notifies(NextNotifyIndex).Comment.ToString()), TimeToGo );

		// Execute this notify. NextNotifyIndex will be the soonest notify inside the current TimeToGo interval.
		UAnimNotify* AnimNotify = AnimSeqNotify->Notifies(NextNotifyIndex).Notify;
		if( AnimNotify )
		{
			// Call Notify function
			AnimNotify->Notify( this );
		}

		// Then find the next one.
		NextNotifyIndex--; // Assumes notifies are ordered.
		if(NextNotifyIndex < 0)
			NextNotifyIndex = NumNotifies - 1;
		TimeToNextNotify = WorkTime - AnimSeqNotify->Notifies(NextNotifyIndex).Time;

		// Wrap if necessary.
		if( NextNotifyIndex == NumNotifies - 1 )
		{
			if( !bLooping )
			{
				// If not looping, nothing more to do if notify is before current working time.
				bIsIssuingNotifies = FALSE;
				return;
			}
			else
			{
				// Correct TimeToNextNotify as it lies before WorkTime.
				TimeToNextNotify += AnimSeqNotify->SequenceLength;
			}
		}

		// Wind on to next notify.
		TimeToGo += TimeToNextNotify;
		WorkTime = AnimSeqNotify->Notifies(NextNotifyIndex).Time;
	}

	bIsIssuingNotifies = FALSE;
}
#endif

void UAnimNodeSequence::PlayAnim(UBOOL bInLoop, FLOAT InRate, FLOAT StartTime)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	CurrentTime = StartTime;
#else
	CurrentTime = (InRate < 0.f && AnimSeq != NULL) ? AnimSeq->SequenceLength - StartTime : StartTime;
#endif
	PreviousTime	= CurrentTime;
	Rate			= InRate;
	bLooping		= bInLoop;
	bPlaying		= TRUE;

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	ConditionalClearCachedData();
#endif

	if( bForceRefposeWhenNotPlaying && SkelComponent->bForceRefpose)
	{
		SkelComponent->SetForceRefPose(FALSE);
	}

	if( bCauseActorAnimPlay && SkelComponent->GetOwner() )
	{
		SkelComponent->GetOwner()->eventOnAnimPlay(this);
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (CameraAnim && !bLooping)
	{
		StartCameraAnim();
	}
#endif
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void UAnimNodeSequence::ReplayAnim()
{
	PlayAnim(bLooping, Rate, 0.f);
}
#endif

void UAnimNodeSequence::StopAnim()
{
	bPlaying = FALSE;

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (ActiveCameraAnimInstance != NULL)
	{
		StopCameraAnim();
	}
#endif
}

void UAnimNodeSequence::SetPosition(FLOAT NewTime, UBOOL bFireNotifies)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	const FLOAT Length = AnimSeq ? AnimSeq->SequenceLength : 0.f;
	NewTime = Clamp<FLOAT>(NewTime,0.f,Length + KINDA_SMALL_NUMBER);
	const FLOAT NotifyDelta = NewTime - CurrentTime;
	if (bFireNotifies && NotifyDelta > 0.f && !bNoNotifies && NodeTotalWeight >= NotifyWeightThreshold)
	{
		IssueNotifies(NotifyDelta);
	}
	CurrentTime = NewTime;
	if (!bFireNotifies)
	{
		PreviousTime = CurrentTime;
	}
	ConditionalClearCachedData();
#else
	// Ensure NewTime lies within sequence length.
	const FLOAT AnimLength = AnimSeq ? AnimSeq->SequenceLength : 0.f;
	NewTime = ::Clamp<FLOAT>(NewTime, 0.f, AnimLength+KINDA_SMALL_NUMBER);

	// Find the amount we are moving.
	const FLOAT DeltaTime = NewTime - CurrentTime;
	// This is to support Matinee root motion in preview

	// If moving forwards, and this node generates notifies, and is sufficiently 'in the mix', fire notifies now.
	if( bFireNotifies &&
		DeltaTime != 0.f &&
		!bNoNotifies &&
		(NodeTotalWeight >= NotifyWeightThreshold) )
	{
		IssueNotifies(DeltaTime);
	}

	// Then update the time.
	CurrentTime = NewTime;

	// if not used by editor root motion
	// If we don't fire notifies, it means we jump to that new position instantly,
	// so reset previous time
 	if( !bFireNotifies )
 	{
 		PreviousTime = CurrentTime;
 	}

	// If animation has only one frame then no need to clear it.
	if( !AnimSeq || AnimSeq->NumFrames > 1 )
	{
		// Animation updated, clear cached data
		ConditionalClearCachedData();
	}
#endif
}

FLOAT UAnimNodeSequence::GetNormalizedPosition() const
{
	if( AnimSeq && AnimSeq->SequenceLength > 0.f )
	{
		return Clamp<FLOAT>(CurrentTime / AnimSeq->SequenceLength, 0.f, 1.f);
	}

	return 0.f;
}

FLOAT UAnimNodeSequence::FindGroupRelativePosition(FLOAT GroupRelativePosition) const
{
	FLOAT NormalizedPosition = appFmod(GroupRelativePosition + SynchPosOffset, 1.f);
	if( NormalizedPosition < 0.f )
	{
		NormalizedPosition += 1.f;
	}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	return NormalizedPosition;
#else
	return bReverseSync ? 1.f - NormalizedPosition : NormalizedPosition;
#endif
}

FLOAT UAnimNodeSequence::FindGroupPosition(FLOAT GroupRelativePosition) const
{
	if( AnimSeq )
	{
		return FindGroupRelativePosition(GroupRelativePosition) * AnimSeq->SequenceLength;
	}
	return 0.f;
}

FLOAT UAnimNodeSequence::GetGroupRelativePosition() const
{
	if( AnimSeq && AnimSeq->SequenceLength > 0.f )
	{
		// Find it's relative position on its time line.
		FLOAT RelativePosition = appFmod((CurrentTime / AnimSeq->SequenceLength) - SynchPosOffset, 1.f);
		if( RelativePosition < 0.f )
		{
			RelativePosition += 1.f;
		}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	return RelativePosition;
#else
	return bReverseSync ? 1.f - RelativePosition : RelativePosition;
#endif
	}

	return 0.f;
}

FLOAT UAnimNodeSequence::GetGlobalPlayRate()
{
	// AnimNodeSequence play rate
	FLOAT GlobalRate = Rate * SkelComponent->GlobalAnimRateScale;

	// AnimSequence play rate
	if( AnimSeq )
	{
		GlobalRate *= AnimSeq->RateScale;
	}

	// AnimGroup play rate
	if( SynchGroupName != NAME_None && SkelComponent )
	{
		UAnimTree* RootNode = Cast<UAnimTree>(SkelComponent->Animations);
		if( RootNode )
		{
			const INT GroupIndex = RootNode->GetGroupIndex(SynchGroupName);
			if( GroupIndex != INDEX_NONE )
			{
				GlobalRate *= RootNode->AnimGroups(GroupIndex).RateScale;
			}
		}
	}

	return GlobalRate;
}

FLOAT UAnimNodeSequence::GetAnimPlaybackLength()
{
	if( AnimSeq )
	{
		const FLOAT GlobalPlayRate = GetGlobalPlayRate();
		if( GlobalPlayRate != 0.f )
		{
	#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		const FLOAT ActualLength = AnimSeq->SequenceLength;
#else
		const FLOAT ActualLength = EndTime > 0.0f ? EndTime : AnimSeq->SequenceLength;
#endif

			return ActualLength / GlobalPlayRate;
		}
	}

	return 0.f;
}

FLOAT UAnimNodeSequence::GetTimeLeft()
{
	if( AnimSeq )
	{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		const FLOAT ActualLength = AnimSeq->SequenceLength;
#else
		const FLOAT ActualLength = EndTime > 0.0f ? EndTime : AnimSeq->SequenceLength;
#endif

		const FLOAT GlobalPlayRate = GetGlobalPlayRate();
		if( GlobalPlayRate > 0.f )
		{
			return Max(ActualLength - CurrentTime, 0.f) / GlobalPlayRate;
		}
		// StartTime and EndTime don't work with playing anims that are in reverse
		else if( GlobalPlayRate < 0.f )
		{
			return Max(CurrentTime, 0.f) / -GlobalPlayRate;
		}
	}

	return 0.f;
}

void AActor::FinishAnim(class UAnimNodeSequence* SeqNode
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	, UBOOL bFinishOnBlendOut
#endif
)
{
	GetStateFrame()->LatentAction = EPOLL_FinishAnim;
	LatentSeqNode = SeqNode;

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if( LatentSeqNode )
	{
		// this allows up to return from FinishAnim on blendout when wanted
		LatentSeqNode->bCheckForFinishAnimEarly = bFinishOnBlendOut;
		LatentSeqNode->bBlendingOut = FALSE;
	}
#endif
}

void AActor::execPollFinishAnim( FFrame& Stack, RESULT_DECL )
{
	if (!LatentSeqNode || !LatentSeqNode->bPlaying
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		|| !LatentSeqNode->bRelevant || (LatentSeqNode->bCheckForFinishAnimEarly && LatentSeqNode->bBlendingOut)
#endif
	)
	{
		GetStateFrame()->LatentAction = 0;
		LatentSeqNode = NULL;
	}
}
IMPLEMENT_FUNCTION(AActor, EPOLL_FinishAnim, execPollFinishAnim);

void UAnimNode::InitAnim(USkeletalMeshComponent* MeshComp, UAnimNodeBlendBase* Parent)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	SkelComponent = MeshComp;
	ClassName = GetClass()->GetFName();
	eventOnInit();
#else
	// Reset ticking information
	NodeTickTag = MeshComp->TickTag;
	NodeTotalWeight = 0.f;
	bRelevant = FALSE;
	bJustBecameRelevant = FALSE;

	if( bCallScriptEventOnInit )
	{
		eventOnInit();
	}
#endif
}

void UAnimNode::OnBecomeRelevant()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	eventOnBecomeRelevant();
#else
	if( bCallScriptEventOnBecomeRelevant )
	{
		eventOnBecomeRelevant();
	}
#endif
}

void UAnimNode::OnCeaseRelevant()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	eventOnCeaseRelevant();
#else
	if( bCallScriptEventOnCeaseRelevant )
	{
		eventOnCeaseRelevant();
	}
#endif
}

#if PERF_ENABLE_INITANIM_STATS
static FName NAME_BuildTickArray = FName(TEXT("InitAnimTree_BuildTickArray"));
#endif

void UAnimNodeBlendBase::BuildTickArray(TArray<UAnimNode*>& OutTickArray)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		UAnimNode* const Child = Children(Index).Anim;
		if (Child && Child->WereAllParentsTicked() && Child->NodeTickTag != SkelComponent->TickTag)
		{
			OutTickArray.AddItem(Child);
			Child->NodeTickTag = SkelComponent->TickTag;
			Child->BuildTickArray(OutTickArray);
		}
	}
#else
	INITANIM_CUSTOM(NAME_BuildTickArray)

	// Then iterate over calling BuildTickArray on any children who have had all parents updated.
	for(INT i=0; i<Children.Num(); i++)
	{
		UAnimNode* ChildNode = Children(i).Anim;
		if( ChildNode && ChildNode->NodeTickTag != SkelComponent->TickTag )
		{
			// Set SkelComponent Pointer - required by WereAllParentsTicked()
			ChildNode->SkelComponent = SkelComponent;

			if( ChildNode->WereAllParentsTicked() )
			{
				// Add to array
				ChildNode->TickArrayIndex = OutTickArray.AddItem(ChildNode);
				// Use tick tag to indicate it was added
				ChildNode->NodeTickTag = SkelComponent->TickTag;

				{
					EXCLUDE_PARENT_TIME
					// Call to add its children.
					ChildNode->BuildTickArray(OutTickArray);
				}
			}
		}
	}
#endif
}

FLOAT UAnimNodeBlendBase::GetChildWeightTotal()
{
	FLOAT TotalWeight = 0.f;

	for(INT i=0; i<Children.Num(); i++)
	{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		// Skip additive children in the later stock profile.
		if( !Children(i).bIsAdditive )
#endif
		{
			TotalWeight += Children(i).Weight;
		}
	}

	return TotalWeight;
}

void UAnimNodeBlendBase::RenameChildConnectors()
{
	for(INT i=0; i<Children.Num(); i++)
	{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		FName OldFName = Children(i).Name;
		FString OldStringName = Children(i).Name.ToString();
		if (OldStringName.InStr(TEXT("Child")) == 0 || OldFName == NAME_None)
#endif
		{
			FString NewChildName = FString::Printf( TEXT("Child%d"), i + 1 );
			Children(i).Name = FName( *NewChildName );
		}
	}
}

void UAnimNodeBlendBase::TickAnim(FLOAT DeltaSeconds)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (bRelevant)
	{
		for (INT Index = 0; Index < Children.Num(); ++Index)
		{
			if (Children(Index).Anim)
			{
				UpdateChildWeight(Index);
			}
		}
	}
#else
	INT const ChildNum = Children.Num();
	for(INT ChildIndex=0; ChildIndex<ChildNum && ChildIndex < 8; ChildIndex++)
	{
		CONSOLE_PREFETCH(Children(ChildIndex).Anim);
	}
	for(INT ChildIndex=0; ChildIndex<ChildNum; ChildIndex++)
	{
		// update children weight
		UpdateChildWeight(ChildIndex);
	}
#endif
}

void UAnimNodeBlendBase::UpdateChildWeight(INT ChildIndex)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	FAnimBlendChild& Child = Children(ChildIndex);
	Child.TotalWeight = NodeTotalWeight * Child.Weight;
	Child.Anim->TotalWeightAccumulator += Child.TotalWeight;
#else
	// Iterate over each child, updating this nodes contribution to its weight.
	// Only if node is relevant, otherwise it's always going to be zero.
	check (Children.IsValidIndex(ChildIndex));

	UAnimNode* ChildNode = Children(ChildIndex).Anim;
	if( ChildNode )
	{
		// Calculate the 'global weight' of the connection to this child.
		FLOAT& ChildNodeWeight = SkelComponent->AnimTickWeightsArray( ChildNode->TickArrayIndex );
		ChildNodeWeight = ::Min(ChildNodeWeight + NodeTotalWeight * Children(ChildIndex).Weight, 1.f);
	}
#endif
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
void UAnimNode::AnimSetsUpdated()
{
	if (SkelComponent)
	{
		NodeTickTag = SkelComponent->TickTag;
	}
}

void UAnimNodeBlendBase::InitAnim(USkeletalMeshComponent* MeshComp,UAnimNodeBlendBase* Parent)
{
	Super::InitAnim(MeshComp,Parent);
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		if (UAnimNode* Child = Children(Index).Anim)
		{
			if (!Child->ParentNodes.Num())
			{
				Child->InitAnim(MeshComp,this);
			}
			Children(Index).Anim->ParentNodes.AddItem(this);
		}
	}
}

void UAnimNodeBlendBase::AnimSetsUpdated()
{
	NodeTickTag = SkelComponent->TickTag;
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		if (UAnimNode* Child = Children(Index).Anim)
		{
			if (Child->NodeTickTag != SkelComponent->TickTag)
			{
				Child->AnimSetsUpdated();
			}
		}
	}
}
#endif

void UAnimNode::GetNodes(TArray<UAnimNode*>& Nodes, bool bForceTraversal/*=FALSE*/)
{
	if( SkelComponent && SkelComponent->AnimTickArray.Num() > 0 )
	{
		// If we're at the root, then we can just directly use the AnimTickArray, without having to traverse the tree.
		if( !bForceTraversal && SkelComponent->Animations == this )
		{
			Nodes = SkelComponent->AnimTickArray;
			return;
		}
		else
		{
			// Make sure we have reserved enough, so we don't pay allocation costs.
			Nodes.Empty( SkelComponent->AnimTickArray.Num() );
		}
	}

	// we can't start another search while we're already in one as it would invalidate SearchTags on the original search
	check(!UAnimNode::bNodeSearching);

	// set flag allowing GetNodesInternal()
	UAnimNode::bNodeSearching = TRUE;
	// increment search tag so all nodes in the tree will consider themselves once
	UAnimNode::CurrentSearchTag++;
	GetNodesInternal(Nodes);
	// reset flag
	UAnimNode::bNodeSearching = FALSE;
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
void UAnimNode::GetNodesByClass(TArray<UAnimNode*>& Nodes, UClass* BaseClass)
{
	TArray<UAnimNode*> Traversal;
	GetNodes(Traversal, TRUE);
	Nodes.Reserve(Traversal.Num());
	for (INT Index = 0; Index < Traversal.Num(); ++Index)
	{
		UAnimNode* Node = Traversal(Index);
		if (Node->IsA(BaseClass))
		{
			Nodes.AddItem(Node);
		}
	}
}
#endif

void UAnimNode::GetAnimSeqNodes(TArray<UAnimNodeSequence*>& Nodes, FName InSynchGroupName)
{
	TArray<UAnimNode*> AllNodes;
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	AllNodes.Reserve(64);
	GetNodes(AllNodes, TRUE);
#else
	GetNodes(AllNodes);
#endif

	Nodes.Reserve(AllNodes.Num());
	for (INT i = 0; i < AllNodes.Num(); i++)
	{
		UAnimNodeSequence* SeqNode = Cast<UAnimNodeSequence>(AllNodes(i));
		if (SeqNode != NULL && (InSynchGroupName == NAME_None || InSynchGroupName == SeqNode->SynchGroupName))
		{
			Nodes.AddItem(SeqNode);
		}
	}
}

void UAnimNode::GetNodesInternal(TArray<UAnimNode*>& Nodes)
{
	// make sure we're only called from inside GetNodes() or another GetNodesInternal()
	check(UAnimNode::bNodeSearching);

	if (SearchTag != UAnimNode::CurrentSearchTag)
	{
		SearchTag = UAnimNode::CurrentSearchTag;
		Nodes.AddItem(this);
	}
}

UBOOL UAnimNode::WereAllParentsTicked() const
{
	for(INT i=0; i<ParentNodes.Num(); i++)
	{
		if( ParentNodes(i)->NodeTickTag != SkelComponent->TickTag )
		{
			return FALSE;
		}
	}
	return TRUE;
}

void UAnimNodeBlendBase::GetNodesInternal(TArray<UAnimNode*>& Nodes)
{
	// make sure we're only called from inside GetNodes() or another GetNodesInternal()
	checkSlow(UAnimNode::bNodeSearching);

	if (SearchTag != UAnimNode::CurrentSearchTag)
	{
		SearchTag = UAnimNode::CurrentSearchTag;
		Nodes.AddItem(this);
		for (INT i = 0; i < Children.Num(); i++)
		{
			if (Children(i).Anim != NULL)
			{
				Children(i).Anim->GetNodesInternal(Nodes);
			}
		}
	}
}

void UAnimNodeSequence::OnBecomeRelevant()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	eventOnBecomeRelevant();
#else
	Super::OnBecomeRelevant();

	if (ActiveCameraAnimInstance != NULL)
	{
		ActiveCameraAnimInstance->CurTime = CurrentTime;
		ActiveCameraAnimInstance->PlayRate = Rate;
	}
#endif
}

void UAnimNodeSequence::OnCeaseRelevant()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	eventOnCeaseRelevant();
#else
	if( ActiveCameraAnimInstance != NULL )
	{
		ActiveCameraAnimInstance->PlayRate = 0;
	}

	Super::OnCeaseRelevant();
#endif
}

void UAnimNode::PlayAnim(UBOOL bLoop, FLOAT Rate, FLOAT StartTime)
{}

void UAnimNode::StopAnim()
{}

UAnimNode* UAnimNode::FindAnimNode(FName InNodeName)
{
	TArray<UAnimNode*> Nodes;
	this->GetNodes( Nodes );

	for(INT i=0; i<Nodes.Num(); i++)
	{
		checkSlow( Nodes(i) );
		if( Nodes(i)->NodeName == InNodeName )
		{
			return Nodes(i);
		}
	}

	return NULL;
}

void UAnimNodeBlendBase::PlayAnim(UBOOL bLoop, FLOAT Rate, FLOAT StartTime)
{
	// pass on the call to our children
	for (INT i = 0; i < Children.Num(); i++)
	{
		if (Children(i).Anim != NULL)
		{
			Children(i).Anim->PlayAnim(bLoop, Rate, StartTime);
		}
	}
}

void UAnimNodeBlendBase::StopAnim()
{
	// pass on the call to our children
	for (INT i = 0; i < Children.Num(); i++)
	{
		if (Children(i).Anim != NULL)
		{
			Children(i).Anim->StopAnim();
		}
	}
}

void UAnimNodeBlendBase::OnChildAnimEnd(UAnimNodeSequence* Child, FLOAT PlayedTime, FLOAT ExcessTime)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	for (INT Index = 0; Index < ParentNodes.Num(); ++Index)
	{
		ParentNodes(Index)->OnChildAnimEnd(Child,PlayedTime,ExcessTime);
	}
#else
	for(INT i=0; i<ParentNodes.Num(); i++)
	{
		if (ParentNodes(i)->NodeEndEventTick!=SkelComponent->TickTag)
		{
			ParentNodes(i)->OnChildAnimEnd(Child, PlayedTime, ExcessTime);
			ParentNodes(i)->NodeEndEventTick = SkelComponent->TickTag;
		}
	}
#endif
}
