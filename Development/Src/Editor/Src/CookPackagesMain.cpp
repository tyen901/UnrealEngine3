/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineSoundClasses.h"
#include "../Inc/CookPackageInputs.h"
#include "../Inc/CookPackagesMain.h"
#include "../Inc/CookPackagesOptions.h"

namespace UE3::RetailEditor
{
namespace
{
class FMultiplayerSoundReferences : public FArchive
{
public:
	FMultiplayerSoundReferences(TArray<UObject*>& InReferences, const TArray<FString>& InAllowedPackages)
		: References(InReferences), AllowedPackages(InAllowedPackages)
	{
		ArIsObjectReferenceCollector = TRUE;
		ArIsPersistent = TRUE;
	}

	FArchive& operator<<(UObject*& Object) override
	{
		if (Object && (!AllowedPackages.Num() || AllowedPackages.ContainsItem(Object->GetOutermost()->GetName()))
			&& !References.ContainsItem(Object))
		{
			References.AddItem(Object);
			if (AllowedPackages.Num())
			{
				Object->Serialize(*this);
			}
		}
		return *this;
	}

private:
	TArray<UObject*>& References;
	const TArray<FString>& AllowedPackages;
};

void GetMultiplayerSoundObjects(const TArray<FString>& CueNames, TArray<FString>& ObjectNames)
{
	TArray<USoundCue*> Cues;
	for (INT CueIndex = 0; CueIndex < CueNames.Num(); ++CueIndex)
	{
		const TCHAR* Name = *CueNames(CueIndex);
		USoundCue* Cue = FindObject<USoundCue>(NULL, Name);
		if (!Cue)
		{
			Cue = LoadObject<USoundCue>(NULL, Name, NULL, LOAD_None, NULL);
		}
		if (Cue)
		{
			Cues.AddItem(Cue);
		}
	}

	TArray<FString> SoundPackages;
	const FConfigSection* Section = GConfig->GetSectionPrivate(TEXT("Cooker.MPSoundCuePackages"), FALSE, TRUE, GEditorIni);
	if (Section)
	{
		for (FConfigSectionMap::TConstIterator It(*Section); It; ++It)
		{
			FString Filename;
			if (GPackageFileCache->FindPackageFile(*It.Value(), NULL, Filename))
			{
				SoundPackages.AddUniqueItem(It.Value());
			}
		}
	}

	TArray<UObject*> References;
	FMultiplayerSoundReferences Collector(References, SoundPackages);
	for (INT CueIndex = 0; CueIndex < Cues.Num(); ++CueIndex)
	{
		Cues(CueIndex)->Serialize(Collector);
	}

	ObjectNames = CueNames;
	for (INT ObjectIndex = 0; ObjectIndex < References.Num(); ++ObjectIndex)
	{
		const UObject* Object = References(ObjectIndex);
		if (!Object->HasAnyFlags(RF_Transient) && !Object->IsIn(UObject::GetTransientPackage()))
		{
			ObjectNames.AddItem(Object->GetPathName());
		}
	}
}
}

FCookPackagesMain::FCookPackagesMain(const FCookPackagesOptions& Options, const FCookPackageSelection& Selection,
	const TCHAR* PlatformEngineConfigFilename, UPersistentCookerData& CookerData)
	: StartupPackage(NULL)
	, StartupReferencer(NULL)
	, bSerializeStartupPackagesFromMemory(FALSE)
	, bCookingPS3UserMod(FALSE)
	, FirstPackageToProcess(0)
{
	if (Options.bCookUserMod)
	{
		for (FObjectIterator It; It; ++It)
		{
			It->SetFlags(RF_MarkedByCooker);
		}
	}

	if (Options.bIniFilesOnly || Options.bMergeJobs)
	{
		return;
	}

	Plan = GeneratePackageList(Options, FCookPackageInputs(Options, PlatformEngineConfigFilename), Selection, CookerData);
	if (Selection.bCookSeparateSharedMPResources)
	{
		const FConfigSection* Section = GConfig->GetSectionPrivate(TEXT("Cooker.MPSoundCues"), FALSE, TRUE, GEditorIni);
		if (Section)
		{
			for (FConfigSectionMap::TConstIterator It(*Section); It; ++It)
			{
				MultiplayerSoundCues.AddUniqueItem(It.Value());
			}
		}
		if (MultiplayerSoundCues.Num())
		{
			GetMultiplayerSoundObjects(MultiplayerSoundCues, MultiplayerSoundObjects);
		}
	}

	GConfig->GetBool(TEXT("Engine.StartupPackages"), TEXT("bSerializeStartupPackagesFromMemory"),
		bSerializeStartupPackagesFromMemory, PlatformEngineConfigFilename);

	const FString StartupName = FString(TEXT("Startup_")) + UObject::GetLanguage();
	StartupPackage = UObject::CreatePackage(NULL, *StartupName);
	StartupPackage->AddToRoot();
	StartupPackage->MakeNewGuid();
	StartupReferencer = ConstructObject<UObjectReferencer>(UObjectReferencer::StaticClass(),
		StartupPackage, NAME_None, RF_Cooked);
	StartupReferencer->AddToRoot();

	GConfig->Parse1ToNSectionOfNames(TEXT("Engine.PackagesToForceCookPerMap"), TEXT("Map"), TEXT("Package"),
		PackagesToForceCookPerMap, PlatformEngineConfigFilename);

	bCookingPS3UserMod = Options.bCookUserMod && Options.Platform == PLATFORM_PS3;
	FirstPackageToProcess = Options.bSkipNotRequiredPackages ? Plan.FirstRequiredPackage : 0;
}
}
