#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "UnAnimTree.h"

UAnimNodeSequence* UAnimNodeSlot::GetCustomAnimNodeSeq()
{
	if( CustomChildIndex > 0 )
	{
		return Cast<UAnimNodeSequence>(Children(CustomChildIndex).Anim);
	}

	return NULL;
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)

static_assert(sizeof(FAnimBlendChild) == 0x40);
static_assert(offsetof(UAnimNodeBlendBase, Children) == 0xbc);
static_assert(sizeof(UAnimNodeSlot) == 0xf0);
static_assert(offsetof(UAnimNodeSlot, PendingBlendOutTime) == 0xd0);
static_assert(offsetof(UAnimNodeSlot, CustomChildIndex) == 0xd4);
static_assert(offsetof(UAnimNodeSlot, TargetWeight) == 0xdc);
static_assert(offsetof(UAnimNodeSlot, BlendTimeToGo) == 0xe8);
static_assert(offsetof(UAnimNodeSlot, SynchNode) == 0xec);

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
		const FLOAT ChannelWeight = SlotInfo.ChannelWeights.IsValidIndex(ChannelIndex)
			? Clamp(SlotInfo.ChannelWeights(ChannelIndex), 0.0f, 1.0f)
			: 0.0f;
		Children(ChildIndex).Weight = ChannelWeight * (1.0f - Accumulated);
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
