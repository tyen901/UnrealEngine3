#include "EnginePrivate.h"
#include "EngineAnimClasses.h"

#if UE3_RETAIL_NATIVE_LOOKUP

IMPLEMENT_CLASS(UAnimNodeBlendDirectional);
IMPLEMENT_CLASS(USkelControlTrail);
IMPLEMENT_CLASS(UAnimNodeRandom);

static_assert(sizeof(UAnimNodeBlendDirectional) == 0xd8);
static_assert(offsetof(UAnimNodeBlendDirectional, DirAngle) == 0xd0);
static_assert(sizeof(USkelControlTrail) == 0xb8);
static_assert(offsetof(USkelControlTrail, TrailBoneLocations) == 0xac);

void UAnimNodeBlendDirectional::TickAnim(FLOAT DeltaSeconds)
{
	check(Children.Num() == 4);
	if (AActor* Actor = SkelComponent->GetOwner())
	{
		FVector Velocity = Actor->Velocity;
		Velocity.Z = 0.f;
		FLOAT Target = 0.f;
		if (!Velocity.IsNearlyZero())
		{
			Velocity = Velocity.SafeNormal();
			FVector Forward = Actor->Rotation.Vector();
			Forward.Z = 0.f;
			Forward = Forward.SafeNormal();
			const FVector Left = (Forward ^ FVector(0.f,0.f,1.f)).SafeNormal();
			Target = appAcos(Clamp(Forward | Velocity,-1.f,1.f));
			if ((Left | Velocity) > 0.f)
			{
				Target = -Target;
			}
		}
		const FLOAT Delta = FindDeltaAngle(DirAngle,Target);
		if (Delta != 0.f)
		{
			const FLOAT MaxDelta = DeltaSeconds * DirDegreesPerSecond * (PI / 180.f);
			DirAngle = UnwindHeading(DirAngle + Clamp(Delta,-MaxDelta,MaxDelta));
		}
	}

	const FLOAT AbsoluteAngle = Abs(DirAngle);
	const FLOAT Direction = AbsoluteAngle / (0.5f * PI);
	const INT Side = DirAngle < 0.f ? 2 : 3;
	for (INT Index = 0; Index < 4; ++Index)
	{
		Children(Index).Weight = 0.f;
	}

	if (SkelComponent->PredictedLODLevel < SingleAnimAtOrAboveLOD)
	{
		if (Direction < 1.f)
		{
			Children(0).Weight = 1.f - Direction;
			Children(Side).Weight = Direction;
		}
		else
		{
			Children(1).Weight = Direction - 1.f;
			Children(Side).Weight = 2.f - Direction;
		}
	}
	else
	{
		INT Dominant = 1;
		if (DirAngle >= -0.75f * PI && DirAngle < 0.75f * PI)
		{
			Dominant = DirAngle >= -0.25f * PI && DirAngle < 0.25f * PI ? 0 : Side;
		}
		Children(Dominant).Weight = 1.f;
	}
	Super::TickAnim(DeltaSeconds);
}

void USkelControlTrail::TickSkelControl(FLOAT DeltaSeconds, USkeletalMeshComponent* SkelComp)
{
	Super::TickSkelControl(DeltaSeconds,SkelComp);
	ThisTimstep = DeltaSeconds;
	if (ControlStrength < KINDA_SMALL_NUMBER)
	{
		bHadValidStrength = FALSE;
	}
}

void USkelControlTrail::GetAffectedBones(INT BoneIndex, USkeletalMeshComponent* SkelComp, TArray<INT>& OutBoneIndices)
{
	if (ChainLength < 2)
	{
		return;
	}

	const TArray<FMeshBone>& Skeleton = SkelComp->SkeletalMesh->RefSkeleton;
	OutBoneIndices.Add(ChainLength);
	for (INT Index = ChainLength - 1; Index >= 0; --Index)
	{
		OutBoneIndices(Index) = BoneIndex;
		if (Index > 0)
		{
			if (BoneIndex == 0)
			{
				OutBoneIndices.Empty();
				return;
			}
			BoneIndex = Skeleton(BoneIndex).ParentIndex;
		}
	}
}

