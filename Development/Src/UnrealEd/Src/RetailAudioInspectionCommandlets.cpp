#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "EngineAudioDeviceClassesProfile.h"
#include "EngineSoundClasses.h"

namespace UE3::RetailEditor
{
BEGIN_COMMANDLET(SoundGroupInfo,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(LocSoundInfo,Editor)
END_COMMANDLET

static_assert(sizeof(USoundGroupInfoCommandlet) == 0x7c);
static_assert(sizeof(ULocSoundInfoCommandlet) == 0x7c);

namespace
{
const TCHAR ContentPrefix[] = TEXT("..\\UTGame\\Content\\");
const TCHAR SoundsPrefix[] = TEXT("..\\UTGame\\Content\\Sounds\\");
const TCHAR BaseLocalizedSoundsPrefix[] = TEXT("..\\UTGame\\Content\\Sounds\\INT\\");

UBOOL IsGeneratedAmbientCue(const FString& FullName)
{
	return FullName.InStr(TEXT("AmbientSoundSimple_")) != INDEX_NONE
		|| FullName.InStr(TEXT("AmbientSoundNonLoop_")) != INDEX_NONE
		|| FullName.InStr(TEXT("AmbientSoundSimpleToggleable_")) != INDEX_NONE;
}

void ReportSoundItems(const TCHAR* Caption, const TArray<FString>& Items)
{
	warnf(NAME_Log, TEXT("%d %s"), Items.Num(), Caption);
	for (INT Index = 0; Index < Items.Num(); ++Index)
	{
		warnf(NAME_Log, TEXT(" ... %s"), *Items(Index));
	}
}

void FindWaveNames(UPackage* Base, UPackage* Localized, TArray<FString>& BaseNames, TArray<FString>& LocalizedNames)
{
	for (TObjectIterator<USoundNodeWave> It; It; ++It)
	{
		if (It->IsIn(Base))
		{
			BaseNames.AddItem(It->GetName());
		}
		if (It->IsIn(Localized))
		{
			LocalizedNames.AddItem(It->GetName());
		}
	}
	for (INT Index = BaseNames.Num() - 1; Index >= 0; --Index)
	{
		const INT Match = LocalizedNames.FindItemIndex(BaseNames(Index));
		if (Match != INDEX_NONE)
		{
			LocalizedNames.Remove(Match);
			BaseNames.Remove(Index);
		}
	}
}
}

INT USoundGroupInfoCommandlet::Main(const FString&)
{
	const TArray<FString> Files = GPackageFileCache->GetPackageFileList();
	if (!Files.Num())
	{
		return 1;
	}

	TArray<FName> Groups;
	TArray<INT> Counts;
	TArray<FString> Ungrouped, MisplacedAmbient, MisplacedCues, MisplacedWaves;
	const FName Ambient(TEXT("Ambient"));
	for (INT Index = 0; Index < Files.Num(); ++Index)
	{
		const FString& Filename = Files(Index);
		if (Filename.StartsWith(ContentPrefix))
		{
			UPackage* Package = UObject::LoadPackage(NULL, *Filename, LOAD_None);
			if (Package)
			{
				if (Filename.StartsWith(SoundsPrefix))
				{
					for (TObjectIterator<USoundCue> It; It; ++It)
					{
						const FName Group = It->GetSoundGroupName();
						const INT GroupIndex = Groups.FindItemIndex(Group);
						if (GroupIndex == INDEX_NONE)
						{
							Groups.AddItem(Group);
							Counts.AddItem(0);
						}
						else
						{
							++Counts(GroupIndex);
						}

						if (Group == NAME_None)
						{
							Ungrouped.AddUniqueItem(It->GetFullName());
						}
						else if (Group == Ambient)
						{
							const FString PackageName = It->GetOutermost()->GetName();
							if (PackageName.InStr(TEXT("A_Ambient_Loops")) == INDEX_NONE &&
								PackageName.InStr(TEXT("A_Ambient_NonLoops")) == INDEX_NONE)
							{
								MisplacedAmbient.AddUniqueItem(It->GetFullName());
							}
						}
					}
				}
				else
				{
					for (TObjectIterator<USoundCue> It; It; ++It)
					{
						if (It->IsIn(Package))
						{
							const FString Name = It->GetFullName();
							if (!IsGeneratedAmbientCue(Name))
							{
								MisplacedCues.AddUniqueItem(Name);
							}
						}
					}
					for (TObjectIterator<USoundNodeWave> It; It; ++It)
					{
						if (It->IsIn(Package))
						{
							MisplacedWaves.AddUniqueItem(It->GetFullName());
						}
					}
				}
			}
		}
		if ((Index & 15) == 0)
		{
			UObject::CollectGarbage(RF_Native);
		}
	}

	warnf(NAME_Log, TEXT("%d sound groups found"), Groups.Num());
	for (INT Index = 0; Index < Groups.Num(); ++Index)
	{
		warnf(NAME_Log, TEXT(" ... %4d : %s"), Counts(Index), *Groups(Index).ToString());
	}
	ReportSoundItems(TEXT("misplaced sound cues"), MisplacedCues);
	ReportSoundItems(TEXT("misplaced wave nodes"), MisplacedWaves);
	ReportSoundItems(TEXT("misplaced ambient cues"), MisplacedAmbient);
	ReportSoundItems(TEXT("ungrouped sound cues"), Ungrouped);
	return 0;
}

INT ULocSoundInfoCommandlet::Main(const FString&)
{
	const TArray<FString> Files = GPackageFileCache->GetPackageFileList();
	if (!Files.Num())
	{
		return 1;
	}
	TArray<FString> BasePackages;
	for (INT Index = 0; Index < Files.Num(); ++Index)
	{
		if (Files(Index).StartsWith(BaseLocalizedSoundsPrefix))
		{
			BasePackages.AddItem(Files(Index));
		}
	}

	const TCHAR* Languages[] = { TEXT("DEU"), TEXT("FRA"), TEXT("ESN"), TEXT("ITA") };
	INT TotalMissing = 0;
	for (const TCHAR* Language : Languages)
	{
		const FString Folder = FString::Printf(TEXT("\\%s\\"), Language);
		const FString Suffix = FString::Printf(TEXT("_%s.upk"), Language);
		INT Missing = 0;

		for (INT Index = 0; Index < BasePackages.Num(); ++Index)
		{
			const FString& BaseFile = BasePackages(Index);
			FString LocalizedFile = BaseFile.Replace(TEXT("\\INT\\"), *Folder);
			LocalizedFile.ReplaceInline(TEXT(".upk"), *Suffix);
			if (!Files.ContainsItem(LocalizedFile))
			{
				warnf(NAME_Log, TEXT("Missing loc package: %s"), *LocalizedFile);
				continue;
			}

			UPackage* Base = UObject::LoadPackage(NULL, *BaseFile, LOAD_None);
			UPackage* Localized = UObject::LoadPackage(NULL, *LocalizedFile, LOAD_None);
			if (!Base || !Localized)
			{
				warnf(NAME_Error, TEXT("Could not compare %s and %s"), *BaseFile, *LocalizedFile);
				continue;
			}

			TArray<FString> BaseNames, LocalizedNames;
			FindWaveNames(Base, Localized, BaseNames, LocalizedNames);
			warnf(NAME_Log, TEXT("Objects only in package '%s' (%d) ... Missing in %s"),
				*Base->GetFullName(), BaseNames.Num(), Language);
			for (INT Item = 0; Item < BaseNames.Num(); ++Item)
			{
				warnf(NAME_Log, TEXT(" ... %s"), *BaseNames(Item));
			}
			warnf(NAME_Log, TEXT("Objects only in package '%s' (%d) ... Should be deleted?"),
				*Localized->GetFullName(), LocalizedNames.Num());
			for (INT Item = 0; Item < LocalizedNames.Num(); ++Item)
			{
				warnf(NAME_Log, TEXT(" ...... %s"), *LocalizedNames(Item));
			}
			Missing += BaseNames.Num();
		}

		warnf(NAME_Log, TEXT("Missing %d localized sounds for %s."), Missing, Language);
		TotalMissing += Missing;
		UObject::CollectGarbage(RF_Native);
	}

	warnf(NAME_Log, TEXT("Missing a total number of %d localized sounds."), TotalMissing);
	return 0;
}

IMPLEMENT_CLASS(USoundGroupInfoCommandlet);
IMPLEMENT_CLASS(ULocSoundInfoCommandlet);

UClass* StaticClassSoundGroupInfoCommandlet() { return USoundGroupInfoCommandlet::StaticClass(); }
UClass* StaticClassLocSoundInfoCommandlet() { return ULocSoundInfoCommandlet::StaticClass(); }
}
#endif
