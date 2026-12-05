#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"

#if UE3_RETAIL_NATIVE_LOOKUP

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USeqAct_SetDOFParams) == 0x144);
static_assert(sizeof(USeqAct_SetMotionBlurParams) == 0xfc);
#endif

IMPLEMENT_CLASS(USeqAct_SetDOFParams);
IMPLEMENT_CLASS(USeqAct_SetMotionBlurParams);

void USeqAct_SetDOFParams::Activated()
{
	bAborted = FALSE;
	USequenceAction::Activated();
	bAborted = LatentActors.Num() == 0;
}

UBOOL USeqAct_SetDOFParams::UpdateOp(FLOAT)
{
	return FALSE;
}

void USeqAct_SetDOFParams::DeActivated()
{
	Super::DeActivated();
}

void USeqAct_SetMotionBlurParams::Activated()
{
}

UBOOL USeqAct_SetMotionBlurParams::UpdateOp(FLOAT)
{
	return FALSE;
}

void USeqAct_SetMotionBlurParams::DeActivated()
{
	Super::DeActivated();
}


IMPLEMENT_CLASS(USeqAct_Timer);
IMPLEMENT_CLASS(USeqAct_Delay);
IMPLEMENT_CLASS(USeqAct_Gate);
IMPLEMENT_CLASS(USeqAct_DelaySwitch);
IMPLEMENT_CLASS(USeqAct_RangeSwitch);

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(USeqAct_Timer) == 0xe4);
static_assert(offsetof(USeqAct_Timer, ActivationTime) == 0xdc);
static_assert(offsetof(USeqAct_Timer, Time) == 0xe0);
static_assert(sizeof(USeqAct_Delay) == 0x100);
static_assert(offsetof(USeqAct_Delay, DefaultDuration) == 0xf0);
static_assert(offsetof(USeqAct_Delay, Duration) == 0xf4);
static_assert(offsetof(USeqAct_Delay, LastUpdateTime) == 0xf8);
static_assert(offsetof(USeqAct_Delay, RemainingTime) == 0xfc);
static_assert(sizeof(USeqAct_Gate) == 0xe4);
static_assert(offsetof(USeqAct_Gate, AutoCloseCount) == 0xe0);
static_assert(sizeof(USeqAct_DelaySwitch) == 0xfc);
static_assert(offsetof(USeqAct_DelaySwitch, LinkCount) == 0xec);
static_assert(offsetof(USeqAct_DelaySwitch, CurrentIdx) == 0xf0);
static_assert(offsetof(USeqAct_DelaySwitch, SwitchDelay) == 0xf4);
static_assert(offsetof(USeqAct_DelaySwitch, NextLinkTime) == 0xf8);
static_assert(sizeof(USeqAct_RangeSwitch) == 0xe8);
static_assert(offsetof(USeqAct_RangeSwitch, Ranges) == 0xdc);
static_assert(sizeof(FSwitchRange) == 0x8);
#endif

void USeqAct_Timer::Activated()
{
	Time = 0.f;
	ActivationTime = GWorld != NULL ? GWorld->GetTimeSeconds() : 0.f;
}

UBOOL USeqAct_Timer::UpdateOp(FLOAT DeltaTime)
{
	if (InputLinks(1).bHasImpulse)
	{
		Time = GWorld != NULL ? GWorld->GetTimeSeconds() - ActivationTime : 0.f;
		return TRUE;
	}

	Time += DeltaTime;
	PopulateLinkedVariableValues();
	return FALSE;
}

void USeqAct_Delay::PostLoad()
{
	Super::PostLoad();

	USeqAct_Delay* Template = GetArchetype<USeqAct_Delay>();
	checkSlow(Template);
	if (DefaultDuration != Template->DefaultDuration && Duration == Template->Duration)
	{
		Duration = DefaultDuration;
	}
}

void USeqAct_Delay::Activated()
{
	RemainingTime = Duration;
	LastUpdateTime = GWorld->GetWorldInfo()->TimeSeconds;
}

UBOOL USeqAct_Delay::UpdateOp(FLOAT DeltaTime)
{
	if (InputLinks(0).bHasImpulse)
	{
		bDelayActive = TRUE;
	}
	else if (InputLinks(1).bHasImpulse)
	{
		bDelayActive = FALSE;
		return TRUE;
	}
	else if (InputLinks(2).bHasImpulse)
	{
		bDelayActive = FALSE;
	}

	// The clock comparison is against activation, not the previous update.
	if (bDelayActive && GWorld->GetWorldInfo()->TimeSeconds != LastUpdateTime)
	{
		RemainingTime -= DeltaTime;
		if (RemainingTime <= 0.f)
		{
			OutputLinks(0).ActivateOutputLink();
			return TRUE;
		}
	}

	return FALSE;
}

