// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "UnAnimTree.h"

IMPLEMENT_CLASS(UAnimNodeSynch);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "UnCoreNative.h"

static_assert(sizeof(UAnimNodeSynch) == 0xd8);
static_assert(offsetof(UAnimNodeSynch, Groups) == 0xcc);
static_assert(sizeof(FSynchGroup) == 0x2c);
static_assert(offsetof(FSynchGroup, MasterNode) == 0x0c);
static_assert(offsetof(FSynchGroup, GroupName) == 0x10);
static_assert(offsetof(FSynchGroup, RateScale) == 0x1c);
static_assert(offsetof(FSynchGroup, SharedMasterRelativePosition) == 0x24);
static_assert(offsetof(FSynchGroup, SharedMasterMoveDelta) == 0x28);

namespace
{
const Native* FindAnimNodeSynchNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Callback;
	} Entries[] = {
#define SYNCH_NATIVE(Function) { TEXT("intUAnimNodeSynch" #Function), static_cast<Native>(&UAnimNodeSynch::Function) }
		SYNCH_NATIVE(execSetGroupRateScale),
		SYNCH_NATIVE(execGetRelativePosition),
		SYNCH_NATIVE(execForceRelativePosition),
		SYNCH_NATIVE(execGetMasterNodeOfGroup),
		SYNCH_NATIVE(execRemoveNodeFromGroup),
		SYNCH_NATIVE(execAddNodeToGroup),
#undef SYNCH_NATIVE
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Callback;
		}
	}
	return NULL;
}
}

void InitializeRetailAnimNodeSynchRegistrant(INT& Lookup)
{
	UAnimNodeSynch::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindAnimNodeSynchNative);
}
#endif

void UAnimNodeSynch::AddNodeToGroup(UAnimNodeSequence* SeqNode, FName GroupName)
{
	if (!SeqNode || GroupName == NAME_None)
	{
		return;
	}

	for (INT Index = 0; Index < Groups.Num(); ++Index)
	{
		FSynchGroup& Group = Groups(Index);
		if (Group.GroupName == GroupName)
		{
			SeqNode->SynchGroupName = GroupName;
			Group.SeqNodes.AddUniqueItem(SeqNode);
			break;
		}
	}
}

void UAnimNodeSynch::RemoveNodeFromGroup(UAnimNodeSequence* SeqNode, FName GroupName)
{
	if (!SeqNode || GroupName == NAME_None)
	{
		return;
	}

	for (INT Index = 0; Index < Groups.Num(); ++Index)
	{
		FSynchGroup& Group = Groups(Index);
		if (Group.GroupName == GroupName)
		{
			SeqNode->SynchGroupName = NAME_None;
			Group.SeqNodes.RemoveItem(SeqNode);
			if (Group.MasterNode == SeqNode)
			{
				Group.MasterNode = NULL;
				UpdateMasterNodeForGroup(Group);
			}
			break;
		}
	}
}

void UAnimNodeSynch::ForceRelativePosition(FName GroupName, FLOAT RelativePosition)
{
	for (INT Index = 0; Index < Groups.Num(); ++Index)
	{
		FSynchGroup& Group = Groups(Index);
		if (Group.GroupName == GroupName)
		{
			for (INT NodeIndex = 0; NodeIndex < Group.SeqNodes.Num(); ++NodeIndex)
			{
				UAnimNodeSequence* Sequence = Group.SeqNodes(NodeIndex);
				if (Sequence && Sequence->AnimSeq)
				{
					Sequence->SetPosition(Sequence->FindGroupPosition(RelativePosition), FALSE);
				}
			}
		}
	}
}

FLOAT UAnimNodeSynch::GetRelativePosition(FName GroupName)
{
	for (INT Index = 0; Index < Groups.Num(); ++Index)
	{
		const FSynchGroup& Group = Groups(Index);
		if (Group.GroupName == GroupName)
		{
			if (Group.MasterNode)
			{
				return Group.MasterNode->GetGroupRelativePosition();
			}
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
			debugf(TEXT("UAnimNodeSynch::GetRelativePosition, no master node for group %s"), *Group.GroupName.ToString());
#endif
		}
	}
	return 0.f;
}

UAnimNodeSequence* UAnimNodeSynch::GetMasterNodeOfGroup(FName GroupName)
{
	for (INT Index = 0; Index < Groups.Num(); ++Index)
	{
		if (Groups(Index).GroupName == GroupName)
		{
			return Groups(Index).MasterNode;
		}
	}
	return NULL;
}

void UAnimNodeSynch::SetGroupRateScale(FName GroupName, FLOAT NewRateScale)
{
	for (INT Index = 0; Index < Groups.Num(); ++Index)
	{
		if (Groups(Index).GroupName == GroupName)
		{
			Groups(Index).RateScale = NewRateScale;
		}
	}
}

void UAnimNodeSynch::InitAnim(USkeletalMeshComponent* MeshComp, UAnimNodeBlendBase* Parent)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	RepopulateGroups();
	Super::InitAnim(MeshComp, Parent);
