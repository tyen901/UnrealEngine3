#include "RetailEditorFrame.h"
#include "RetailGenericBrowserTypes.h"
#include "RetailAssetEditorLaunch.h"
#include "RetailSoundCueEditor.h"
#include "EngineAudioDeviceClassesProfile.h"
#include "EngineSoundClasses.h"
#include "UnAudioCompress.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

namespace
{
enum ESoundBrowserCommand
{
	Properties = 0x205c,
	EditCueNodes = 0x2066,
	PlaySound = 0x3938,
	StopSound = 0x3939,
	FirstSoundGroup = 0x393b,
	MaxSoundGroups = 100,
};

UAudioDevice* GetEditorAudioDevice()
{
	return GEditor->Client ? GEditor->Client->GetAudioDevice() : NULL;
}

void GetEditorSoundGroups(TArray<FName>& Names)
{
	if (UAudioDevice* AudioDevice = GetEditorAudioDevice())
	{
		for (INT Index = 0; Index < AudioDevice->SoundGroups.Num(); ++Index)
		{
			const FName Name = AudioDevice->SoundGroups(Index).GroupName;
			if (Name != NAME_None)
			{
				Names.AddUniqueItem(Name);
			}
		}
	}
}

wxMenu* CreateSoundMenu(UBOOL bIsCue)
{
	wxMenu* Menu = UE3::RetailUnrealEd::CreateAssetEditorMenu(
		*LocalizeUnrealEd(bIsCue ? TEXT("SoundCueEditor") : TEXT("SoundNodeWavePreview")));
	INT Position = 1;
	Menu->Insert(Position++, Properties, *LocalizeUnrealEd(TEXT("PropertiesE")));
	if (bIsCue)
	{
		Menu->Insert(Position++, EditCueNodes, *LocalizeUnrealEd(TEXT("EditNodesE")));
	}
	Menu->Insert(Position++, PlaySound, *LocalizeUnrealEd(TEXT("Play")));
	Menu->Insert(Position++, StopSound, *LocalizeUnrealEd(TEXT("Stop")));
	if (bIsCue)
	{
		TArray<FName> Names;
		GetEditorSoundGroups(Names);
		if (Names.Num())
		{
			wxMenu* GroupMenu = new wxMenu;
			const INT Count = Min<INT>(Names.Num(), MaxSoundGroups);
			for (INT Index = 0; Index < Count; ++Index)
			{
				GroupMenu->Append(FirstSoundGroup + Index, *Names(Index).ToString());
			}
			Menu->Insert(Position, wxID_ANY, *LocalizeUnrealEd(TEXT("SoundGroup")), GroupMenu);
		}
	}
	return Menu;
}
}

class UGenericBrowserType_Sounds : public UGenericBrowserType
{
	DECLARE_CLASS(UGenericBrowserType_Sounds,UGenericBrowserType,0,UnrealEd)

	void Init() override;
	UBOOL ShowObjectEditor(UObject* Object) override;
	void InvokeCustomCommand(INT Command, TArray<UObject*>& Objects) override;
	void DoubleClick(UObject* Object) override;

protected:
	void AddCueSupport();
	void AddWaveSupport();
};

class UGenericBrowserType_SoundCue : public UGenericBrowserType_Sounds
{
	DECLARE_CLASS(UGenericBrowserType_SoundCue,UGenericBrowserType_Sounds,0,UnrealEd)
	void Init() override { AddCueSupport(); }
};

class UGenericBrowserType_SoundWave : public UGenericBrowserType_Sounds
{
	DECLARE_CLASS(UGenericBrowserType_SoundWave,UGenericBrowserType_Sounds,0,UnrealEd)
	void Init() override { AddWaveSupport(); }
};

IMPLEMENT_CLASS(UGenericBrowserType_Sounds)
IMPLEMENT_CLASS(UGenericBrowserType_SoundCue)
IMPLEMENT_CLASS(UGenericBrowserType_SoundWave)
static_assert(sizeof(UGenericBrowserType_Sounds) == 0x58);
static_assert(sizeof(UGenericBrowserType_SoundCue) == 0x58);
static_assert(sizeof(UGenericBrowserType_SoundWave) == 0x58);

