#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "../Inc/SavePackageHelper.h"
#include "../Inc/UnAudioCompress.h"
#include "EngineSoundClasses.h"
#include "ShaderCache.h"
#include "UnConsoleSupportContainer.h"

namespace UE3::RetailEditor
{
BEGIN_COMMANDLET(ResavePackages,Editor)
	UBOOL bRecookSounds;
	UBOOL bSubstitute;
	TArray<FString> SubstitutionSources;
	FString SubstitutionTarget;

	UBOOL UpdateObject(UObject& Object) const;
END_COMMANDLET
IMPLEMENT_CLASS(UResavePackagesCommandlet)
static_assert(sizeof(UResavePackagesCommandlet) == 0x9c);
static_assert(offsetof(UResavePackagesCommandlet, SubstitutionSources) == 0x84);

namespace
{
UBOOL CleanClasses(UPackage* Package)
{
	UBOOL bChanged = FALSE;
	for (TObjectIterator<UClass> It; It; ++It)
	{
		if (It->IsIn(Package))
		{
			It->SetFlags(RF_Transient);
			It->ClearFlags(RF_Standalone);
			bChanged = TRUE;
		}
	}
	return bChanged;
}

UBOOL InstanceMissingSubObjects(UPackage* Package)
{
	UBOOL bChanged = FALSE;
	for (FObjectIterator It; It; ++It)
	{
		UObject* Object = *It;
		if (!Object->IsIn(Package) || Object->IsTemplate())
		{
			continue;
		}
		for (TFieldIterator<UObjectProperty> Property(Object->GetClass()); Property; ++Property)
		{
			if (!(Property->PropertyFlags & CPF_NeedCtorLink))
			{
				continue;
			}
			for (INT Index = 0; Index < Property->ArrayDim; ++Index)
			{
				UObject*& Value = *reinterpret_cast<UObject**>(
					reinterpret_cast<BYTE*>(Object) + Property->Offset + Index * Property->ElementSize);
				if (Value && Value->IsTemplate())
				{
					UObject* Template = Value;
					Property->CopySingleValue(&Value, &Template, Object, Object);
					bChanged |= Value != Template;
				}
			}
		}
	}
	return bChanged;
}

UBOOL HasExportClass(ULinkerLoad& Linker, const FString& Class)
{
	const FName ClassName(*Class, FNAME_Find);
	for (INT Index = 0; Index < Linker.ExportMap.Num(); ++Index)
	{
		if (Linker.GetExportClassName(Index) == ClassName)
		{
			return TRUE;
		}
	}
	return FALSE;
}
}

UBOOL UResavePackagesCommandlet::UpdateObject(UObject& Object) const
{
	UBOOL bChanged = FALSE;
	if (USoundNodeWave* Wave = Cast<USoundNodeWave>(&Object))
	{
		if (bRecookSounds)
		{
			Wave->CompressedPCData.RemoveBulkData();
			Wave->CompressedXbox360Data.RemoveBulkData();
			Wave->CompressedPS3Data.RemoveBulkData();
			Wave->NumChannels = 0;
		}
		bChanged = CookSoundNodeWave(Wave);
	}

	if (bSubstitute)
	{
		bChanged = FALSE;
		for (TFieldIterator<UObjectProperty> Property(Object.GetClass()); Property; ++Property)
		{
			UObject*& Value = *reinterpret_cast<UObject**>(
				reinterpret_cast<BYTE*>(&Object) + Property->Offset);
			if (!Value || !SubstitutionSources.ContainsItem(Value->GetPathName()))
			{
				continue;
			}
			UObject* Replacement = LoadObject<UObject>(NULL, *SubstitutionTarget, NULL, LOAD_None, NULL);
			if (!Replacement || Replacement->GetClass() != Value->GetClass())
			{
				continue;
			}
			if (!Object.HasAnyFlags(RF_ClassDefaultObject))
			{
				Object.PreEditChange(*Property);
			}
			Value = Replacement;
			if (!Object.HasAnyFlags(RF_ClassDefaultObject))
			{
				FPropertyChangedEvent Event(*Property);
				Object.PostEditChangeProperty(Event);
			}
			bChanged = TRUE;
		}
	}
	return bChanged;
}

INT UResavePackagesCommandlet::Main(const FString& Params)
{
	const UBOOL bSkipFailures = ParseParam(*Params, TEXT("SKIPFAILS"));
	const UBOOL bVerify = ParseParam(*Params, TEXT("VERIFY"));
	const UBOOL bDirtyOnly = ParseParam(*Params, TEXT("OnlySaveDirtyPackages"));
	const UBOOL bAutoCheckOut = ParseParam(*Params, TEXT("AutoCheckOutPackages"));
	const UBOOL bSkipMaps = ParseParam(*Params, TEXT("SkipMaps"));
	bRecookSounds = ParseParam(*Params, TEXT("RecookSounds"));
	bSubstitute = FALSE;
	SubstitutionSources.Empty();
	SubstitutionTarget.Empty();
	FString Substitution;
	if (Parse(*Params, TEXT("Subst="), Substitution))
	{
		TArray<FString> Fields;
		Substitution.ParseIntoArray(&Fields, TEXT("/"), TRUE);
		if (Fields.Num() == 2)
		{
			Fields(0).ParseIntoArray(&SubstitutionSources, TEXT("!"), TRUE);
			SubstitutionTarget = Fields(1);
			bSubstitute = TRUE;
		}
	}
	INT MinVersion = INDEX_NONE;
	INT MaxVersion = INDEX_NONE;
	if (Parse(*Params, TEXT("-MINVER="), MinVersion) && MinVersion == 0)
	{
		MinVersion = GPackageFileVersion;
	}
	if (Parse(*Params, TEXT("-MAXVER="), MaxVersion))
	{
		if (MaxVersion == 0)
		{
			MaxVersion = GPackageFileVersion;
		}
	}
	else if (ParseParam(*Params, TEXT("CHECKVER")))
	{
		MaxVersion = GPackageFileVersion - 1;
	}
	FString FilterClass;
	Parse(*Params, TEXT("-RESAVECLASS="), FilterClass);
	FConsoleSupportContainer::GetConsoleSupportContainer()->LoadAllConsoleSupportModules();

	const TArray<FString> Filenames = GPackageFileCache->GetPackageFileList();
	INT Result = 0;
	for (INT PackageIndex = 0; PackageIndex < Filenames.Num(); ++PackageIndex)
	{
		const FFilename Filename(Filenames(PackageIndex));
		const FString LeafName = Filename.GetBaseFilename();
		if (LeafName.StartsWith(TEXT("LocalShaderCache")) || LeafName.StartsWith(TEXT("RefShaderCache")) ||
			Filename.GetExtension() == TEXT("U") || (bSkipMaps && Filename.GetExtension() == FURL::DefaultMapExt))
		{
			continue;
		}

		const UBOOL bReadOnly = GFileManager->IsReadOnly(*Filename);
		if (bReadOnly && !bVerify && !bAutoCheckOut)
		{
			continue;
		}
		const INT LoadingErrors = GWarn->Errors.Num();
		BeginLoad();
		ULinkerLoad* Linker = GetPackageLinker(NULL, *Filename, LOAD_NoVerify, NULL, NULL);
		EndLoad();
		if (!Linker)
		{
			if (!bSkipFailures)
			{
				warnf(NAME_Error, TEXT("Could not read package table for %s"), *Filename);
				Result = 1;
			}
			continue;
		}
		const INT Version = Linker->Summary.GetFileVersion();
		if ((MinVersion != INDEX_NONE && Version < MinVersion) ||
			(MaxVersion != INDEX_NONE && Version > MaxVersion) ||
			(FilterClass.Len() && !HasExportClass(*Linker, FilterClass)))
		{
			continue;
		}

		UPackage* Package = LoadPackage(NULL, *Filename, LOAD_None);
		if (!Package)
		{
			if (!bSkipFailures)
			{
				warnf(NAME_Error, TEXT("Could not load package %s"), *Filename);
				Result = 1;
			}
			continue;
		}

		UBOOL bSave = !bDirtyOnly || Package->IsDirty();
		if (bDirtyOnly && !bSave && ParseParam(appCmdLine(), TEXT("SavePackagesThatHaveFailedLoads")))
		{
			bSave = GWarn->Errors.Num() != LoadingErrors;
		}
		if (bRecookSounds || bSubstitute)
		{
			bSave = FALSE;
		}
		if (!(ParseParam(appCmdLine(), TEXT("CLEANCLASSES")) && CleanClasses(Package)))
		{
			if (ParseParam(appCmdLine(), TEXT("INSTANCEMISSINGSUBOBJECTS")))
			{
				bSave |= InstanceMissingSubObjects(Package);
			}
		}
		else
		{
			bSave = TRUE;
		}
		for (FObjectIterator It; It; ++It)
		{
			if (It->IsIn(Package))
			{
				bSave |= UpdateObject(**It);
			}
		}
		if (bSave)
		{
			if (bReadOnly)
			{
				warnf(NAME_Warning, TEXT("Package %s is read-only and needs to be resaved"), *Filename);
				Result |= !bVerify;
			}
			else if (!SavePackageHelper(Package, Filename))
			{
				warnf(NAME_Error, TEXT("Could not save package %s"), *Filename);
				Result = 1;
			}
		}
		CollectGarbage(RF_Native);
		SaveLocalShaderCaches();
	}
	return Result;
}

UClass* StaticClassResavePackagesCommandlet() { return UResavePackagesCommandlet::StaticClass(); }
}
#endif
