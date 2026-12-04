#include "EnginePrivate.h"
#include "EngineAudioDeviceClassesProfile.h"
#include "UnAudioMixGroups.h"

#if UE3_RETAIL_TD

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(FAudioMixGroupManager) == 0x10);
static_assert(sizeof(FMixGroupInfo) == 0x18);
static_assert(offsetof(UAudioDevice, MixGroups) == 0x134);
static_assert(offsetof(UAudioDevice, MixGroupManager) == 0x160);
#endif

namespace
{
void MoveMixGroupValue(FLOAT& Current, FLOAT Target, FLOAT& Rate, FLOAT DeltaTime)
{
	if (Target != Current)
	{
		Current += Rate * DeltaTime;
		if ((Rate <= 0.0f && Current < Target) || (Rate >= 0.0f && Current > Target))
		{
			Current = Target;
			Rate = 0.0f;
		}
	}
}

void SetMixGroupTarget(FLOAT& Current, FLOAT& Target, FLOAT& Rate, FLOAT Value, FLOAT FadeTime)
{
	Target = Value;
	if (FadeTime > 0.0f && Current != Target)
	{
		Rate = (Target - Current) / FadeTime;
	}
	else
	{
		Current = Target;
		Rate = 0.0f;
	}
}
}

FAudioMixGroupManager::FMixGroup::FMixGroup(const FMixGroupInfo& Info)
	: GroupName(Info.GroupName)
	, bSloMo(Info.SloMo)
	, Volume(Info.Volume)
	, VolumeDuck(1.0f)
	, Pitch(Info.Pitch)
	, PitchSloMo(1.0f)
	, LowPass(Info.LowPass)
	, LowPassDuck(1.0f)
	, bDucking(FALSE)
	, DuckTimeRemaining(0.0f)
	, DuckLevel(1.0f)
	, TargetVolume(Info.Volume)
	, TargetPitch(Info.Pitch)
	, TargetLowPass(Info.LowPass)
	, VolumeRate(0.0f)
	, PitchRate(0.0f)
	, LowPassRate(0.0f)
{}

void FAudioMixGroupManager::FMixGroup::CancelDuck()
{
	bDucking = FALSE;
	DuckTimeRemaining = 0.0f;
	DuckLevel = 1.0f;
}

void FAudioMixGroupManager::FMixGroup::Update(FLOAT DeltaTime, FLOAT TimeDilation)
{
	MoveMixGroupValue(Volume, TargetVolume, VolumeRate, DeltaTime);
	MoveMixGroupValue(Pitch, TargetPitch, PitchRate, DeltaTime);
	MoveMixGroupValue(LowPass, TargetLowPass, LowPassRate, DeltaTime);

	const FLOAT DuckRecoveryTime = 1.0f;
	if (bDucking)
	{
		DuckTimeRemaining -= DeltaTime;
		if (DuckTimeRemaining <= 0.0f)
		{
			CancelDuck();
		}
		else if (DuckTimeRemaining < DuckRecoveryTime)
		{
			DuckLevel += (1.0f - DuckLevel) / DuckTimeRemaining * DeltaTime;
		}
	}

	VolumeDuck = LowPassDuck = bDucking ? DuckLevel : 1.0f;
	PitchSloMo = bSloMo ? TimeDilation : 1.0f;
}

UBOOL FAudioMixGroupManager::Init(const TArray<FMixGroupInfo>& MixGroups)
{
	UBOOL bUniqueNames = TRUE;
	for (INT GroupIndex = 0; GroupIndex < MixGroups.Num(); ++GroupIndex)
	{
		const FMixGroupInfo& Info = MixGroups(GroupIndex);
		if (FindGroup(Info.GroupName) == INDEX_NONE)
		{
			Groups.AddItem(FMixGroup(Info));
		}
		else
		{
			bUniqueNames = FALSE;
		}
	}
	return bUniqueNames && Groups.Num() > 0;
}

