#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "UnAnimTree.h"

IMPLEMENT_CLASS(UAnimNodeSlot);

UAnimNodeSequence* UAnimNodeSlot::GetCustomAnimNodeSeq()
{
	if( CustomChildIndex > 0 )
	{
		return Cast<UAnimNodeSequence>(Children(CustomChildIndex).Anim);
	}

	return NULL;
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "UnCoreNative.h"

static_assert(sizeof(FAnimBlendChild) == 0x40);
static_assert(offsetof(UAnimNodeBlendBase, Children) == 0xbc);
static_assert(sizeof(UAnimNodeSlot) == 0xf0);
static_assert(offsetof(UAnimNodeSlot, PendingBlendOutTime) == 0xd0);
static_assert(offsetof(UAnimNodeSlot, CustomChildIndex) == 0xd4);
static_assert(offsetof(UAnimNodeSlot, TargetChildIndex) == 0xd8);
static_assert(offsetof(UAnimNodeSlot, TargetWeight) == 0xdc);
static_assert(offsetof(UAnimNodeSlot, BlendTimeToGo) == 0xe8);
static_assert(offsetof(UAnimNodeSlot, SynchNode) == 0xec);

namespace
{
const Native* FindAnimNodeSlotNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Callback;
	} Entries[] = {
#define SLOT_NATIVE(Function) { TEXT("intUAnimNodeSlot" #Function), static_cast<Native>(&UAnimNodeSlot::Function) }
		SLOT_NATIVE(execAddToSynchGroup),
		SLOT_NATIVE(execSetRootBoneAxisOption),
		SLOT_NATIVE(execGetCustomAnimNodeSeq),
		SLOT_NATIVE(execSetActorAnimEndNotification),
		SLOT_NATIVE(execSetCustomAnim),
		SLOT_NATIVE(execStopCustomAnim),
		SLOT_NATIVE(execGetPlayedAnimation),
		SLOT_NATIVE(execPlayCustomAnimByDuration),
		SLOT_NATIVE(execPlayCustomAnim),
#undef SLOT_NATIVE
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

FLOAT SumSlotChildWeights(const UAnimNodeSlot& Slot)
{
	FLOAT TotalWeight = 0.0f;
	for (INT ChildIndex = 0; ChildIndex < Slot.Children.Num(); ++ChildIndex)
	{
		TotalWeight += Slot.Children(ChildIndex).Weight;
	}
	return TotalWeight;
}

void ResetSlotTargetWeights(UAnimNodeSlot& Slot)
{
	Slot.TargetWeight.Empty();
	Slot.TargetWeight.AddZeroed(Slot.Children.Num());
	if (Slot.TargetWeight.Num() > 0)
	{
		Slot.TargetWeight(0) = 1.0f;
	}
}
}

void InitializeRetailAnimNodeSlotRegistrant(INT& Lookup)
{
	UAnimNodeSlot::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindAnimNodeSlotNative);
}

void UAnimNodeSlot::InitAnim(USkeletalMeshComponent* MeshComp, UAnimNodeBlendBase* Parent)
{
	Super::InitAnim(MeshComp, Parent);
	if (Children.Num() > 0 && SumSlotChildWeights(*this) <= ZERO_ANIMWEIGHT_THRESH)
	{
		Children(0).Weight = 1.0f;
	}
	if (TargetWeight.Num() != Children.Num())
	{
		ResetSlotTargetWeights(*this);
	}
	if (SumSlotChildWeights(*this) <= ZERO_ANIMWEIGHT_THRESH)
	{
		SetActiveChild(TargetChildIndex, 0.0f);
	}
	SynchNode = NULL;
}

void UAnimNodeSlot::TickAnim(FLOAT DeltaSeconds)
{
	if (bIsPlayingCustomAnim)
	{
		UAnimNodeSequence* Sequence = GetCustomAnimNodeSeq();
		if (!Sequence || !Sequence->AnimSeq)
		{
			StopCustomAnim(0.0f);
		}
		else if (PendingBlendOutTime >= 0.0f)
		{
			const FLOAT TimeLeft = Sequence->GetTimeLeft();
			if (TimeLeft <= PendingBlendOutTime)
			{
				StopCustomAnim(TimeLeft);
			}
		}
	}

	if (BlendTimeToGo > 0.0f)
	{
		if (DeltaSeconds < BlendTimeToGo)
		{
			for (INT ChildIndex = 0; ChildIndex < Children.Num(); ++ChildIndex)
			{
				FLOAT& Weight = Children(ChildIndex).Weight;
				Weight += ((TargetWeight(ChildIndex) - Weight) / BlendTimeToGo) * DeltaSeconds;
			}
			BlendTimeToGo -= DeltaSeconds;
		}
		else
		{
			BlendTimeToGo = 0.0f;
			for (INT ChildIndex = 0; ChildIndex < Children.Num(); ++ChildIndex)
			{
				Children(ChildIndex).Weight = TargetWeight(ChildIndex);
			}
		}
	}
	Super::TickAnim(DeltaSeconds);
}

