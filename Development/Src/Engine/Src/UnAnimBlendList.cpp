#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "UnAnimTree.h"
#include "UnCoreNative.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
IMPLEMENT_CLASS(UAnimNodeBlendList);

static_assert(sizeof(UAnimNodeBlendList) == 0xe4);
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
#endif
