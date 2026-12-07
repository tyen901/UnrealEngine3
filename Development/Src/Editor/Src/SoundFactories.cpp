/*=============================================================================
	SoundFactories.cpp: Native Editor wave and text-to-speech asset factories.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineSoundClasses.h"
#include "UnAudio.h"
#include "SoundWaveFile.h"

namespace
{
INT FindSurroundSpeaker(const FString& Name)
{
	const FString Suffix = Name.Right(3);
	for (INT Index = 0; Index < SPEAKER_Count; ++Index)
	{
		if (appStricmp(*Suffix, SurroundSpeakerSuffixes[Index]) == 0)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

void ResetCompressedWaveData(USoundNodeWave& Sound)
{
	Sound.CompressedPCData.RemoveBulkData();
	Sound.CompressedXbox360Data.RemoveBulkData();
	Sound.CompressedPS3Data.RemoveBulkData();
}

UBOOL ReadImportWaveInfo(const BYTE* Buffer, INT Size, FWaveModInfo& Wave,
	TArray<BYTE>& WaveBytes, UBOOL bSurround, const FName& Name, FFeedbackContext& Warn)
{
	WaveBytes.Add(Size);
	if (Size)
	{
		appMemcpy(WaveBytes.GetData(), Buffer, Size);
	}
	if (!Wave.ReadWaveInfo(WaveBytes.GetTypedData(), Size))
	{
		Warn.Logf(NAME_Error, bSurround ? TEXT("Bad wave file header '%s'") : TEXT("Bad wave file '%s'"), *Name.ToString());
		return FALSE;
	}
	if (*Wave.pBitsPerSample != 16)
	{
		Warn.Logf(NAME_Error, TEXT("Currently, only 16 bit WAV files are supported."));
		return FALSE;
	}

	const WORD Channels = *Wave.pChannels;
	if (bSurround ? Channels != 1 : Channels != 1 && Channels != 2)
	{
		Warn.Logf(NAME_Error, bSurround
			? TEXT("Currently, only mono WAV files can be imported as channels of surround audio.")
			: TEXT("Currently, only mono or stereo WAV files are supported."));
		return FALSE;
	}
	return TRUE;
}

FLOAT GetWaveDuration(const FWaveModInfo& Wave)
{
	const FLOAT BitsPerSecond = static_cast<FLOAT>(*Wave.pSamplesPerSec) * *Wave.pChannels * *Wave.pBitsPerSample;
	return BitsPerSecond != 0.f ? *Wave.pWaveDataSize * 8.f / BitsPerSecond : 0.f;
}

void CreateSoundCue(USoundNodeWave* Wave, UObject* Parent, EObjectFlags Flags, UBOOL bAttenuation, FLOAT Volume)
{
	const FString CueName = FString::Printf(TEXT("%sCue"), *Wave->GetName());
	USoundCue* Cue = ConstructObject<USoundCue>(USoundCue::StaticClass(), Parent, *CueName, Flags);
	FSoundNodeEditorData WaveEditorData(EC_EventParm);
	WaveEditorData.NodePosX = 200;
	Cue->EditorData.Set(Wave, WaveEditorData);
	Cue->VolumeMultiplier = Volume;
	Cue->FirstNode = Wave;

	if (bAttenuation)
	{
		USoundNodeAttenuation* Attenuation = ConstructObject<USoundNodeAttenuation>(
			USoundNodeAttenuation::StaticClass(), Cue, NAME_None);
		if (Attenuation->GetMaxChildNodes() != 0 && Attenuation->ChildNodes.Num() == 0)
		{
			Attenuation->CreateStartingConnectors();
		}
		FSoundNodeEditorData AttenuationEditorData(EC_EventParm);
		AttenuationEditorData.NodePosX = 50;
		Cue->EditorData.Set(Attenuation, AttenuationEditorData);
		Attenuation->ChildNodes(0) = Wave;
		Cue->FirstNode = Attenuation;
	}
}

struct FExistingWaveSettings
{
	void Read(const USoundNodeWave& Sound)
	{
		CompressionQuality = Sound.CompressionQuality;
		bForceRealTimeDecompression = Sound.bForceRealTimeDecompression;
		bUseTTS = Sound.bUseTTS;
		bAlwaysLocalise = Sound.bAlwaysLocalise;
		bSuppressSubtitles = Sound.bSuppressSubtitles;
		bMature = Sound.bMature;
		bManualWordWrap = Sound.bManualWordWrap;
		TTSSpeaker = Sound.TTSSpeaker;
		SpokenText = Sound.SpokenText;
		Comment = Sound.Comment;
		Subtitles = Sound.Subtitles;
	}

	void Apply(USoundNodeWave& Sound) const
	{
		Sound.CompressionQuality = CompressionQuality;
		Sound.bForceRealTimeDecompression = bForceRealTimeDecompression;
		Sound.bUseTTS = bUseTTS;
		Sound.bAlwaysLocalise = bAlwaysLocalise;
		Sound.bSuppressSubtitles = bSuppressSubtitles;
		Sound.bMature = bMature;
		Sound.bManualWordWrap = bManualWordWrap;
		Sound.TTSSpeaker = TTSSpeaker;
		Sound.SpokenText = SpokenText;
		Sound.Comment = Comment;
		Sound.Subtitles.Append(Subtitles);
		Sound.PostEditChange();
	}

	INT CompressionQuality;
	UBOOL bForceRealTimeDecompression;
	UBOOL bUseTTS;
	UBOOL bAlwaysLocalise;
	UBOOL bSuppressSubtitles;
	UBOOL bMature;
	UBOOL bManualWordWrap;
	BYTE TTSSpeaker;
	FString SpokenText;
	FString Comment;
	TArray<FSubtitleCue> Subtitles;
};
}

class USoundFactory : public UFactory
{
	DECLARE_BASE_CLASS(USoundFactory, UFactory, 0, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(USoundFactory)
	DECLARE_INTRINSIC_CONSTRUCTOR(USoundFactory)
	enum { IsIntrinsic = 0 };

	USoundFactory();
	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateBinary(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd,
		FFeedbackContext* Warn) override;

	UBOOL bAutoCreateCue;
	UBOOL bIncludeAttenuationNode;
	FLOAT CueVolume;
};

class USoundSurroundFactory : public UFactory
{
	DECLARE_BASE_CLASS(USoundSurroundFactory, UFactory, 0, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(USoundSurroundFactory)
	DECLARE_INTRINSIC_CONSTRUCTOR(USoundSurroundFactory)
	enum { IsIntrinsic = 0 };

	USoundSurroundFactory();
	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UBOOL FactoryCanImport(const FFilename& Filename) override;
	UObject* FactoryCreateBinary(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd,
		FFeedbackContext* Warn) override;

	FLOAT CueVolume;
};

class USoundTTSFactory : public UFactory
{
	DECLARE_BASE_CLASS(USoundTTSFactory, UFactory, 0, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(USoundTTSFactory)
	DECLARE_INTRINSIC_CONSTRUCTOR(USoundTTSFactory)
	enum { IsIntrinsic = 0 };

	void StaticConstructor();
	void InitializeIntrinsicPropertyValues();
	UObject* FactoryCreateNew(UClass* Class, UObject* Parent, FName Name, EObjectFlags Flags,
		UObject* Context, FFeedbackContext* Warn) override;

	UBOOL bAutoCreateCue;
	UBOOL bIncludeAttenuationNode;
	UBOOL bUseTTS;
	FString SpokenText;
	FLOAT CueVolume;
};

USoundFactory::USoundFactory()
{
	bEditorImport = TRUE;
}

void USoundFactory::StaticConstructor()
{
	new(GetClass(), TEXT("bAutoCreateCue"), RF_Public) UBoolProperty(CPP_PROPERTY(bAutoCreateCue), TEXT(""), CPF_Edit);
	new(GetClass(), TEXT("bIncludeAttenuationNode"), RF_Public) UBoolProperty(CPP_PROPERTY(bIncludeAttenuationNode), TEXT(""), CPF_Edit);
	new(GetClass(), TEXT("CueVolume"), RF_Public) UFloatProperty(CPP_PROPERTY(CueVolume), TEXT(""), CPF_Edit);
	GetClass()->HideCategories.AddItem(NAME_Object);
}

void USoundFactory::InitializeIntrinsicPropertyValues()
{
	SupportedClass = USoundNodeWave::StaticClass();
	Formats.AddItem(TEXT("wav;Sound"));
	bCreateNew = FALSE;
	bAutoCreateCue = FALSE;
	bIncludeAttenuationNode = TRUE;
	CueVolume = 0.75f;
}

UObject* USoundFactory::FactoryCreateBinary(UClass*, UObject* InParent, FName Name, EObjectFlags Flags,
	UObject*, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn)
{
	if (appStricmp(Type, TEXT("WAV")) != 0)
	{
		Warn->Logf(NAME_Error, TEXT("Unrecognized sound format '%s' in %s"), Type, *Name.ToString());
		return NULL;
	}

	FExistingWaveSettings Previous;
	UBOOL bPreserve = FALSE;
	if (USoundNodeWave* Existing = FindObject<USoundNodeWave>(InParent, *Name.ToString()))
	{
		if (OverwriteYesOrNoToAllState != ART_YesAll && OverwriteYesOrNoToAllState != ART_NoAll)
		{
			OverwriteYesOrNoToAllState = appMsgf(AMT_YesNoYesAllNoAllCancel,
				LocalizeSecure(LocalizeUnrealEd("ImportedSoundAlreadyExists_F"), *Name.ToString()));
		}
		switch (OverwriteYesOrNoToAllState)
		{
			case ART_No:
			case ART_NoAll:
				Previous.Read(*Existing);
				bPreserve = TRUE;
				break;
			case ART_Yes:
			case ART_YesAll:
				break;
			default:
				return NULL;
		}
	}

	const INT Size = static_cast<INT>(BufferEnd - Buffer);
	TArray<BYTE> WaveBytes;
	FWaveModInfo Wave;
	if (!ReadImportWaveInfo(Buffer, Size, Wave, WaveBytes, FALSE, Name, *Warn))
	{
		return NULL;
	}

	USoundNodeWave* Sound = new(InParent, Name, Flags) USoundNodeWave;
	ResetCompressedWaveData(*Sound);
	Sound->NumChannels = 0;
	Sound->RawData.Lock(LOCK_READ_WRITE);
	appMemcpy(Sound->RawData.Realloc(Size), Buffer, Size);
	Sound->RawData.Unlock();
	Sound->Duration = GetWaveDuration(Wave);

	if (bPreserve)
	{
		Previous.Apply(*Sound);
	}
	if (bAutoCreateCue)
	{
		CreateSoundCue(Sound, InParent, Flags, bIncludeAttenuationNode, CueVolume);
	}
	return Sound;
}

USoundSurroundFactory::USoundSurroundFactory()
{
	bEditorImport = TRUE;
}

void USoundSurroundFactory::StaticConstructor()
{
	new(GetClass(), TEXT("CueVolume"), RF_Public) UFloatProperty(CPP_PROPERTY(CueVolume), TEXT(""), CPF_Edit);
	GetClass()->HideCategories.AddItem(NAME_Object);
}

void USoundSurroundFactory::InitializeIntrinsicPropertyValues()
{
	SupportedClass = USoundNodeWave::StaticClass();
	Formats.AddItem(TEXT("WAV;Multichannel Sound"));
	bCreateNew = FALSE;
	CueVolume = 0.75f;
}

UBOOL USoundSurroundFactory::FactoryCanImport(const FFilename& Filename)
{
	return FindSurroundSpeaker(Filename.GetBaseFilename()) != INDEX_NONE;
}

UObject* USoundSurroundFactory::FactoryCreateBinary(UClass*, UObject* InParent, FName Name, EObjectFlags Flags,
	UObject*, const TCHAR* Type, const BYTE*& Buffer, const BYTE* BufferEnd, FFeedbackContext* Warn)
{
	if (appStricmp(Type, TEXT("WAV")) != 0)
	{
		Warn->Logf(NAME_Error, TEXT("Unrecognized sound extension '%s' in %s"), Type, *Name.ToString());
		return NULL;
	}

	const FString ChannelName = Name.GetNameString();
	const INT Speaker = FindSurroundSpeaker(ChannelName);
	if (Speaker == INDEX_NONE)
	{
		Warn->Logf(NAME_Error, TEXT("Failed to find speaker location; valid extensions are _fl, _fr, _fc, _lf, _sl, _sr, _bl, _br."));
		return NULL;
	}

	const INT Size = static_cast<INT>(BufferEnd - Buffer);
	TArray<BYTE> WaveBytes;
	FWaveModInfo Wave;
	if (!ReadImportWaveInfo(Buffer, Size, Wave, WaveBytes, TRUE, Name, *Warn))
	{
		return NULL;
	}

	const FName BaseName(*ChannelName.LeftChop(3));
	UObject* Existing = FindObject<UObject>(InParent, *BaseName.ToString());
	USoundNodeWave* Sound = Cast<USoundNodeWave>(Existing);
	if (Existing && !Sound)
	{
		Warn->Logf(NAME_Error, TEXT("Surround wave name already belongs to %s"), *Existing->GetFullName());
		return NULL;
	}
	if (!Sound)
	{
		Sound = new(InParent, BaseName, Flags) USoundNodeWave;
	}

	if (Sound->ChannelOffsets.Num() != SPEAKER_Count)
	{
		Sound->ChannelOffsets.Empty(SPEAKER_Count);
		Sound->ChannelOffsets.AddZeroed(SPEAKER_Count);
	}
	if (Sound->ChannelSizes.Num() != SPEAKER_Count)
	{
		Sound->ChannelSizes.Empty(SPEAKER_Count);
		Sound->ChannelSizes.AddZeroed(SPEAKER_Count);
	}

	const INT OldSize = Sound->RawData.GetBulkDataSize();
	INT CombinedSize = Size;
	for (INT Index = 0; Index < SPEAKER_Count; ++Index)
	{
		const INT Start = Sound->ChannelOffsets(Index);
		const INT Length = Sound->ChannelSizes(Index);
		if (Index == Speaker || Length == 0)
		{
			continue;
		}
		if (Length < 0 || Start < 0 || Start > OldSize - Length || Length > MAXINT - CombinedSize)
		{
			Warn->Logf(NAME_Error, TEXT("Invalid surround wave channel data in %s"), *BaseName.ToString());
			return NULL;
		}
		CombinedSize += Length;
	}

	TArray<BYTE> Combined;
	Combined.Add(CombinedSize);
	const BYTE* Previous = static_cast<const BYTE*>(Sound->RawData.Lock(LOCK_READ_WRITE));
	INT Offset = 0;
	for (INT Index = 0; Index < SPEAKER_Count; ++Index)
	{
		const INT Length = Sound->ChannelSizes(Index);
		if (Index != Speaker && Length > 0)
		{
			appMemcpy(Combined.GetTypedData() + Offset, Previous + Sound->ChannelOffsets(Index), Length);
			Sound->ChannelOffsets(Index) = Offset;
			Offset += Length;
		}
	}
	Sound->ChannelOffsets(Speaker) = Offset;
	Sound->ChannelSizes(Speaker) = Size;
	appMemcpy(Combined.GetTypedData() + Offset, Buffer, Size);
	appMemcpy(Sound->RawData.Realloc(CombinedSize), Combined.GetData(), CombinedSize);
	Sound->RawData.Unlock();
	ResetCompressedWaveData(*Sound);
	Sound->Duration = GetWaveDuration(Wave);
	return Sound;
}

void USoundTTSFactory::StaticConstructor()
{
	new(GetClass(), TEXT("bUseTTS"), RF_Public) UBoolProperty(CPP_PROPERTY(bUseTTS), TEXT(""), CPF_Edit);
	new(GetClass(), TEXT("SpokenText"), RF_Public) UStrProperty(CPP_PROPERTY(SpokenText), TEXT(""), CPF_Edit);
	new(GetClass(), TEXT("bAutoCreateCue"), RF_Public) UBoolProperty(CPP_PROPERTY(bAutoCreateCue), TEXT(""), CPF_Edit);
	new(GetClass(), TEXT("bIncludeAttenuationNode"), RF_Public) UBoolProperty(CPP_PROPERTY(bIncludeAttenuationNode), TEXT(""), CPF_Edit);
	new(GetClass(), TEXT("CueVolume"), RF_Public) UFloatProperty(CPP_PROPERTY(CueVolume), TEXT(""), CPF_Edit);
	GetClass()->HideCategories.AddItem(NAME_Object);
}

void USoundTTSFactory::InitializeIntrinsicPropertyValues()
{
	SupportedClass = USoundNodeWave::StaticClass();
	bCreateNew = TRUE;
	bEditAfterNew = FALSE;
	bAutoCreateCue = TRUE;
	bIncludeAttenuationNode = TRUE;
	bUseTTS = TRUE;
	CueVolume = 0.75f;
	Description = TEXT("SoundNodeWaveTTS");
}

UObject* USoundTTSFactory::FactoryCreateNew(UClass* Class, UObject* Parent, FName Name,
	EObjectFlags Flags, UObject*, FFeedbackContext*)
{
	USoundNodeWave* Sound = CastChecked<USoundNodeWave>(StaticConstructObject(Class, Parent, Name, Flags));
	Sound->bUseTTS = bUseTTS;
	Sound->SpokenText = SpokenText;
	if (bAutoCreateCue)
	{
		CreateSoundCue(Sound, Parent, Flags, bIncludeAttenuationNode, CueVolume);
	}
	return Sound;
}

IMPLEMENT_CLASS(USoundFactory);
IMPLEMENT_CLASS(USoundSurroundFactory);
IMPLEMENT_CLASS(USoundTTSFactory);

static_assert(sizeof(USoundFactory) == 0x7c);
static_assert(offsetof(USoundFactory, CueVolume) == 0x78);
static_assert(sizeof(USoundSurroundFactory) == 0x74);
static_assert(sizeof(USoundTTSFactory) == 0x8c);
static_assert(offsetof(USoundTTSFactory, SpokenText) == 0x7c);
static_assert(offsetof(USoundTTSFactory, CueVolume) == 0x88);

namespace UE3::RetailEditor
{
UClass* StaticClassSoundFactory() { return USoundFactory::StaticClass(); }
UClass* StaticClassSoundSurroundFactory() { return USoundSurroundFactory::StaticClass(); }
UClass* StaticClassSoundTTSFactory() { return USoundTTSFactory::StaticClass(); }
}
