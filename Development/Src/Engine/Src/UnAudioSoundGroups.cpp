/*=============================================================================
	UnAudioSoundGroups.cpp: Retail sound-group hierarchy and mode transitions.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAudioDeviceClassesProfile.h"
#include "UnAudioEffect.h"

#if _WINDOWS
static_assert(offsetof(UAudioDevice, NameToSoundGroupIndexMap) == 0xbc);
static_assert(offsetof(UAudioDevice, SourceSoundGroups) == 0xf8);
static_assert(offsetof(UAudioDevice, CurrentSoundGroups) == 0x104);
static_assert(offsetof(UAudioDevice, DestinationSoundGroups) == 0x110);
static_assert(offsetof(UAudioDevice, SoundGroups) == 0x11c);
static_assert(offsetof(UAudioDevice, SoundGroupEffects) == 0x128);
static_assert(offsetof(UAudioDevice, MixGroups) == 0x134);
static_assert(offsetof(UAudioDevice, Effects) == 0x140);
static_assert(offsetof(UAudioDevice, CurrentMode) == 0x144);
static_assert(offsetof(UAudioDevice, SoundModeStartTime) == 0x148);
static_assert(offsetof(UAudioDevice, SoundModeEndTime) == 0x150);
static_assert(offsetof(UAudioDevice, bMute) == 0x164);
static_assert(offsetof(USoundCue, SoundGroup) == 0x3c);
static_assert(offsetof(USoundCue, FirstNode) == 0x44);
#endif

namespace
{
	const FName& MasterSoundGroup()
	{
		static const FName Name(TEXT("Master"));
		return Name;
	}
}

void UAudioDevice::InitSoundGroups()
{
	NameToSoundGroupIndexMap.Empty();
	for (INT Index = 0; Index < SoundGroups.Num(); ++Index)
	{
		NameToSoundGroupIndexMap.Set(SoundGroups(Index).GroupName, Index);
	}

	SourceSoundGroups = SoundGroups;
	CurrentSoundGroups = SoundGroups;
	ParseSoundGroups();
}

void UAudioDevice::RecurseIntoSoundGroups(FSoundGroup& Parent)
{
	for (INT Index = 0; Index < Parent.ChildGroupNames.Num(); ++Index)
	{
		FSoundGroup& Child = DestinationSoundGroups(NameToSoundGroupIndexMap.FindRef(Parent.ChildGroupNames(Index)));
		Child.Properties.Volume *= Parent.Properties.Volume;
		Child.Properties.LowPass *= Parent.Properties.LowPass;
		Child.Properties.bIsUISound |= Parent.Properties.bIsUISound;
		Child.Properties.bIsMusic |= Parent.Properties.bIsMusic;
		RecurseIntoSoundGroups(Child);
	}
}

void UAudioDevice::ParseSoundGroups()
{
	DestinationSoundGroups = SoundGroups;
	if (!DestinationSoundGroups.Num())
	{
		return;
	}

	RecurseIntoSoundGroups(DestinationSoundGroups(NameToSoundGroupIndexMap.FindRef(MasterSoundGroup())));
	if (CurrentMode != SOUNDMODE_NORMAL && SoundGroupEffects.IsValidIndex(CurrentMode))
	{
		const TArray<FSoundGroupAdjuster>& Adjusters = SoundGroupEffects(CurrentMode).GroupEffect;
		for (INT Index = 0; Index < Adjusters.Num(); ++Index)
		{
			const FSoundGroupAdjuster& Adjuster = Adjusters(Index);
			FSoundGroupProperties& Properties = DestinationSoundGroups(NameToSoundGroupIndexMap.FindRef(Adjuster.GroupName)).Properties;
			Properties.Volume *= Adjuster.VolumeAdjuster;
			Properties.Pitch *= Adjuster.PitchAdjuster;
			Properties.LowPass *= Adjuster.LowPassAdjuster;
		}
	}
}

void UAudioDevice::SetSoundMode(ESoundMode NewMode, FLOAT FadeTime)
{
	static UBOOL bDeferredEndCreditReset = FALSE;
	if (NewMode == SOUNDMODE_NORMAL && CurrentMode == SOUNDMODE_END_CREDIT && !bDeferredEndCreditReset)
	{
		bDeferredEndCreditReset = TRUE;
		return;
	}

	bDeferredEndCreditReset = FALSE;
	if (Effects)
	{
		Effects->SetModeSettings(NewMode, FadeTime);
	}

	if (CurrentMode != NewMode)
	{
		FadeSoundGroups(NewMode, FadeTime);
	}
}

void UAudioDevice::FadeSoundGroups(ESoundMode Mode, FLOAT FadeTime)
{
	SoundModeStartTime = appSeconds();
	SourceSoundGroups = CurrentSoundGroups;
	SoundModeEndTime = SoundModeStartTime + FadeTime;
	CurrentMode = Mode;
	ParseSoundGroups();
}

void UAudioDevice::UpdateSoundGroupState()
{
	const DOUBLE Duration = SoundModeEndTime - SoundModeStartTime;
	FLOAT Alpha = Duration > 0.0 ? static_cast<FLOAT>((appSeconds() - SoundModeStartTime) / Duration) : 1.0f;
	if (Alpha > 1.0f)
	{
		SoundModeEndTime = SoundModeStartTime - 1.0;
		Alpha = 1.0f;
	}

	for (INT Index = 0; Index < CurrentSoundGroups.Num(); ++Index)
	{
		FSoundGroupProperties& Current = CurrentSoundGroups(Index).Properties;
		const FSoundGroupProperties& Source = SourceSoundGroups(Index).Properties;
		const FSoundGroupProperties& Destination = DestinationSoundGroups(Index).Properties;
		if (Alpha < 0.0f)
		{
			Current = Source;
			continue;
		}

		const FLOAT InvAlpha = 1.0f - Alpha;
		Current.Volume = Source.Volume * InvAlpha + Destination.Volume * Alpha;
		Current.Pitch = Source.Pitch * InvAlpha + Destination.Pitch * Alpha;
		Current.LowPass = Source.LowPass * InvAlpha + Destination.LowPass * Alpha;
		Current.VoiceCenterChannelVolume = Source.VoiceCenterChannelVolume * InvAlpha + Destination.VoiceCenterChannelVolume * Alpha;
		Current.VoiceRadioVolume = Source.VoiceRadioVolume * InvAlpha + Destination.VoiceRadioVolume * Alpha;
	}
}

const FSoundGroupProperties* UAudioDevice::GetCurrentSoundGroup(FName SoundGroup) const
{
	return CurrentSoundGroups.Num()
		? &CurrentSoundGroups(NameToSoundGroupIndexMap.FindRef(SoundGroup)).Properties
		: NULL;
}

UBOOL UAudioDevice::IsSoundGroupDescendant(const FName& SoundGroup, const FName& ParentGroup) const
{
	// The retail StopSounds query follows each group's first child.
	FName GroupName = ParentGroup;
	for (;;)
	{
		const FSoundGroup* Group = NULL;
		for (INT Index = 0; Index < SoundGroups.Num(); ++Index)
		{
			if (SoundGroups(Index).GroupName == GroupName)
			{
				Group = &SoundGroups(Index);
				break;
			}
		}
		if (!Group || !Group->ChildGroupNames.Num())
		{
			break;
		}
		const FName ChildName = Group->ChildGroupNames(0);
		if (ChildName == SoundGroup)
		{
			return TRUE;
		}
		GroupName = ChildName;
	}
	return FALSE;
}

void UAudioDevice::SetClassVolume(FName GroupName, FLOAT Volume)
{
	if (SoundGroups.Num())
	{
		FSoundGroupProperties& Properties = SoundGroups(NameToSoundGroupIndexMap.FindRef(GroupName)).Properties;
		if (GroupName == MasterSoundGroup())
		{
			const FLOAT MinAudibleMasterVolume = 0.05f;
			bMute = Volume < MinAudibleMasterVolume;
			Volume = Max(Volume, MinAudibleMasterVolume);
		}
		Properties.Volume = Volume;
		ParseSoundGroups();
	}
}
