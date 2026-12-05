#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"
#include "UnLinkedObjDrawUtils.h"

#if UE3_RETAIL_NATIVE_LOOKUP

IMPLEMENT_CLASS(USeqCond_IsInCombat);
IMPLEMENT_CLASS(USeqCond_IsLoggedIn);

#include "UnSequenceGameplayConditions.inl"

IMPLEMENT_CLASS(USequenceCondition);
IMPLEMENT_CLASS(USeqCond_CompareBool);
IMPLEMENT_CLASS(USeqCond_CompareFloat);
IMPLEMENT_CLASS(USeqCond_CompareInt);
IMPLEMENT_CLASS(USeqCond_CompareObject);
IMPLEMENT_CLASS(USeqCond_GetServerType);
IMPLEMENT_CLASS(USeqCond_Increment);
IMPLEMENT_CLASS(USeqCond_IncrementFloat);
IMPLEMENT_CLASS(USeqCond_IsSameTeam);
IMPLEMENT_CLASS(USeqCond_SwitchBase);
IMPLEMENT_CLASS(USeqCond_SwitchClass);
IMPLEMENT_CLASS(USeqCond_SwitchName);
IMPLEMENT_CLASS(USeqCond_SwitchObject);

#include "UnSequenceSwitches.inl"

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USequenceCondition) == 0xc4);
static_assert(sizeof(USeqCond_CompareBool) == 0xc4);
static_assert(sizeof(USeqCond_CompareFloat) == 0xcc);
static_assert(sizeof(USeqCond_CompareInt) == 0xcc);
static_assert(sizeof(USeqCond_CompareObject) == 0xc4);
static_assert(sizeof(USeqCond_GetServerType) == 0xc4);
static_assert(sizeof(USeqCond_Increment) == 0xd0);
static_assert(sizeof(USeqCond_IncrementFloat) == 0xd0);
static_assert(sizeof(USeqCond_IsSameTeam) == 0xc4);
static_assert(sizeof(USeqCond_SwitchBase) == 0xc4);
static_assert(sizeof(USeqCond_SwitchClass) == 0xd0);
static_assert(sizeof(USeqCond_SwitchName) == 0xd0);
static_assert(sizeof(USeqCond_SwitchObject) == 0xd4);
static_assert(offsetof(USeqCond_SwitchClass, ClassArray) == 0xc4);
static_assert(offsetof(USeqCond_SwitchName, SupportedValues) == 0xc4);
static_assert(offsetof(USeqCond_SwitchObject, SupportedValues) == 0xc4);
static_assert(offsetof(USeqCond_SwitchObject, MetaClass) == 0xd0);
static_assert(sizeof(FSwitchClassInfo) == 0xc);
static_assert(sizeof(FSwitchNameCase) == 0xc);
static_assert(sizeof(FSwitchObjectCase) == 0x8);
static_assert(offsetof(USeqCond_CompareFloat, ValueA) == 0xc4);
static_assert(offsetof(USeqCond_CompareInt, ValueB) == 0xc8);
static_assert(offsetof(USeqCond_Increment, IncrementAmount) == 0xc4);
static_assert(offsetof(USeqCond_Increment, ValueA) == 0xc8);
static_assert(offsetof(USeqCond_IncrementFloat, ValueB) == 0xcc);
#endif

namespace
{
template <typename T>
void SetComparisonImpulses(TArray<FSeqOpOutputLink>& Links, T A, T B)
{
	// These numeric conditions set every matching impulse, not one exclusive branch.
	if (A <= B)
	{
		Links(0).bHasImpulse = TRUE;
	}
	if (A > B)
	{
		Links(1).bHasImpulse = TRUE;
	}
	if (A == B)
	{
		Links(2).bHasImpulse = TRUE;
	}
	if (A < B)
	{
		Links(3).bHasImpulse = TRUE;
	}
	if (A >= B)
	{
		Links(4).bHasImpulse = TRUE;
	}
}
}

void USeqCond_CompareBool::Activated()
{
	TArray<UBOOL*> Values;
	GetBoolVars(Values, TEXT("Bool"));
	UBOOL bAllTrue = TRUE;
	for (INT Index = 0; Index < Values.Num() && bAllTrue; ++Index)
	{
		bAllTrue = *Values(Index) != FALSE;
	}
	OutputLinks(bAllTrue ? 0 : 1).ActivateOutputLink();
}

void USeqCond_CompareFloat::Activated()
{
	SetComparisonImpulses(OutputLinks, ValueA, ValueB);
}

void USeqCond_CompareInt::Activated()
{
	SetComparisonImpulses(OutputLinks, ValueA, ValueB);
}

void USeqCond_CompareObject::Activated()
{
	TArray<UObject**> ValuesA;
	TArray<UObject**> ValuesB;
	GetObjectVars(ValuesA, TEXT("A"));
	GetObjectVars(ValuesB, TEXT("B"));
	UBOOL bEqual = TRUE;
	for (INT A = 0; A < ValuesA.Num() && bEqual; ++A)
	{
		UObject* ObjectA = *ValuesA(A);
		for (INT B = 0; B < ValuesB.Num() && bEqual; ++B)
		{
			UObject* ObjectB = *ValuesB(B);
			if (ObjectA != ObjectB)
			{
				if (const AController* Controller = Cast<AController>(ObjectA))
				{
					ObjectA = Controller->Pawn;
				}
				else if (const AController* Controller = Cast<AController>(ObjectB))
				{
					ObjectB = Controller->Pawn;
				}
			}
			bEqual = ObjectA == ObjectB;
		}
	}
	OutputLinks(bEqual ? 0 : 1).ActivateOutputLink();
}