void FAudioMixGroupManager::Update(FLOAT RealDeltaTime)
{
	const FLOAT TimeDilation = GWorld->GetWorldInfo()->TimeDilation;
	const FLOAT DeltaTime = RealDeltaTime * TimeDilation;
	for (INT GroupIndex = 0; GroupIndex < Groups.Num(); ++GroupIndex)
	{
		Groups(GroupIndex).Update(DeltaTime, TimeDilation);
	}
}

INT FAudioMixGroupManager::FindGroup(FName GroupName) const
{
	for (INT GroupIndex = 0; GroupIndex < Groups.Num(); ++GroupIndex)
	{
		if (Groups(GroupIndex).GroupName == GroupName)
		{
			return GroupIndex;
		}
	}
	return INDEX_NONE;
}

void FAudioMixGroupManager::SetVolume(INT GroupIndex, FLOAT Volume, FLOAT FadeTime, UBOOL bCancelDuck)
{
	FMixGroup& Group = Groups(GroupIndex);
	if (bCancelDuck)
	{
		Group.CancelDuck();
	}
	SetMixGroupTarget(Group.Volume, Group.TargetVolume, Group.VolumeRate, Volume, FadeTime);
}

FLOAT FAudioMixGroupManager::GetVolume(INT GroupIndex) const
{
	const FMixGroup& Group = Groups(GroupIndex);
	return Group.Volume * Group.VolumeDuck;
}

void FAudioMixGroupManager::SetPitch(INT GroupIndex, FLOAT Pitch, FLOAT FadeTime, UBOOL)
{
	FMixGroup& Group = Groups(GroupIndex);
	SetMixGroupTarget(Group.Pitch, Group.TargetPitch, Group.PitchRate, Pitch, FadeTime);
}

FLOAT FAudioMixGroupManager::GetPitch(INT GroupIndex) const
{
	const FMixGroup& Group = Groups(GroupIndex);
	return Group.Pitch * Group.PitchSloMo;
}

void FAudioMixGroupManager::SetLowPass(INT GroupIndex, FLOAT LowPass, FLOAT FadeTime, UBOOL bCancelDuck)
{
	FMixGroup& Group = Groups(GroupIndex);
	if (bCancelDuck)
	{
		Group.CancelDuck();
	}
	SetMixGroupTarget(Group.LowPass, Group.TargetLowPass, Group.LowPassRate, LowPass, FadeTime);
}

FLOAT FAudioMixGroupManager::GetLowPass(INT GroupIndex) const
{
	const FMixGroup& Group = Groups(GroupIndex);
	return Group.LowPass * Group.LowPassDuck;
}

void FAudioMixGroupManager::DuckGroup(INT GroupIndex, FLOAT Level, FLOAT Duration, UBOOL)
{
	FMixGroup& Group = Groups(GroupIndex);
	if (!Group.bDucking || Level < Group.DuckLevel)
	{
		Group.bDucking = TRUE;
		Group.DuckLevel = Level;
		Group.DuckTimeRemaining = Duration;
	}
}

void FAudioMixGroupManager::DuckSelected(const TArray<INT>& GroupIndices, FLOAT Level, FLOAT Duration, UBOOL bDebug)
{
	DuckMatchingGroups(GroupIndices, Level, Duration, bDebug, TRUE);
}

void FAudioMixGroupManager::DuckUnselected(const TArray<INT>& GroupIndices, FLOAT Level, FLOAT Duration, UBOOL bDebug)
{
	DuckMatchingGroups(GroupIndices, Level, Duration, bDebug, FALSE);
}

void FAudioMixGroupManager::DuckMatchingGroups(const TArray<INT>& GroupIndices, FLOAT Level, FLOAT Duration, UBOOL bDebug, UBOOL bSelected)
{
	for (INT GroupIndex = 0; GroupIndex < Groups.Num(); ++GroupIndex)
	{
		if (GroupIndices.ContainsItem(GroupIndex) == bSelected)
		{
			DuckGroup(GroupIndex, Level, Duration, bDebug);
		}
	}
}

#endif