void UAnimNodeSlot::OnAddChild(INT ChildNum)
{
	RenameChildConnectors();
	ResetSlotTargetWeights(*this);
}

void UAnimNodeSlot::OnRemoveChild(INT ChildNum)
{
	RenameChildConnectors();
	ResetSlotTargetWeights(*this);
}

void UAnimNodeSlot::RenameChildConnectors()
{
	if (Children.Num() == 0)
	{
		return;
	}

	Children(0).Name = FName(TEXT("Source"));
	for (INT ChildIndex = 1; ChildIndex < Children.Num(); ++ChildIndex)
	{
		Children(ChildIndex).Name = FName(*FString::Printf(TEXT("Channel %2d"), ChildIndex - 1));
	}
}

FLOAT UAnimNodeSlot::PlayCustomAnim(FName AnimName, FLOAT Rate, FLOAT BlendInTime,
	FLOAT BlendOutTime, UBOOL bLooping, UBOOL bOverride)
{
	if (AnimName == NAME_None || Rate == 0.0f)
	{
		return 0.0f;
	}

	if (CustomChildIndex < 1 || BlendInTime > 0.0f)
	{
		FLOAT BestWeight = 1.0f;
		CustomChildIndex = INDEX_NONE;
		for (INT Index = 1; Index < Children.Num(); ++Index)
		{
			if (CustomChildIndex == INDEX_NONE || Children(Index).Weight < BestWeight)
			{
				CustomChildIndex = Index;
				BestWeight = Children(Index).Weight;
				if (BestWeight <= ZERO_ANIMWEIGHT_THRESH)
				{
					break;
				}
			}
		}
	}
	if (CustomChildIndex < 1 || !Children.IsValidIndex(CustomChildIndex))
	{
		return 0.0f;
	}

	UAnimNodeSequence* Sequence = GetCustomAnimNodeSeq();
	if (!Sequence)
	{
		return 0.0f;
	}

	if (bOverride || !Sequence->bPlaying || Sequence->bLooping != bLooping ||
		Sequence->AnimSeqName != AnimName || Sequence->AnimSeq == NULL)
	{
		if (Sequence->AnimSeqName != AnimName || Sequence->AnimSeq == NULL)
		{
			Sequence->SetAnim(AnimName);
			if (Sequence->AnimSeq == NULL)
			{
				return 0.0f;
			}
		}
		Sequence->PlayAnim(bLooping, Rate, Rate > 0.0f ? 0.0f : Sequence->AnimSeq->SequenceLength);
	}

	SetActiveChild(CustomChildIndex, BlendInTime);
	bIsPlayingCustomAnim = TRUE;
	PendingBlendOutTime = bLooping ? -1.0f : BlendOutTime;
	SetActorAnimEndNotification(FALSE);
	return Sequence->GetAnimPlaybackLength();
}

void UAnimNodeSlot::PlayCustomAnimByDuration(FName AnimName, FLOAT Duration, FLOAT BlendInTime,
	FLOAT BlendOutTime, UBOOL bLooping, UBOOL bOverride)
{
	if (AnimName == NAME_None || Duration <= 0.0f)
	{
		return;
	}

	const UAnimSequence* AnimSequence = SkelComponent->FindAnimSequence(AnimName);
	if (AnimSequence)
	{
		FLOAT Rate = AnimSequence->SequenceLength / Duration;
		if (AnimSequence->RateScale > 0.0f)
		{
			Rate /= AnimSequence->RateScale;
		}
		PlayCustomAnim(AnimName, Rate, BlendInTime, BlendOutTime, bLooping, bOverride);
	}
}

FName UAnimNodeSlot::GetPlayedAnimation()
{
	if (bIsPlayingCustomAnim)
	{
		if (const UAnimNodeSequence* Sequence = GetCustomAnimNodeSeq())
		{
			return Sequence->AnimSeqName;
		}
	}
	return NAME_None;
}

void UAnimNodeSlot::SetCustomAnim(FName AnimName)
{
	if (bIsPlayingCustomAnim)
	{
		if (UAnimNodeSequence* Sequence = GetCustomAnimNodeSeq())
		{
			if (Sequence->AnimSeqName != AnimName)
			{
				Sequence->SetAnim(AnimName);
			}
		}
	}
}

