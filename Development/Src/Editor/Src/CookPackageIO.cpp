/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnNet.h"
#include "../Inc/CookPackageIO.h"
#include "../Inc/CookPackagesOptions.h"

namespace UE3::RetailEditor
{
void CollectCookerGarbage()
{
	GWorld->ClearComponents();
	UObject::CollectGarbage(RF_Native);
	for (TObjectIterator<UWorld> It; It; ++It)
	{
		UWorld* World = *It;
		if (World != GWorld)
		{
			UObject::StaticExec(*FString::Printf(TEXT("OBJ REFS CLASS=WORLD NAME=%s.TheWorld"),
				*World->GetOutermost()->GetName()));
			const TMap<UObject*,UProperty*> Route = FArchiveTraceRoute::FindShortestRootPath(
				World, TRUE, GARBAGE_COLLECTION_KEEPFLAGS);
			FArchiveTraceRoute::PrintRootPath(Route, World);
		}
	}
}

FCookerConformSource LoadCookerConformSource(const FFilename& DestinationFilename, UObject* SaveRoot)
{
	if (ParseParam(appCmdLine(), TEXT("NOCONFORM")))
	{
		return {};
	}

	FString Directory;
	const UBOOL bExplicitDirectory = Parse(appCmdLine(), TEXT("CONFORMDIR="), Directory);
	if (!bExplicitDirectory)
	{
		Directory = appGameDir() * TEXT("Build\\\\ConformSourceBuild\\\\CookedXenon");
	}
	if (Directory.Len())
	{
		TArray<FString> Directories;
		GFileManager->FindFiles(Directories, *Directory, FALSE, TRUE);
		if (!Directories.Num())
		{
			Directory = appConvertRelativePathToFull(*Directory);
			GFileManager->FindFiles(Directories, *Directory, FALSE, TRUE);
			if (!Directories.Num() && bExplicitDirectory && appMsgf(AMT_YesNo,
				TEXT("Conform path specified doesn't exist (%s).  Choose 'Yes' to stop cooking or 'No' to continue without cooking without conforming"), *Directory))
			{
				return { NULL, TRUE };
			}
		}
	}

	const FFilename SourceFilename = Directory * DestinationFilename.GetCleanFilename();
	if (GFileManager->FileSize(*SourceFilename) <= 0)
	{
		return {};
	}

	UObject::BeginLoad();
	const FString PackageName = DestinationFilename.GetBaseFilename();
	UPackage* OldPackage = UObject::CreatePackage(NULL, *(PackageName + TEXT("_OLD")));
	FString PreviousFilename;
	GPackageFileCache->FindPackageFile(*PackageName, NULL, PreviousFilename);
	ULinkerLoad* Linker = UObject::GetPackageLinker(OldPackage, *SourceFilename,
		LOAD_Quiet | LOAD_NoWarn | LOAD_NoVerify, NULL, NULL);
	if (PreviousFilename.Len())
	{
		GPackageFileCache->CachePackage(*PreviousFilename, TRUE, FALSE);
	}
	UObject::EndLoad();

	if (Linker && SaveRoot && SaveRoot->IsA(UObjectReferencer::StaticClass())
		&& SaveRoot->GetName().StartsWith(TEXT("ObjectReferencer_")))
	{
		UClass* ReferencerClass = UObjectReferencer::StaticClass();
		for (INT Index = 0; Index < Linker->ExportMap.Num(); ++Index)
		{
			const UObject* Original = Linker->ExportMap(Index)._Object;
			if (!Original || Original->GetClass() != ReferencerClass)
			{
				continue;
			}
			const FString Name = Original->GetName();
			if (Name.StartsWith(TEXT("ObjectReferencer_")) && Name != SaveRoot->GetName())
			{
				UObjectReferencer* Existing = FindObject<UObjectReferencer>(SaveRoot->GetOuter(), *Name, TRUE);
				check(Existing == NULL);
				SaveRoot->Rename(*Name, NULL, REN_ForceNoResetLoaders);
			}
		}
	}
	return { Linker, FALSE };
}

UPackage* LoadPackageForCooking(const TCHAR* Filename, const FCookPackagesOptions& Options, UGuidCache& GuidCache)
{
	// Planning records physical filenames. Read a sparse locale by its logical
	// name so the linker can supply neutral exports missing from that language.
	const FFilename Input(Filename);
	const FString Stem = Input.GetBaseFilename();
	const INT Split = Stem.InStr(TEXT("_"), TRUE);
	const UBOOL HasLanguage = Split != INDEX_NONE &&
		appGetRetailCookedLanguageExtensions().ContainsItem(Stem.Mid(Split + 1).ToUpper());
	const FString Name = HasLanguage ? Stem.Left(Split) : Stem;
	FString Selected;
	UBOOL Sparse = FALSE;
	if (GPackageFileCache->FindPackageFile(*Name, NULL, Selected) &&
		FFilename(Selected).GetBaseFilename() != Name &&
		(!HasLanguage || FFilename(Selected).GetBaseFilename() == Stem))
	{
		TScopedPointer<FArchive> Reader(GFileManager->CreateFileReader(*Selected));
		if (Reader)
		{
			FPackageFileSummary Summary;
			*Reader << Summary;
			Sparse = !Reader->IsError() && (Summary.PackageFlags & PKG_SparseLocalizedSource) != 0;
		}
	}
	UPackage* Package = UObject::LoadPackage(NULL, Sparse ? *Name : Filename, LOAD_None);
	const DWORD DebugScriptFlags = PKG_ContainsScript | PKG_ContainsDebugInfo;
	if (Package && (Package->PackageFlags & DebugScriptFlags) != DebugScriptFlags)
	{
		GuidCache.SetPackageGuid(Package->GetFName(), Package->GetGuid());
		const UBOOL bConsoleCook = Options.Platform == PLATFORM_Xbox360 || Options.Platform == PLATFORM_PS3;
		GuidCache.SaveToDisk(bConsoleCook);
		if (bConsoleCook)
		{
			UObject::BeginLoad();
			UObject::GetPackageLinker(Package, NULL, LOAD_None, NULL, NULL);
			UObject::EndLoad();
		}
		return Package;
	}
	return NULL;
}
}
