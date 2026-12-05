/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ShaderCache.h"
#include "../Inc/SavePackageHelper.h"

#if UE3_RETAIL_TD

BEGIN_COMMANDLET(LoadPackage,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(ListPackagesReferencing,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(MergePackages,Editor)
END_COMMANDLET

static_assert(sizeof(ULoadPackageCommandlet) == 0x7c);
static_assert(sizeof(UListPackagesReferencingCommandlet) == 0x7c);
static_assert(sizeof(UMergePackagesCommandlet) == 0x7c);

namespace
{
void FindPackageFiles(const FFilename& Wildcard, TArray<FString>& Filenames)
{
	TArray<FString> Found;
	GFileManager->FindFiles(Found, *Wildcard, TRUE, FALSE);
	const FString Path = Wildcard.GetPath();
	for (INT FoundIndex = 0; FoundIndex < Found.Num(); ++FoundIndex)
	{
		const FString& Filename = Found(FoundIndex);
		Filenames.AddItem(Path * Filename);
	}
}

void ResolvePackageFiles(const FString& Token, TArray<FString>& Filenames)
{
	TArray<FString> Found;
	FindPackageFiles(Token, Found);
	if (Found.Num() == 0)
	{
		FindPackageFiles(appScriptOutputDir() * Token, Found);
		if (Found.Num() == 0)
		{
			TArray<FString> Paths;
			GConfig->GetArray(TEXT("Core.System"), TEXT("Paths"), Paths, GEngineIni);
			for (INT PathsIndex = 0; PathsIndex < Paths.Num(); ++PathsIndex)
			{
				const FString& Path = Paths(PathsIndex);
				FindPackageFiles(Path * Token, Found);
			}
		}
	}
	if (Found.Num() == 0)
	{
		FString Filename;
		if (GPackageFileCache->FindPackageFile(*Token, NULL, Filename))
		{
			Found.AddItem(Filename);
		}
	}
	Filenames += Found;
}

struct FReferencingPackageName
{
	FName LinkerName;
	FString Filename;

	UBOOL operator==(const FReferencingPackageName& Other) const
	{
		return LinkerName == Other.LinkerName;
	}
};

DWORD GetTypeHash(const FReferencingPackageName& Package)
{
	return GetTypeHash(Package.LinkerName);
}

UBOOL IsNamedPackageImport(const FObjectImport& Import, FName Name)
{
	return Import.ObjectName == Name && Import.ClassName == NAME_Package && Import.ClassPackage == NAME_Core;
}

UBOOL ReferencesPackage(const ULinkerLoad& Linker, const FObjectImport& Import, FName Name)
{
	if (Import.ClassPackage == Name || IsNamedPackageImport(Import, Name))
	{
		return TRUE;
	}

	PACKAGE_INDEX Root = ROOTPACKAGE_INDEX;
	for (PACKAGE_INDEX Outer = Import.OuterIndex; Outer != ROOTPACKAGE_INDEX;)
	{
		Root = Outer;
		Outer = IS_IMPORT_INDEX(Outer) ? Linker.ImportMap(-Outer - 1).OuterIndex
			: Linker.ExportMap(Outer - 1).OuterIndex;
	}
	return IS_IMPORT_INDEX(Root) ? IsNamedPackageImport(Linker.ImportMap(-Root - 1), Name)
		: Root != ROOTPACKAGE_INDEX && Linker.ExportMap(Root - 1).ObjectName == Name;
}

UBOOL ReferencesObject(ULinkerLoad& Linker, INT ImportIndex, const FString& Path)
{
	const FObjectImport& Import = Linker.ImportMap(ImportIndex);
	if (Linker.GetImportPathName(ImportIndex) == Path ||
		Import.ClassPackage.ToString() + TEXT(".") + Import.ClassName.ToString() == Path)
	{
		return TRUE;
	}
	return Import.OuterIndex > ROOTPACKAGE_INDEX && Linker.GetExportPathName(Import.OuterIndex - 1) == Path;
}
}

IMPLEMENT_COMPARE_CONSTREF(FReferencingPackageName,PackageLoadingCommandlets,
	{ return appStricmp(*A.LinkerName.ToString(), *B.LinkerName.ToString()); });

INT ULoadPackageCommandlet::Main(const FString& Params)
{
	TArray<FString> Tokens, Switches;
	ParseCommandLine(*Params, Tokens, Switches);

	const UBOOL bLoadAllPackages = Switches.ContainsItem(TEXT("ALL"));
	TArray<FString> Filenames;
	if (bLoadAllPackages)
	{
		Filenames = GPackageFileCache->GetPackageFileList();
	}
	else
	{
		for (INT TokensIndex = 0; TokensIndex < Tokens.Num(); ++TokensIndex)
		{
			const FString& Token = Tokens(TokensIndex);
			ResolvePackageFiles(Token, Filenames);
		}
	}
	if (Filenames.Num() == 0)
	{
		warnf(NAME_Warning, TEXT("No packages found."));
		return 1;
	}

	const UBOOL bClient = !Switches.ContainsItem(TEXT("NOCLIENT"));
	const UBOOL bServer = !Switches.ContainsItem(TEXT("NOSERVER"));
	const UBOOL bEditor = !Switches.ContainsItem(TEXT("NOEDITOR"));
	const UBOOL bMapsOnly = Switches.ContainsItem(TEXT("MAPSONLY"));
	for (INT FilenamesIndex = 0; FilenamesIndex < Filenames.Num(); ++FilenamesIndex)
	{
		const FString& Filename = Filenames(FilenamesIndex);
		if (Filename.InStr(TEXT("LocalShaderCache")) != INDEX_NONE ||
			Filename.InStr(TEXT("RefShaderCache")) != INDEX_NONE ||
			(bMapsOnly && FFilename(Filename).GetExtension() != FURL::DefaultMapExt))
		{
			continue;
		}

		GIsClient = bClient;
		GIsServer = bServer;
		GIsEditor = bEditor;
		if (!bLoadAllPackages)
		{
			const FString PackageName = FPackageFileCache::PackageFromPath(*Filename);
			if (UPackage* Package = FindObject<UPackage>(NULL, *PackageName, TRUE))
			{
				ResetLoaders(Package);
			}
		}
		if (!LoadPackage(NULL, *Filename, LOAD_None))
		{
			warnf(NAME_Error, TEXT("Error loading %s!"), *Filename);
		}
		GIsClient = GIsServer = GIsEditor = TRUE;
		SaveLocalShaderCaches();
		CollectGarbage(RF_Native);
	}
	return 0;
}

INT UListPackagesReferencingCommandlet::Main(const FString& Params)
{
	const TCHAR* Parms = *Params;
	FString SearchName;
	if (!ParseToken(Parms, SearchName, FALSE))
	{
		return 0;
	}

	const INT Dot = SearchName.InStr(TEXT("."), TRUE);
	const UBOOL bIsPackage = Dot == INDEX_NONE || GSys->Extensions.ContainsItem(SearchName.Mid(Dot + 1));
	FName SearchPackage = NAME_None;
	if (bIsPackage)
	{
		SearchPackage = FName(*FFilename(SearchName).GetBaseFilename());
	}
	else
	{
		UObject* SearchObject = StaticLoadObject(UObject::StaticClass(), NULL, *SearchName, NULL, LOAD_NoWarn, NULL);
		if (!SearchObject)
		{
			warnf(NAME_Warning, TEXT("Unable to load specified resource: %s"), *SearchName);
			return 1;
		}
		SearchPackage = SearchObject->GetOutermost()->GetFName();
		SearchName = SearchObject->GetPathName();
	}

	TSet<FReferencingPackageName> Packages;
	const TArray<FString> Filenames = GPackageFileCache->GetPackageFileList();
	for (INT FileIndex = 0; FileIndex < Filenames.Num(); ++FileIndex)
	{
		const FString& Filename = Filenames(FileIndex);
		BeginLoad();
		ULinkerLoad* Linker = GetPackageLinker(NULL, *Filename, LOAD_Quiet | LOAD_NoWarn, NULL, NULL);
		EndLoad();
		if (Linker && Linker->LinkerRoot->GetFName() != SearchPackage)
		{
			for (INT ImportIndex = 0; ImportIndex < Linker->ImportMap.Num(); ++ImportIndex)
			{
				const UBOOL bFound = bIsPackage
					? ReferencesPackage(*Linker, Linker->ImportMap(ImportIndex), SearchPackage)
					: ReferencesObject(*Linker, ImportIndex, SearchName);
				if (bFound)
				{
					Packages.Add(FReferencingPackageName{ Linker->LinkerRoot->GetFName(), Filename });
					break;
				}
			}
		}
		if ((FileIndex + 1) % 10 == 0)
		{
			CollectGarbage(RF_Native);
		}
	}
	INT Padding = appStrlen(TEXT("Package Name"));
	for (TSet<FReferencingPackageName>::TConstIterator It(Packages); It; ++It)
	{
		Padding = Max(Padding, It->LinkerName.ToString().Len());
	}
	Packages.Sort<COMPARE_CONSTREF_CLASS(FReferencingPackageName,PackageLoadingCommandlets)>();
	warnf(TEXT("%i packages reference %s:"), Packages.Num(), *SearchName);
	warnf(TEXT("  %*s  Filename"), Padding, TEXT("Package Name"));
	for (TSet<FReferencingPackageName>::TConstIterator It(Packages); It; ++It)
	{
		warnf(TEXT("  %*s  %s"), Padding, *It->LinkerName.ToString(), *It->Filename);
	}
	return 0;
}

INT UMergePackagesCommandlet::Main(const FString& Params)
{
	const TCHAR* Parms = *Params;
	FString SourceName, DestinationName;
	if (!ParseToken(Parms, SourceName, FALSE) || !ParseToken(Parms, DestinationName, TRUE))
	{
		warnf(NAME_Warning, TEXT("Specify source and destination packages."));
		return 1;
	}

	INT First = 0;
	for (TObjectIterator<UObject> It; It; ++It)
	{
		++First;
	}
	UPackage* Source = LoadPackage(NULL, *SourceName, LOAD_None);
	if (!Source)
	{
		return 1;
	}
	TArray<UObject*> LoadedObjects;
	INT ObjectIndex = 0;
	for (TObjectIterator<UObject> It; It; ++It, ++ObjectIndex)
	{
		if (ObjectIndex >= First)
		{
			LoadedObjects.AddItem(*It);
		}
	}
	UPackage* Destination = LoadPackage(NULL, *DestinationName, LOAD_None);
	if (!Destination)
	{
		return 1;
	}

	for (INT LoadedObjectsIndex = 0; LoadedObjectsIndex < LoadedObjects.Num(); ++LoadedObjectsIndex)
	{
		UObject* Object = LoadedObjects(LoadedObjectsIndex);
		UPackage* Package = Cast<UPackage>(Object);
		if (!Package || Package == GetTransientPackage() || Package == Destination)
		{
			continue;
		}
		BeginLoad();
		ULinkerLoad* Linker = GetPackageLinker(Package, NULL, LOAD_NoWarn, NULL, NULL);
		EndLoad();
		if (Linker && !Linker->ContainsCode() && !Linker->ContainsMap())
		{
			const FString PackageName = Package->GetName();
			if (!StaticFindObject(Package->GetClass(), Destination, *PackageName, TRUE))
			{
				Package->Rename(*PackageName, Destination, REN_ForceNoResetLoaders);
			}
		}
	}

	SavePackageHelper(Destination, DestinationName);
	CollectGarbage(RF_Native);
	return 0;
}

IMPLEMENT_CLASS(ULoadPackageCommandlet)
IMPLEMENT_CLASS(UListPackagesReferencingCommandlet)
IMPLEMENT_CLASS(UMergePackagesCommandlet)

namespace UE3::RetailEditor
{
UClass* StaticClassLoadPackageCommandlet() { return ULoadPackageCommandlet::StaticClass(); }
UClass* StaticClassListPackagesReferencingCommandlet() { return UListPackagesReferencingCommandlet::StaticClass(); }
UClass* StaticClassMergePackagesCommandlet() { return UMergePackagesCommandlet::StaticClass(); }
}
#endif