#else
	START_INITANIM_TIMER
	{
		EXCLUDE_PARENT_TIME
		Super::InitAnim(MeshComp, Parent);
	}
	RepopulateGroups();
#endif
}

void UAnimNodeSynch::RepopulateGroups()
{
	if (UAnimNode* Input = Children(0).Anim)
	{
		TArray<UAnimNodeSequence*> Nodes;
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		constexpr INT InitialSequenceCapacity = 64;
		Nodes.Reserve(InitialSequenceCapacity);
#endif
		Input->GetAnimSeqNodes(Nodes);
		for (INT Index = 0; Index < Groups.Num(); ++Index)
		{
			FSynchGroup& Group = Groups(Index);
			Group.SeqNodes.Empty();
			if (Group.GroupName != NAME_None)
			{
				for (INT NodeIndex = 0; NodeIndex < Nodes.Num(); ++NodeIndex)
				{
					UAnimNodeSequence* Sequence = Nodes(NodeIndex);
					if (Sequence->SynchGroupName == Group.GroupName)
					{
						Group.SeqNodes.AddItem(Sequence);
					}
				}
			}
			Group.MasterNode = NULL;
			UpdateMasterNodeForGroup(Group);
		}
	}
}

void UAnimNodeSynch::UpdateMasterNodeForGroup(FSynchGroup& Group)
{
	UAnimNodeSequence* Master = Group.MasterNode;
	if (!Master || Master->NodeTotalWeight < 1.f - ZERO_ANIMWEIGHT_THRESH)
	{
		FLOAT HighestWeight = Master ? Master->NodeTotalWeight : 0.f;
		for (INT Index = 0; Index < Group.SeqNodes.Num(); ++Index)
		{
			UAnimNodeSequence* Candidate = Group.SeqNodes(Index);
			if (Candidate && !Candidate->bForceAlwaysSlave && Candidate->NodeTotalWeight >= HighestWeight)
			{
				Master = Candidate;
				HighestWeight = Candidate->NodeTotalWeight;
			}
		}
		Group.MasterNode = Master;
	}
}

void UAnimNodeSynch::TickAnim(FLOAT DeltaSeconds)
{
	Super::TickAnim(DeltaSeconds);
	if (GIsEditor && !GIsGame)
	{
		RepopulateGroups();
	}

	for (INT Index = 0; Index < Groups.Num(); ++Index)
	{
		FSynchGroup& Group = Groups(Index);
		UpdateMasterNodeForGroup(Group);
		UAnimNodeSequence* Master = Group.MasterNode;
		if (!Master || !Master->AnimSeq)
		{
			continue;
		}

		const FLOAT OldPosition = Master->CurrentTime;
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		const FLOAT MasterMoveDelta = Master->AnimSeq->RateScale * Master->Rate * Group.RateScale * DeltaSeconds;
#else
		const FLOAT MasterMoveDelta = Group.RateScale * Master->Rate * Master->AnimSeq->RateScale * DeltaSeconds;
#endif
		if (Master->bPlaying)
		{
			Master->PreviousTime = OldPosition;
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
			const FLOAT Advance = Group.bUseSharedMasterControlNode ? Group.SharedMasterMoveDelta : MasterMoveDelta;
			Master->AdvanceBy(Advance, DeltaSeconds, TRUE);
			Group.SharedMasterMoveDelta = MasterMoveDelta;
#else
			Master->AdvanceBy(MasterMoveDelta, DeltaSeconds, TRUE);
#endif
		}

		if (Group.MasterNode != Master || Master->CurrentTime == OldPosition ||
			!Master->AnimSeq || !(Master->AnimSeq->SequenceLength > 0.f))
		{
			continue;
		}
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		const FLOAT Phase = Group.bUseSharedMasterControlNode ?
			Group.SharedMasterRelativePosition : Master->GetGroupRelativePosition();
		Group.SharedMasterRelativePosition = Phase;
#else
		const FLOAT Phase = Master->GetGroupRelativePosition();
#endif

		for (INT NodeIndex = 0; NodeIndex < Group.SeqNodes.Num(); ++NodeIndex)
		{
			UAnimNodeSequence* Sequence = Group.SeqNodes(NodeIndex);
			if (!Sequence || Sequence == Master || !Sequence->AnimSeq ||
				!(Sequence->AnimSeq->SequenceLength > 0.f))
			{
				continue;
			}

			const FLOAT Length = Sequence->AnimSeq->SequenceLength;
			const FLOAT PreviousTime = Sequence->CurrentTime;
			const FLOAT NewTime = Sequence->FindGroupPosition(Phase);
			FLOAT MoveDelta = appFmod(NewTime - PreviousTime, Length);
			if (MoveDelta * MasterMoveDelta < 0.f)
			{
				MoveDelta += MoveDelta >= 0.f ? -Length : Length;
			}
			Sequence->PreviousTime = PreviousTime;
			Sequence->AdvanceBy(MoveDelta, DeltaSeconds, Group.bFireSlaveNotifies);
		}
	}
}
