#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"

#if UE3_RETAIL_NATIVE_LOOKUP

IMPLEMENT_CLASS(USeqAct_Timer);
IMPLEMENT_CLASS(USeqAct_Delay);
IMPLEMENT_CLASS(USeqAct_Gate);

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

namespace UE3::RetailEngine
{
UClass* StaticClassSeqAct_Timer() { return USeqAct_Timer::StaticClass(); }
UClass* StaticClassSeqAct_Delay() { return USeqAct_Delay::StaticClass(); }
UClass* StaticClassSeqAct_Gate() { return USeqAct_Gate::StaticClass(); }
}

#endif