namespace UE3::RetailUnrealEd
{
UClass* StaticClassGenericBrowserType_Sounds() { return UGenericBrowserType_Sounds::StaticClass(); }
UClass* StaticClassGenericBrowserType_SoundCue() { return UGenericBrowserType_SoundCue::StaticClass(); }
UClass* StaticClassGenericBrowserType_SoundWave() { return UGenericBrowserType_SoundWave::StaticClass(); }

void StopEditorSound()
{
	if (UAudioComponent* Component = GEditor->PreviewAudioComponent)
	{
		Component->Stop();
		Component->SoundCue = NULL;
	}
	if (GEditor->PreviewSoundCue)
	{
		GEditor->PreviewSoundCue->FirstNode = NULL;
	}
}

UBOOL PlayEditorSound(USoundCue* Cue, USoundNode* Node, UBOOL bValidateData)
{
	if ((!Cue && !Node) || !GWorld || !GetEditorAudioDevice())
	{
		return FALSE;
	}

	StopEditorSound();
	if (!GEditor->PreviewSoundCue)
	{
		GEditor->PreviewSoundCue = ConstructObject<USoundCue>(USoundCue::StaticClass());
	}
	if (Node)
	{
		Cue = GEditor->PreviewSoundCue;
		Cue->FirstNode = Node;
	}
	if (bValidateData)
	{
		TArray<USoundNodeWave*> Waves;
		Cue->RecursiveFindNode(Cue->FirstNode, Waves);
		for (INT Index = 0; Index < Waves.Num(); ++Index)
		{
			USoundNodeWave* Wave = Waves(Index);
			if (!Wave->bUseTTS)
			{
				CookSoundNodeWave(Wave, UE3::PLATFORM_Windows);
			}
		}
	}

	if (!GEditor->PreviewAudioComponent)
	{
		GEditor->PreviewAudioComponent = UAudioDevice::CreateComponent(Cue, GWorld->Scene, NULL, FALSE);
	}
	if (UAudioComponent* Component = GEditor->PreviewAudioComponent)
	{
		Component->SoundCue = Cue;
		Component->bUseOwnerLocation = FALSE;
		Component->bAutoDestroy = FALSE;
		Component->Location = FVector(0.f, 0.f, 0.f);
		Component->bIsUISound = TRUE;
		Component->bAllowSpatialization = FALSE;
		Component->bNoReverb = TRUE;
		Component->Play();
		return TRUE;
	}
	return FALSE;
}
}

void UGenericBrowserType_Sounds::AddCueSupport()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(USoundCue::StaticClass(), FColor(0, 175, 255), this, 0, CreateSoundMenu(TRUE)));
}

void UGenericBrowserType_Sounds::AddWaveSupport()
{
	SupportInfo.AddItem(FGenericBrowserTypeInfo(USoundNodeWave::StaticClass(), FColor(0, 0, 255), this, 0, CreateSoundMenu(FALSE)));
}

void UGenericBrowserType_Sounds::Init()
{
	AddCueSupport();
	AddWaveSupport();
}

UBOOL UGenericBrowserType_Sounds::ShowObjectEditor(UObject* Object)
{
	if (USoundCue* Cue = Cast<USoundCue>(Object))
	{
		UE3::RetailUnrealEd::OpenSoundCueEditor(GApp->EditorFrame, Cue);
		return TRUE;
	}
	if (USoundNodeWave* Wave = Cast<USoundNodeWave>(Object))
	{
		UE3::RetailUnrealEd::OpenSoundWaveQualityPreview(GApp->EditorFrame, Wave);
		return TRUE;
	}
	return FALSE;
}

void UGenericBrowserType_Sounds::InvokeCustomCommand(INT Command, TArray<UObject*>& Objects)
{
	if (Command == StopSound)
	{
		UE3::RetailUnrealEd::StopEditorSound();
		return;
	}
	for (INT Index = 0; Index < Objects.Num(); ++Index)
	{
		UObject* Object = Objects(Index);
		USoundCue* Cue = Cast<USoundCue>(Object);
		if (Command == PlaySound)
		{
			if (Cue)
			{
				UE3::RetailUnrealEd::PlayEditorSound(Cue);
			}
			else if (USoundNodeWave* Wave = Cast<USoundNodeWave>(Object))
			{
				UE3::RetailUnrealEd::PlayEditorSound(NULL, Wave);
			}
		}
		else if (Cue && Command == EditCueNodes)
		{
			UE3::RetailUnrealEd::OpenSoundCueNodeProperties(GApp->EditorFrame, Cue);
		}
		else if (Cue && Command >= FirstSoundGroup && Command < FirstSoundGroup + MaxSoundGroups)
		{
			const INT GroupIndex = Command - FirstSoundGroup;
			TArray<FName> Names;
			GetEditorSoundGroups(Names);
			if (Names.IsValidIndex(GroupIndex))
			{
				Cue->Modify();
				Cue->GetSoundGroupName() = Names(GroupIndex);
				Cue->MarkPackageDirty();
				GCallbackEvent->Send(CALLBACK_RefreshEditor_AllBrowsers);
			}
		}
	}
}

void UGenericBrowserType_Sounds::DoubleClick(UObject* Object)
{
	if (USoundCue* Cue = Cast<USoundCue>(Object))
	{
		UE3::RetailUnrealEd::PlayEditorSound(Cue);
	}
	else if (USoundNodeWave* Wave = Cast<USoundNodeWave>(Object))
	{
		UE3::RetailUnrealEd::PlayEditorSound(NULL, Wave);
	}
	else
	{
		Super::DoubleClick(Object);
	}
}
