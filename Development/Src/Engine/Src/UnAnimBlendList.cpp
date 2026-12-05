#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "UnAnimTree.h"
#include "UnCoreNative.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
IMPLEMENT_CLASS(UAnimNodeBlendList);
IMPLEMENT_CLASS(UAnimNodeBlendBySpeed);

static_assert(sizeof(UAnimNodeBlendList) == 0xe4);
static_assert(sizeof(UAnimNodeBlendBySpeed) == 0x108);
static_assert(offsetof(UAnimNodeBlendBySpeed, Speed) == 0xe4);
static_assert(offsetof(UAnimNodeBlendBySpeed, LastChannel) == 0xe8);
static_assert(offsetof(UAnimNodeBlendBySpeed, Constraints) == 0xf8);
static_assert(offsetof(UAnimNodeBlendList, TargetWeight) == 0xcc);
static_assert(offsetof(UAnimNodeBlendList, BlendTimeToGo) == 0xd8);
static_assert(offsetof(UAnimNodeBlendList, ActiveChildIndex) == 0xdc);

namespace
{
const Native* FindRetailAnimNodeBlendListNative(const TCHAR* Name)
{
	static const Native SetActiveChild = static_cast<Native>(&UAnimNodeBlendList::execSetActiveChild);
	return appStrcmp(Name, TEXT("intUAnimNodeBlendListexecSetActiveChild")) == 0 ? &SetActiveChild : NULL;
}
}

void InitializeRetailAnimNodeBlendListRegistrant(INT& Lookup)
{
	UAnimNodeBlendList::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindRetailAnimNodeBlendListNative);
}

void UAnimNodeBlendList::ResetTargetWeights()
{
	TargetWeight.Empty(Children.Num());
	TargetWeight.AddZeroed(Children.Num());
	if (TargetWeight.Num() != 0)
	{
		TargetWeight(0) = 1.f;
	}
}

void UAnimNodeBlendList::InitAnim(USkeletalMeshComponent* MeshComp, UAnimNodeBlendBase* Parent)
{
	Super::InitAnim(MeshComp, Parent);
	if (TargetWeight.Num() != Children.Num())
	{
		ResetTargetWeights();
	}
	if (GetChildWeightTotal() <= ZERO_ANIMWEIGHT_THRESH)
	{
		SetActiveChild(ActiveChildIndex, 0.f);
	}
}

void UAnimNodeBlendList::TickAnim(FLOAT DeltaSeconds)
{
	if (BlendTimeToGo > 0.f)
	{
		if (DeltaSeconds < BlendTimeToGo)
		{
			for (INT Index = 0; Index < Children.Num(); ++Index)
			{
				FLOAT& Weight = Children(Index).Weight;
				Weight += ((TargetWeight(Index) - Weight) / BlendTimeToGo) * DeltaSeconds;
			}
			BlendTimeToGo -= DeltaSeconds;
		}
		else
		{
			BlendTimeToGo = 0.f;
			for (INT Index = 0; Index < Children.Num(); ++Index)
			{
				Children(Index).Weight = TargetWeight(Index);
			}
		}
	}
	Super::TickAnim(DeltaSeconds);
}

void UAnimNodeBlendList::SetActiveChild(INT ChildIndex, FLOAT BlendTime)
{
	if (!Children.IsValidIndex(ChildIndex))
	{
		ChildIndex = 0;
	}
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		const FLOAT Target = Index == ChildIndex ? 1.f : 0.f;
		TargetWeight(Index) = Target;
		if (BlendTime == 0.f)
		{
			Children(Index).Weight = Target;
		}
	}
	BlendTimeToGo = BlendTime;
	ActiveChildIndex = ChildIndex;
	if (bPlayActiveChild)
	{
		if (UAnimNodeSequence* Sequence = Cast<UAnimNodeSequence>(Children(ChildIndex).Anim))
		{
			Sequence->PlayAnim(Sequence->bLooping, Sequence->Rate, 0.f);
		}
	}
}

void UAnimNodeBlendList::OnAddChild(INT)
{
	RenameChildConnectors();
	ResetTargetWeights();
}

void UAnimNodeBlendList::OnRemoveChild(INT)
{
	RenameChildConnectors();
	ResetTargetWeights();
}

void UAnimNodeBlendBySpeed::OnBecomeRelevant()
{
	Super::OnBecomeRelevant();
	LastChannel = INDEX_NONE;
}

void UAnimNodeBlendBySpeed::TickAnim(FLOAT DeltaSeconds)
{
	const INT NumChannels = Children.Num();
	if (NumChannels >= 2 && Constraints.Num() >= NumChannels)
	{
		Speed = CalcSpeed();
		INT Channel = 0;
		while (Channel < NumChannels - 1 && Speed > Constraints(Channel))
		{
			++Channel;
		}

		if (Channel > 0)
		{
			const FLOAT LowerBound = Constraints(Channel - 1);
			const FLOAT Ratio = (Speed - LowerBound) / (Constraints(Channel) - LowerBound);
			if (Ratio <= BlendDownPerc)
			{
				--Channel;
			}
		}
		if (Channel != LastChannel)
		{
			SetActiveChild(Channel, Channel < LastChannel ? BlendDownTime : BlendUpTime);
			LastChannel = Channel;
		}
	}
	Super::TickAnim(DeltaSeconds);
}

FLOAT UAnimNodeBlendBySpeed::CalcSpeed()
{
	const AActor* Owner = SkelComponent ? SkelComponent->GetOwner() : NULL;
	if (!Owner)
	{
		return Speed;
	}
	return bUseAcceleration ? Owner->Acceleration.Size() : Owner->Velocity.Size();
}

FLOAT UAnimNodeBlendBySpeed::GetSliderPosition(INT, INT)
{
	// The retail editor reports the ratio in this direction.
	return (Constraints.Last() * 1.1f) / Speed;
}

void UAnimNodeBlendBySpeed::HandleSliderMove(INT, INT, FLOAT NewSliderValue)
{
	Speed = (Constraints.Last() * NewSliderValue) * 1.1f;
}

FString UAnimNodeBlendBySpeed::GetSliderDrawValue(INT)
{
	return FString::Printf(TEXT("%3.2f"), Speed);
}
#endif

#if UE3_RETAIL_TD
namespace UE3::RetailEngine
{
UClass* StaticClassAnimNodeBlendBySpeed() { return UAnimNodeBlendBySpeed::StaticClass(); }
}
#endif