void USkelControlTrail::CalculateNewBoneTransforms(INT BoneIndex, USkeletalMeshComponent* SkelComp,
	TArray<FSkelControlTransform>& OutBoneTransforms)
{
	TArray<INT> Chain;
	GetAffectedBones(BoneIndex,SkelComp,Chain);
	if (!Chain.Num())
	{
		return;
	}

	// The retail trail persists world-space points, not a previous component matrix.
	const FMatrix& ToWorld = SkelComp->LocalToWorld;
	const FMatrix FromWorld = ToWorld.Inverse();
	const UBOOL bHasStrength = ControlStrength > 0.f;
	if (TrailBoneLocations.Num() != Chain.Num() || (bHasStrength && !bHadValidStrength))
	{
		TrailBoneLocations.Empty(Chain.Num());
		for (INT Index = 0; Index < Chain.Num(); ++Index)
		{
			TrailBoneLocations.AddItem((SkelComp->SpaceBases(Chain(Index)) * ToWorld).GetOrigin());
		}
	}
	bHadValidStrength = bHasStrength;

	OutBoneTransforms.Add(Chain.Num());
	OutBoneTransforms(0) = SkelComp->SpaceBases(Chain(0));
	TrailBoneLocations(0) = (OutBoneTransforms(0) * ToWorld).GetOrigin();
	const FLOAT Correction = Clamp(ThisTimstep * TrailRelaxation,0.f,1.f);
	const FVector ChainAxis = GetAxisDirVector(ChainBoneAxis,bInvertChainBoneAxis);

	for (INT Index = 1; Index < Chain.Num(); ++Index)
	{
		const FMatrix& ParentBone = SkelComp->SpaceBases(Chain(Index - 1));
		const FMatrix& ChildBone = SkelComp->SpaceBases(Chain(Index));
		const FVector AimOffset = (ChildBone * ToWorld).GetOrigin() - (ParentBone * ToWorld).GetOrigin();
		const FVector ParentPoint = TrailBoneLocations(Index - 1);
		FVector& ChildPoint = TrailBoneLocations(Index);
		ChildPoint += (ParentPoint + AimOffset - ChildPoint) * Correction;

		if (bLimitStretch)
		{
			const FVector Delta = ChildPoint - ParentPoint;
			const FLOAT Span = Delta.Size();
			const FLOAT Limit = AimOffset.Size() + StretchLimit;
			if (Span > Limit && Span > SMALL_NUMBER)
			{
				ChildPoint = ParentPoint + Delta * (Limit / Span);
			}
		}

		FMatrix& Child = OutBoneTransforms(Index);
		Child = ChildBone;
		Child.SetOrigin(FVector(FromWorld.TransformFVector(ChildPoint)));
		FMatrix& Parent = OutBoneTransforms(Index - 1);
		const FVector PresentDirection = FVector(Parent.TransformNormal(ChainAxis)).SafeNormal();
		const FVector DesiredDirection = (Child.GetOrigin() - Parent.GetOrigin()).SafeNormal();
		const FVector ParentOrigin = Parent.GetOrigin();
		Parent.SetOrigin(FVector::ZeroVector);
		Parent = Parent * FQuatRotationTranslationMatrix(FQuatFindBetween(PresentDirection,DesiredDirection),FVector::ZeroVector);
		Parent.SetOrigin(ParentOrigin);
	}

	const FVector Tip = OutBoneTransforms.Last().GetOrigin();
	OutBoneTransforms.Last() = OutBoneTransforms(Chain.Num() - 2);
	OutBoneTransforms.Last().SetOrigin(Tip);
}

static_assert(sizeof(FRandomAnimInfo) == 0x18);
static_assert(offsetof(FRandomAnimInfo, LoopCount) == 0x14);
static_assert(sizeof(UAnimNodeRandom) == 0xf8);
static_assert(offsetof(UAnimNodeRandom, PendingChildIndex) == 0xf4);

void UAnimNodeRandom::InitAnim(USkeletalMeshComponent* MeshComp, UAnimNodeBlendBase* Parent)
{
	Super::InitAnim(MeshComp,Parent);
	const INT Difference = Children.Num() - RandomInfo.Num();
	if (Difference > 0)
	{
		RandomInfo.AddZeroed(Difference);
	}
	else if (Difference < 0)
	{
		RandomInfo.Remove(Children.Num(),-Difference);
	}
	if (!Children.IsValidIndex(ActiveChildIndex) || !Children(ActiveChildIndex).Anim ||
		!PlayingSeqNode || !PlayingSeqNode->IsChildOf(Children(ActiveChildIndex).Anim) || !PlayingSeqNode->bPlaying)
	{
		PlayPendingAnimation(0.f);
	}
}

void UAnimNodeRandom::OnAddChild(INT ChildNum)
{
	Super::OnAddChild(ChildNum);
	if (ChildNum >= 0)
	{
		if (ChildNum < RandomInfo.Num())
		{
			RandomInfo.InsertZeroed(ChildNum,1);
		}
		else
		{
			RandomInfo.AddZeroed(ChildNum + 1 - RandomInfo.Num());
		}
		FRandomAnimInfo& Info = RandomInfo(ChildNum);
		Info.Chance = 1.f;
		Info.BlendInTime = 0.25f;
		Info.PlayRateRange = FVector2D(1.f,1.f);
	}
}

