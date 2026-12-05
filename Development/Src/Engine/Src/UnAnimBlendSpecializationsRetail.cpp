#include "EnginePrivate.h"
#include "EngineAnimClasses.h"

#if UE3_RETAIL_NATIVE_LOOKUP

IMPLEMENT_CLASS(UAnimNodeBlendByBase);
IMPLEMENT_CLASS(UAnimNodeBlendByPhysics);
IMPLEMENT_CLASS(UAnimNodeBlendByPosture);
IMPLEMENT_CLASS(UAnimNodeMirror);
IMPLEMENT_CLASS(UAnimNodeScalePlayRate);
IMPLEMENT_CLASS(UAnimNodeScaleRateBySpeed);

static_assert(sizeof(UAnimNodeBlendByBase) == 0xfc);
static_assert(offsetof(UAnimNodeBlendByBase, ActorTag) == 0xe8);
static_assert(offsetof(UAnimNodeBlendByBase, CachedBase) == 0xf8);
static_assert(sizeof(UAnimNodeBlendByPhysics) == 0xe4);
static_assert(sizeof(UAnimNodeBlendByPosture) == 0xe4);
static_assert(sizeof(UAnimNodeMirror) == 0xd0);
static_assert(sizeof(UAnimNodeScalePlayRate) == 0xd0);
static_assert(sizeof(UAnimNodeScaleRateBySpeed) == 0xd4);

void UAnimNodeBlendByBase::TickAnim(FLOAT DeltaSeconds)
{
	AActor* Actor = SkelComponent ? SkelComponent->GetOwner() : NULL;
	if (Actor && Actor->Base != CachedBase)
	{
		CachedBase = Actor->Base;
		INT NextChild = 0;
		if (CachedBase)
		{
			if ((Type == BBT_ByActorTag && CachedBase->Tag == ActorTag) ||
				(Type == BBT_ByActorClass && CachedBase->GetClass() == ActorClass))
			{
				NextChild = 1;
			}
		}
		if (NextChild != ActiveChildIndex)
		{
			SetActiveChild(NextChild, bJustBecameRelevant ? 0.f : BlendTime);
		}
	}
	Super::TickAnim(DeltaSeconds);
}

void UAnimNodeBlendByPhysics::TickAnim(FLOAT DeltaSeconds)
{
	const APawn* Pawn = SkelComponent ? Cast<APawn>(SkelComponent->GetOwner()) : NULL;
	if (Pawn && Pawn->Physics != ActiveChildIndex)
	{
		SetActiveChild(Pawn->Physics, 0.1f);
	}
	Super::TickAnim(DeltaSeconds);
}

void UAnimNodeBlendByPosture::TickAnim(FLOAT DeltaSeconds)
{
	const APawn* Pawn = SkelComponent ? Cast<APawn>(SkelComponent->GetOwner()) : NULL;
	if (Pawn)
	{
		const INT NextChild = Pawn->bIsCrouched ? 1 : 0;
		if (NextChild != ActiveChildIndex)
		{
			SetActiveChild(NextChild, 0.1f);
		}
	}
	Super::TickAnim(DeltaSeconds);
}

void UAnimNodeMirror::GetBoneAtoms(FBoneAtomArray& Atoms, const TArray<BYTE>& DesiredBones,
	FBoneAtom& RootMotionDelta, INT& bHasRootMotion, FCurveKeyArray& CurveKeys)
{
	if (GetCachedResults(Atoms,RootMotionDelta,bHasRootMotion,CurveKeys,DesiredBones.Num()))
	{
		return;
	}
	if (bEnableMirroring)
	{
		GetMirroredBoneAtoms(Atoms,0,DesiredBones,RootMotionDelta,bHasRootMotion,CurveKeys);
		SaveCachedResults(Atoms,RootMotionDelta,bHasRootMotion,CurveKeys,DesiredBones.Num());
	}
	else if (UAnimNode* Child = Children(0).Anim)
	{
		Child->GetBoneAtoms(Atoms,DesiredBones,RootMotionDelta,bHasRootMotion,CurveKeys);
	}
	else
	{
		RootMotionDelta.SetIdentity();
		bHasRootMotion = 0;
		FillWithRefPose(Atoms,DesiredBones,SkelComponent->SkeletalMesh->RefSkeleton);
	}
}

void UAnimNodeScalePlayRate::TickAnim(FLOAT DeltaSeconds)
{
	if (Children(0).Anim)
	{
		TArray<UAnimNodeSequence*> Sequences;
		Children(0).Anim->GetAnimSeqNodes(Sequences);
		const FLOAT Rate = GetScaleValue();
		for (INT Index = 0; Index < Sequences.Num(); ++Index)
		{
			Sequences(Index)->Rate = Rate;
		}
	}
	Super::TickAnim(DeltaSeconds);
}

FLOAT UAnimNodeScalePlayRate::GetScaleValue()
{
	return ScaleByValue;
}

FLOAT UAnimNodeScaleRateBySpeed::GetScaleValue()
{
	const AActor* Actor = SkelComponent ? SkelComponent->GetOwner() : NULL;
	return Actor && BaseSpeed > KINDA_SMALL_NUMBER ? Actor->Velocity.Size() / BaseSpeed : ScaleByValue;
}

namespace UE3::RetailEngine
{
UClass* StaticClassAnimNodeBlendByBase() { return UAnimNodeBlendByBase::StaticClass(); }
UClass* StaticClassAnimNodeBlendByPhysics() { return UAnimNodeBlendByPhysics::StaticClass(); }
UClass* StaticClassAnimNodeBlendByPosture() { return UAnimNodeBlendByPosture::StaticClass(); }
UClass* StaticClassAnimNodeMirror() { return UAnimNodeMirror::StaticClass(); }
UClass* StaticClassAnimNodeScalePlayRate() { return UAnimNodeScalePlayRate::StaticClass(); }
UClass* StaticClassAnimNodeScaleRateBySpeed() { return UAnimNodeScaleRateBySpeed::StaticClass(); }
}

#endif