void USeqAct_Delay::DeActivated()
{
	// Completion fires in UpdateOp. Stop must not activate the inherited outputs.
}

void USeqAct_Gate::Activated()
{
	if (InputLinks(1).bHasImpulse)
	{
		bOpen = TRUE;
	}
	else if (InputLinks(2).bHasImpulse)
	{
		bOpen = FALSE;
	}
	else if (InputLinks(3).bHasImpulse)
	{
		bOpen = !bOpen;
	}

	if (bOpen && InputLinks(0).bHasImpulse)
	{
		OutputLinks(0).ActivateOutputLink();
		if (AutoCloseCount > 0 && ActivateCount >= AutoCloseCount)
		{
			bOpen = FALSE;
		}
	}
}

void USeqAct_DelaySwitch::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
    LinkCount = Max(LinkCount, 1);
    while (OutputLinks.Num() < LinkCount)
    {
        const INT Index = OutputLinks.AddZeroed();
        OutputLinks(Index).LinkDesc = FString::Printf(TEXT("Link %d"), Index + 1);
    }
    while (OutputLinks.Num() > LinkCount)
    {
        OutputLinks.Remove(OutputLinks.Num() - 1);
    }
    Super::PostEditChangeProperty(PropertyChangedEvent);
}

void USeqAct_DelaySwitch::Activated()
{
    CurrentIdx = 0;
    TArray<FLOAT*> Delays;
    GetFloatVars(Delays, TEXT("Delay"));
    SwitchDelay = 0.f;
    for (INT Index = 0; Index < Delays.Num(); ++Index)
    {
        SwitchDelay += *Delays(Index);
    }
    NextLinkTime = SwitchDelay;
}

UBOOL USeqAct_DelaySwitch::UpdateOp(FLOAT DeltaTime)
{
    if (NextLinkTime <= 0.f)
    {
        if (CurrentIdx < OutputLinks.Num() && OutputLinks(CurrentIdx).ActivateOutputLink())
        {
            TArray<INT*> ActiveLinks;
            GetIntVars(ActiveLinks, TEXT("Active Link"));
            for (INT Index = 0; Index < ActiveLinks.Num(); ++Index)
            {
                *ActiveLinks(Index) = CurrentIdx + 1;
            }
            ++CurrentIdx;
        }
        NextLinkTime = SwitchDelay;
    }
    else
    {
        NextLinkTime -= DeltaTime;
    }
    return CurrentIdx >= OutputLinks.Num();
}

void USeqAct_DelaySwitch::DeActivated()
{
    // UpdateOp emits individual outputs.
}

void USeqAct_RangeSwitch::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
    if (OutputLinks.Num() < Ranges.Num())
    {
        OutputLinks.AddZeroed(Ranges.Num() - OutputLinks.Num());
    }
    while (OutputLinks.Num() > Ranges.Num())
    {
        OutputLinks.Remove(OutputLinks.Num() - 1);
    }
    for (INT Index = 0; Index < Ranges.Num(); ++Index)
    {
        const FSwitchRange& Range = Ranges(Index);
        OutputLinks(Index).LinkDesc = FString::Printf(TEXT("%d - %d"), Range.Min, Range.Max);
    }
    Super::PostEditChangeProperty(PropertyChangedEvent);
}

void USeqAct_RangeSwitch::Activated()
{
    TArray<INT*> Values;
    GetIntVars(Values, TEXT("Index"));
    for (INT ValueIndex = 0; ValueIndex < Values.Num(); ++ValueIndex)
    {
        const INT Value = *Values(ValueIndex);
        for (INT Index = 0; Index < Ranges.Num(); ++Index)
        {
            const FSwitchRange& Range = Ranges(Index);
            if (Value >= Range.Min && Value <= Range.Max)
            {
                OutputLinks(Index).ActivateOutputLink();
            }
        }
    }
}

void USeqAct_RangeSwitch::DeActivated()
{
    // Activated emits matching outputs.
}

namespace UE3::RetailEngine
{
UClass* StaticClassSeqAct_Timer() { return USeqAct_Timer::StaticClass(); }
UClass* StaticClassSeqAct_Delay() { return USeqAct_Delay::StaticClass(); }
UClass* StaticClassSeqAct_Gate() { return USeqAct_Gate::StaticClass(); }
UClass* StaticClassSeqAct_DelaySwitch() { return USeqAct_DelaySwitch::StaticClass(); }
UClass* StaticClassSeqAct_RangeSwitch() { return USeqAct_RangeSwitch::StaticClass(); }
}

#endif