void UAnimNodeSlot::AddToSynchGroup(FName GroupName)
{
	UAnimNodeSequence* Sequence = GetCustomAnimNodeSeq();
	if (!Sequence || Sequence->SynchGroupName == GroupName)
	{
		return;
	}

	if (!SynchNode)
	{
		TArray<UAnimNode*> Nodes;
		Nodes.Reserve(64);
		SkelComponent->Animations->GetNodes(Nodes, TRUE);
		for (INT NodeIndex = 0; NodeIndex < Nodes.Num(); ++NodeIndex)
		{
			SynchNode = Cast<UAnimNodeSynch>(Nodes(NodeIndex));
			if (SynchNode)
			{
				break;
			}
		}
	}
	if (SynchNode)
	{
		if (Sequence->SynchGroupName != NAME_None)
		{
			SynchNode->RemoveNodeFromGroup(Sequence, Sequence->SynchGroupName);
		}
		if (GroupName != NAME_None)
		{
			SynchNode->AddNodeToGroup(Sequence, GroupName);
		}
	}
}

void UAnimNodeSlot::MAT_SetAnimPosition(INT ChannelIndex, FName InAnimSeqName,
	FLOAT InPosition, UBOOL bFireNotifies, UBOOL bLooping)
{
	const INT ChildIndex = ChannelIndex + 1;
	if (ChildIndex < Children.Num())
	{
		if (UAnimNodeSequence* Sequence = Cast<UAnimNodeSequence>(Children(ChildIndex).Anim))
		{
			if (Sequence->AnimSeqName != InAnimSeqName)
			{
				Sequence->SetAnim(InAnimSeqName);
			}
			Sequence->bPlaying = FALSE;
			Sequence->bLooping = bLooping;
			Sequence->SetPosition(InPosition, bFireNotifies);
		}
	}
}

void UAnimNodeSlot::MAT_SetAnimWeights(const FAnimSlotInfo& SlotInfo)
{
	if (Children.Num() == 0)
	{
		return;
	}

	FLOAT Accumulated = 0.0f;
	for (INT ChildIndex = Children.Num() - 1; ChildIndex > 0; --ChildIndex)
	{
		const INT ChannelIndex = ChildIndex - 1;
		const FLOAT RequestedWeight = SlotInfo.ChannelWeights.IsValidIndex(ChannelIndex)
			? SlotInfo.ChannelWeights(ChannelIndex)
			: 0.0f;
		const FLOAT ChannelWeight = RequestedWeight >= 0.0f ? Min(RequestedWeight, 1.0f) : 0.0f;
		Children(ChildIndex).Weight = (1.0f - Accumulated) * ChannelWeight;
		Accumulated += Children(ChildIndex).Weight;
	}
	Children(0).Weight = 1.0f - Accumulated;
}

void UAnimNodeSlot::SetActorAnimEndNotification(UBOOL bNewStatus)
{
	for (INT Index = 1; Index < Children.Num(); ++Index)
	{
		if (UAnimNodeSequence* Sequence = Cast<UAnimNodeSequence>(Children(Index).Anim))
		{
			Sequence->bCauseActorAnimEnd = bIsPlayingCustomAnim && Index == CustomChildIndex ? bNewStatus : FALSE;
		}
	}
}

void UAnimNodeSlot::SetRootBoneAxisOption(BYTE AxisX, BYTE AxisY, BYTE AxisZ)
{
	if (UAnimNodeSequence* Sequence = GetCustomAnimNodeSeq())
	{
		Sequence->RootBoneOption[0] = AxisX;
		Sequence->RootBoneOption[1] = AxisY;
		Sequence->RootBoneOption[2] = AxisZ;
	}
}

void UAnimNodeSlot::StopCustomAnim(FLOAT BlendOutTime)
{
	if (bIsPlayingCustomAnim)
	{
		bIsPlayingCustomAnim = FALSE;
		SetActiveChild(0, BlendOutTime);
	}
}

void UAnimNodeSlot::SetActiveChild(INT ChildIndex, FLOAT BlendTime)
{
	if (!Children.IsValidIndex(ChildIndex))
	{
		ChildIndex = 0;
	}

	BlendTime *= 1.0f - Children(ChildIndex).Weight;
	if (BlendTime < ZERO_ANIMWEIGHT_THRESH)
	{
		BlendTime = 0.0f;
	}
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		const FLOAT Target = Index == ChildIndex ? 1.0f : 0.0f;
		TargetWeight(Index) = Target;
		if (BlendTime == 0.0f)
		{
			Children(Index).Weight = Target;
		}
	}
	TargetChildIndex = ChildIndex;
	BlendTimeToGo = BlendTime;
}

#endif