void UAnimNodeRandom::OnRemoveChild(INT ChildNum)
{
	Super::OnRemoveChild(ChildNum);
	if (RandomInfo.IsValidIndex(ChildNum))
	{
		RandomInfo.Remove(ChildNum);
	}
}

void UAnimNodeRandom::OnChildAnimEnd(UAnimNodeSequence* Child, FLOAT PlayedTime, FLOAT ExcessTime)
{
	Super::OnChildAnimEnd(Child,PlayedTime,ExcessTime);
	if (Child && Child == PlayingSeqNode)
	{
		PlayPendingAnimation(0.f,ExcessTime);
	}
}

INT UAnimNodeRandom::PickNextAnimIndex()
{
	if (!Children.Num())
	{
		return INDEX_NONE;
	}
	if (PlayingSeqNode && RandomInfo.IsValidIndex(ActiveChildIndex) && RandomInfo(ActiveChildIndex).LoopCount > 0)
	{
		--RandomInfo(ActiveChildIndex).LoopCount;
		return ActiveChildIndex;
	}

	TArray<INT> Candidates;
	FLOAT TotalChance = 0.f;
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		if (Index != ActiveChildIndex && RandomInfo.IsValidIndex(Index) && RandomInfo(Index).Chance > 0.f && Children(Index).Anim)
		{
			Candidates.AddItem(Index);
			TotalChance += RandomInfo(Index).Chance;
		}
	}
	if (!Candidates.Num() || TotalChance <= 0.f)
	{
		return ActiveChildIndex;
	}

	FLOAT Roll = appFrand();
	INT Choice = 0;
	while (Choice < Candidates.Num() - 1)
	{
		const FLOAT Chance = RandomInfo(Candidates(Choice)).Chance / TotalChance;
		if (Roll <= Chance)
		{
			break;
		}
		Roll -= Chance;
		++Choice;
	}
	const INT Selected = Candidates(Choice);
	FRandomAnimInfo& Info = RandomInfo(Selected);
	const INT Minimum = Info.LoopCountMin;
	const INT Maximum = Info.LoopCountMax;
	Info.LoopCount = Maximum > Minimum ? Minimum + appRand() % (Maximum - Minimum + 1) : Max(Minimum,Maximum);
	return Selected;
}

void UAnimNodeRandom::PlayPendingAnimation(FLOAT BlendTime, FLOAT StartTime)
{
	if (!Children.IsValidIndex(PendingChildIndex) || !RandomInfo.IsValidIndex(PendingChildIndex) || !Children(PendingChildIndex).Anim)
	{
		PendingChildIndex = PickNextAnimIndex();
	}
	if (!Children.IsValidIndex(PendingChildIndex) || !RandomInfo.IsValidIndex(PendingChildIndex) || !Children(PendingChildIndex).Anim)
	{
		return;
	}

	SetActiveChild(PendingChildIndex,BlendTime);
	PlayingSeqNode = Cast<UAnimNodeSequence>(Children(ActiveChildIndex).Anim);
	if (PlayingSeqNode)
	{
		const FRandomAnimInfo& Info = RandomInfo(ActiveChildIndex);
		const FLOAT Rate = Lerp(Info.PlayRateRange.X,Info.PlayRateRange.Y,appFrand());
		PlayingSeqNode->PlayAnim(FALSE,Rate < KINDA_SMALL_NUMBER ? 1.f : Rate,0.f);
		if (StartTime > 0.f)
		{
			PlayingSeqNode->SetPosition(StartTime * PlayingSeqNode->GetGlobalPlayRate(),TRUE);
		}
	}
	PendingChildIndex = PickNextAnimIndex();
}

void UAnimNodeRandom::TickAnim(FLOAT DeltaSeconds)
{
	if (!RandomInfo.IsValidIndex(ActiveChildIndex))
	{
		PlayPendingAnimation(0.f);
	}
	else if (ActiveChildIndex != PendingChildIndex && PlayingSeqNode && PlayingSeqNode->AnimSeq)
	{
		const FLOAT LeadTime = RandomInfo(ActiveChildIndex).BlendInTime;
		if (LeadTime > 0.f && LeadTime >= PlayingSeqNode->GetTimeLeft())
		{
			PlayPendingAnimation(0.f);
		}
	}
	Super::TickAnim(DeltaSeconds);
}

namespace UE3::RetailEngine
{
UClass* StaticClassAnimNodeBlendDirectional() { return UAnimNodeBlendDirectional::StaticClass(); }
UClass* StaticClassSkelControlTrail() { return USkelControlTrail::StaticClass(); }
UClass* StaticClassAnimNodeRandom() { return UAnimNodeRandom::StaticClass(); }
}

#endif
