/*=============================================================================
	SoundExporters.cpp: Native Editor wave file exporters.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineSoundClasses.h"
#include "UnAudio.h"
#include "SoundWaveFile.h"

class USoundExporterWAV : public UExporter
{
	DECLARE_BASE_CLASS(USoundExporterWAV, UExporter, 0, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(USoundExporterWAV)
	DECLARE_INTRINSIC_CONSTRUCTOR(USoundExporterWAV)
	enum { IsIntrinsic = 0 };

	void InitializeIntrinsicPropertyValues();
	UBOOL ExportBinary(UObject* Object, const TCHAR* Type, FArchive& Ar,
		FFeedbackContext* Warn, INT FileIndex, DWORD PortFlags) override;
};

class USoundSurroundExporterWAV : public UExporter
{
	DECLARE_BASE_CLASS(USoundSurroundExporterWAV, UExporter, 0, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(USoundSurroundExporterWAV)
	DECLARE_INTRINSIC_CONSTRUCTOR(USoundSurroundExporterWAV)
	enum { IsIntrinsic = 0 };

	void InitializeIntrinsicPropertyValues();
	INT GetFileCount() const override;
	FString GetUniqueFilename(const TCHAR* Filename, INT FileIndex) override;
	UBOOL ExportBinary(UObject* Object, const TCHAR* Type, FArchive& Ar,
		FFeedbackContext* Warn, INT FileIndex, DWORD PortFlags) override;
};

void USoundExporterWAV::InitializeIntrinsicPropertyValues()
{
	SupportedClass = USoundNodeWave::StaticClass();
	bText = FALSE;
	FormatExtension.AddItem(TEXT("WAV"));
	FormatDescription.AddItem(TEXT("Sound"));
}

UBOOL USoundExporterWAV::ExportBinary(UObject* Object, const TCHAR*, FArchive& Ar,
	FFeedbackContext*, INT, DWORD)
{
	USoundNodeWave* Sound = CastChecked<USoundNodeWave>(Object);
	void* RawWave = Sound->RawData.Lock(LOCK_READ_ONLY);
	Ar.Serialize(RawWave, Sound->RawData.GetBulkDataSize());
	Sound->RawData.Unlock();
	return TRUE;
}

void USoundSurroundExporterWAV::InitializeIntrinsicPropertyValues()
{
	SupportedClass = USoundNodeWave::StaticClass();
	bText = FALSE;
	FormatExtension.AddItem(TEXT("WAV"));
	FormatDescription.AddItem(TEXT("Multichannel Sound"));
}

INT USoundSurroundExporterWAV::GetFileCount() const
{
	return SPEAKER_Count;
}

FString USoundSurroundExporterWAV::GetUniqueFilename(const TCHAR* Filename, INT FileIndex)
{
	check(FileIndex >= 0 && FileIndex < SPEAKER_Count);
	return FFilename(Filename).GetBaseFilename(FALSE) + SurroundSpeakerSuffixes[FileIndex] + TEXT(".WAV");
}

UBOOL USoundSurroundExporterWAV::ExportBinary(UObject* Object, const TCHAR*, FArchive& Ar,
	FFeedbackContext*, INT FileIndex, DWORD)
{
	USoundNodeWave* Sound = CastChecked<USoundNodeWave>(Object);
	if (!Sound->ChannelSizes.IsValidIndex(FileIndex) || !Sound->ChannelOffsets.IsValidIndex(FileIndex))
	{
		return FALSE;
	}

	const INT Offset = Sound->ChannelOffsets(FileIndex);
	const INT Size = Sound->ChannelSizes(FileIndex);
	if (Size <= 0 || Offset < 0 || Offset > Sound->RawData.GetBulkDataSize() - Size)
	{
		return FALSE;
	}

	BYTE* RawWave = static_cast<BYTE*>(Sound->RawData.Lock(LOCK_READ_ONLY));
	Ar.Serialize(RawWave + Offset, Size);
	Sound->RawData.Unlock();
	return TRUE;
}

IMPLEMENT_CLASS(USoundExporterWAV);
IMPLEMENT_CLASS(USoundSurroundExporterWAV);

static_assert(sizeof(USoundExporterWAV) == 0x70);
static_assert(sizeof(USoundSurroundExporterWAV) == 0x70);

namespace UE3::RetailEditor
{
UClass* StaticClassSoundExporterWAV() { return USoundExporterWAV::StaticClass(); }
UClass* StaticClassSoundSurroundExporterWAV() { return USoundSurroundExporterWAV::StaticClass(); }
}
