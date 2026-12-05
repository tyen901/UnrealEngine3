#include "RetailEditorFrame.h"
#include "RetailSoundCueEditor.h"
#include "EngineSoundClasses.h"
#include "UnAudioCompress.h"

namespace
{
const INT QualityLevels[] = { 5, 10, 15, 20, 25, 30, 35, 40, 50, 60, 70 };

class WxRetailSoundWavePreview : public wxDialog, public FSerializableObject
{
public:
	WxRetailSoundWavePreview(wxWindow* Parent, USoundNodeWave* InWave)
		: wxDialog(Parent, wxID_ANY, *LocalizeUnrealEd(TEXT("SoundNodeWavePreview")), wxDefaultPosition)
		, Wave(InWave)
	{
		wxBoxSizer* Sizer = new wxBoxSizer(wxVERTICAL);
		Quality = new wxListBox(this, wxID_ANY, wxDefaultPosition, wxSize(220, 200), 0, NULL, wxLB_SINGLE);
		INT Selection = 0;
		for (INT Index = 0; Index < ARRAY_COUNT(QualityLevels); ++Index)
		{
			Quality->Append(*FString::Printf(TEXT("%d"), QualityLevels[Index]));
			if (Abs(QualityLevels[Index] - Wave->CompressionQuality) < Abs(QualityLevels[Selection] - Wave->CompressionQuality))
			{
				Selection = Index;
			}
		}
		Quality->SetSelection(Selection);
		wxButton* Preview = new wxButton(this, wxID_ANY, *LocalizeUnrealEd(TEXT("Play")));
		Result = new wxStaticText(this, wxID_ANY, wxEmptyString);
		Sizer->Add(Quality, 1, wxEXPAND | wxALL, 6);
		Sizer->Add(Preview, 0, wxALL, 6);
		Sizer->Add(Result, 0, wxEXPAND | wxALL, 6);
		Sizer->Add(CreateButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 6);
		SetSizerAndFit(Sizer);
		Connect(Preview->GetId(), wxEVT_COMMAND_BUTTON_CLICKED, wxCommandEventHandler(WxRetailSoundWavePreview::OnPreview));
		Connect(Quality->GetId(), wxEVT_COMMAND_LISTBOX_DOUBLECLICKED, wxCommandEventHandler(WxRetailSoundWavePreview::OnPreview));
	}

	~WxRetailSoundWavePreview() override
	{
		if (PreviewWave)
		{
			UE3::RetailUnrealEd::StopEditorSound();
		}
	}

	void Serialize(FArchive& Ar) override
	{
		Ar << Wave << PreviewWave;
	}

	INT GetQuality() const { return QualityLevels[Quality->GetSelection()]; }

	void OnPreview(wxCommandEvent&)
	{
		FSoundQualityInfo Info = {};
		Info.Quality = GetQuality();
		Info.bForceRealTimeDecompression = Wave->bForceRealTimeDecompression;
		appStrcpy(Info.Name, ARRAY_COUNT(Info.Name), *Wave->GetFullName());

		FWaveModInfo Header;
		const INT RawSize = Wave->RawData.GetBulkDataSize();
		BYTE* Raw = static_cast<BYTE*>(Wave->RawData.Lock(LOCK_READ_ONLY));
		if (!Raw || !Header.ReadWaveInfo(Raw, RawSize) || *Header.pBitsPerSample != 16 ||
			(*Header.pChannels != 1 && *Header.pChannels != 2) || !*Header.pSamplesPerSec || !Header.SampleDataSize)
		{
			Wave->RawData.Unlock();
			appMsgf(AMT_OK, TEXT("Sound quality preview requires mono or stereo 16-bit PCM source data."));
			return;
		}

		Info.NumChannels = *Header.pChannels;
		Info.SampleRate = *Header.pSamplesPerSec;
		Info.SampleDataSize = Header.SampleDataSize;
		Info.Duration = static_cast<FLOAT>(Info.SampleDataSize) / (sizeof(SWORD) * Info.NumChannels * Info.SampleRate);
		BYTE* PCM = static_cast<BYTE*>(appMalloc(Info.SampleDataSize));
		FPCSoundCooker Cooker;
		const INT CompressedSize = Cooker.Recompress(Header.SampleDataStart, PCM, &Info);
		Wave->RawData.Unlock();
		if (CompressedSize < 0)
		{
			appFree(PCM);
			return;
		}

		UE3::RetailUnrealEd::StopEditorSound();
		PreviewWave = ConstructObject<USoundNodeWave>(USoundNodeWave::StaticClass(), UObject::GetTransientPackage());
		PreviewWave->NumChannels = Info.NumChannels;
		PreviewWave->SampleRate = Info.SampleRate;
		PreviewWave->GetSampleDataSize() = Info.SampleDataSize;
		PreviewWave->Duration = Info.Duration;
		PreviewWave->Pitch = Wave->Pitch;
		PreviewWave->Volume = Wave->Volume;
		PreviewWave->DecompressionType = DTYPE_Setup;
		PreviewWave->RawPCMData = PCM;
		if (!UE3::RetailUnrealEd::PlayEditorSound(NULL, PreviewWave, FALSE))
		{
			PreviewWave->RawPCMData = NULL;
			appFree(PCM);
		}

		Result->SetLabel(*FString::Printf(TEXT("Vorbis: %.2f KiB (%.1f%% of PCM)"),
			CompressedSize / 1024.f, 100.f * CompressedSize / Info.SampleDataSize));
		Layout();
	}

private:
	USoundNodeWave* Wave;
	USoundNodeWave* PreviewWave = NULL;
	wxListBox* Quality;
	wxStaticText* Result;
};
}

void UE3::RetailUnrealEd::OpenSoundWaveQualityPreview(wxWindow* Parent, USoundNodeWave* Wave)
{
	if (Wave->bUseTTS || Wave->RawData.GetBulkDataSize() == 0)
	{
		appMsgf(AMT_OK, TEXT("This sound wave has no PCM source for compression preview."));
		return;
	}
	WxRetailSoundWavePreview Dialog(Parent, Wave);
	if (Dialog.ShowModal() == wxID_OK && Dialog.GetQuality() != Wave->CompressionQuality)
	{
		Wave->Modify();
		Wave->CompressionQuality = Dialog.GetQuality();
		FPropertyChangedEvent Change(FindField<UProperty>(Wave->GetClass(), TEXT("CompressionQuality")));
		Wave->PostEditChangeProperty(Change);
		Wave->MarkPackageDirty();
	}
}