void USeqCond_GetServerType::Activated()
{
	switch (GWorld->GetNetMode())
	{
	case NM_Standalone:
		OutputLinks(0).bHasImpulse = TRUE;
		break;
	case NM_DedicatedServer:
		OutputLinks(1).bHasImpulse = TRUE;
		break;
	case NM_ListenServer:
		OutputLinks(2).bHasImpulse = TRUE;
		break;
	default:
		break;
	}
}

void USeqCond_Increment::Activated()
{
	ValueA = static_cast<INT>(static_cast<DWORD>(ValueA) + static_cast<DWORD>(IncrementAmount));
	SetComparisonImpulses(OutputLinks, ValueA, ValueB);
}

void USeqCond_IncrementFloat::Activated()
{
	ValueA += IncrementAmount;
	SetComparisonImpulses(OutputLinks, ValueA, ValueB);
}

void USeqCond_IsSameTeam::Activated()
{
	TArray<UObject**> Players;
	GetObjectVars(Players, TEXT("Players"));
	UBOOL bSameTeam = TRUE;
	UBOOL bHaveTeam = FALSE;
	BYTE Team = 0;
	for (INT Index = 0; Index < Players.Num() && bSameTeam; ++Index)
	{
		if (AActor* Actor = Cast<AActor>(*Players(Index)))
		{
			const BYTE ActorTeam = Actor->GetTeamNum();
			if (!bHaveTeam)
			{
				bHaveTeam = TRUE;
				Team = ActorTeam;
			}
			else
			{
				bSameTeam = ActorTeam == Team;
			}
		}
	}
	OutputLinks(bSameTeam ? 0 : 1).bHasImpulse = TRUE;
}

UBOOL USeqCond_SwitchName::GetOutputLinksToActivate(TArray<INT>& OutLinks)
{
    TArray<FName*> Values;
    GetNameVars(Values, TEXT("Name Value"));

    UBOOL bMatched = FALSE;
    for (INT ValueIndex = 0; ValueIndex < Values.Num(); ++ValueIndex)
    {
        const FName* Value = Values(ValueIndex);
        if (!Value)
        {
            continue;
        }

        UBOOL bMatchedValue = FALSE;
        for (INT Index = 0; Index < SupportedValues.Num(); ++Index)
        {
            const FSwitchNameCase& Case = SupportedValues(Index);
            if (Case.NameValue == *Value)
            {
                OutLinks.AddUniqueItem(Index);
                bMatched = bMatchedValue = TRUE;
                if (!Case.bFallThru)
                {
                    break;
                }
            }
        }
        if (!bMatchedValue && SupportedValues.Num() > 0)
        {
            OutLinks.AddUniqueItem(SupportedValues.Num() - 1);
        }
    }
    return bMatched;
}

INT USeqCond_SwitchName::FindCaseValueIndex(INT OutputLinkIndex) const
{
    if (!OutputLinks.IsValidIndex(OutputLinkIndex))
    {
        return INDEX_NONE;
    }
    for (INT Index = SupportedValues.Num() - 1; Index >= 0; --Index)
    {
        if (OutputLinks(OutputLinkIndex).LinkDesc == SupportedValues(Index).NameValue.ToString())
        {
            return Index;
        }
    }
    return INDEX_NONE;
}

INT USeqCond_SwitchName::GetSupportedValueCount() const
{
    return SupportedValues.Num();
}

FString USeqCond_SwitchName::GetCaseValueString(INT ValueIndex) const
{
    return SupportedValues.IsValidIndex(ValueIndex)
        ? SupportedValues(ValueIndex).NameValue.ToString() : FString();
}

#if WITH_EDITOR
FColor USeqCond_SwitchBase::GetConnectionColor(INT ConnType, INT ConnIndex, INT MouseOverConnType, INT MouseOverConnIndex)
{
    if (ConnType == LOC_OUTPUT && (MouseOverConnType != LOC_OUTPUT || MouseOverConnIndex != ConnIndex)
        && !eventIsFallThruEnabled(ConnIndex))
    {
        return FColor(255, 0, 0);
    }
    return Super::GetConnectionColor(ConnType, ConnIndex, MouseOverConnType, MouseOverConnIndex);
}
#endif

namespace UE3::RetailEngine
{
UClass* StaticClassSequenceCondition() { return USequenceCondition::StaticClass(); }
UClass* StaticClassSeqCond_CompareBool() { return USeqCond_CompareBool::StaticClass(); }
UClass* StaticClassSeqCond_CompareFloat() { return USeqCond_CompareFloat::StaticClass(); }
UClass* StaticClassSeqCond_CompareInt() { return USeqCond_CompareInt::StaticClass(); }
UClass* StaticClassSeqCond_CompareObject() { return USeqCond_CompareObject::StaticClass(); }
UClass* StaticClassSeqCond_GetServerType() { return USeqCond_GetServerType::StaticClass(); }
UClass* StaticClassSeqCond_Increment() { return USeqCond_Increment::StaticClass(); }
UClass* StaticClassSeqCond_IncrementFloat() { return USeqCond_IncrementFloat::StaticClass(); }
UClass* StaticClassSeqCond_IsSameTeam() { return USeqCond_IsSameTeam::StaticClass(); }
UClass* StaticClassSeqCond_SwitchBase() { return USeqCond_SwitchBase::StaticClass(); }
UClass* StaticClassSeqCond_SwitchClass() { return USeqCond_SwitchClass::StaticClass(); }
UClass* StaticClassSeqCond_SwitchName() { return USeqCond_SwitchName::StaticClass(); }
UClass* StaticClassSeqCond_SwitchObject() { return USeqCond_SwitchObject::StaticClass(); }
}

#endif
