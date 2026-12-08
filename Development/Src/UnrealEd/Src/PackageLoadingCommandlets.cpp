/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ShaderCache.h"
#include "../Inc/SavePackageHelper.h"

#if UE3_RETAIL_TD

namespace UE3::RetailEditor { void CreateAssetOnlyEngine(); }

BEGIN_COMMANDLET(LoadPackage,Editor)
    void CreateCustomEngine() override
    {
        UE3::RetailEditor::CreateAssetOnlyEngine();
    }
END_COMMANDLET

BEGIN_COMMANDLET(ListPackagesReferencing,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(MergePackages,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(SetPackageFlags,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(PkgInfo,Editor)
END_COMMANDLET

BEGIN_COMMANDLET(ShowObjectCount,Editor)
END_COMMANDLET

static_assert(sizeof(UPkgInfoCommandlet) == 0x7c);
static_assert(sizeof(USetPackageFlagsCommandlet) == 0x7c);
static_assert(sizeof(UShowObjectCountCommandlet) == 0x7c);

static_assert(sizeof(ULoadPackageCommandlet) == 0x7c);
static_assert(sizeof(UListPackagesReferencingCommandlet) == 0x7c);
static_assert(sizeof(UMergePackagesCommandlet) == 0x7c);

namespace
{
UBOOL VerifyCoreClamp(UPackage* Package)
{
	UClass* Object = FindObject<UClass>(Package, TEXT("Object"), TRUE);
	UFunction* Clamp = Object ? FindObject<UFunction>(Object, TEXT("Clamp"), TRUE) : NULL;
	const TCHAR* Names[] = { TEXT("V"), TEXT("A"), TEXT("B") };
	const INT ScriptSize = ARRAY_COUNT(Names) * (sizeof(BYTE) + sizeof(DWORD)) + 2;
	if (!Clamp || !(Clamp->FunctionFlags & FUNC_Native) || Clamp->iNative != 251 ||
		sizeof(ScriptPointerType) != sizeof(DWORD) || Clamp->Script.Num() != ScriptSize)
		return FALSE;

	FFrame Stack(Object, Clamp, 0, NULL);
	TFieldIterator<UProperty> Field(Clamp, FALSE);
	for (const TCHAR* Name : Names)
	{
		if (!Field || !Field->IsA(UIntProperty::StaticClass()) || Field->GetName() != Name ||
			(Field->PropertyFlags & (CPF_Parm | CPF_ReturnParm)) != CPF_Parm ||
			*Stack.Code++ != EX_NativeParm || Stack.ReadObject() != *Field)
			return FALSE;
		++Field;
	}
	if (!Field || !Field->IsA(UIntProperty::StaticClass()) ||
		(Field->PropertyFlags & (CPF_Parm | CPF_ReturnParm)) != (CPF_Parm | CPF_ReturnParm))
		return FALSE;
	++Field;
	return !Field && *Stack.Code++ == EX_Nothing && *Stack.Code++ == EX_EndOfScript &&
		Stack.Code == Clamp->Script.GetData() + Clamp->Script.Num();
}

void RecordScriptContract(UPackage* Package)
{
	if (Package->GetFName() == FName(TEXT("Core")))
	{
		if (!VerifyCoreClamp(Package))
			warnf(NAME_Error, TEXT("Core.Object.Clamp did not resolve native 251, V/A/B and its Win32 script terminators"));
		else
			debugf(TEXT("RetailContract bytecode Core.Object.Clamp = 251 NativeParm(V) NativeParm(A) NativeParm(B) Nothing EndOfScript"));
	}
	for (TObjectIterator<UClass> It; It; ++It)
	{
		UClass* Class = *It;
		if (Class->GetOutermost() != Package) continue;
		const UObject* Default = Class->GetDefaultObject();
		debugf(TEXT("RetailContract class %s = %s"), *Class->GetPathName(), Class->GetSuperClass() ? *Class->GetSuperClass()->GetPathName() : TEXT("None"));
		for (TFieldIterator<UProperty> Property(Class, FALSE); Property; ++Property)
		{
			if (Property->PropertyFlags & (CPF_Transient | CPF_Config | CPF_Localized | CPF_EditorOnly)) continue;
			for (INT I = 0; I < Property->ArrayDim; ++I)
			{
				FString Value;
				Property->ExportText(I, Value, reinterpret_cast<const BYTE*>(Default), NULL,
					const_cast<UObject*>(Default), 0);
				Value = Value.Replace(TEXT("\\"), TEXT("\\\\"))
					.Replace(TEXT("\r"), TEXT("\\r")).Replace(TEXT("\n"), TEXT("\\n"));
				debugf(TEXT("RetailContract default %s[%d] = %s"), *Property->GetPathName(), I, *Value);
			}
		}
	}
	for (TObjectIterator<UFunction> Function; Function; ++Function)
		if (Function->GetOutermost() == Package && (Function->FunctionFlags & FUNC_Native))
			debugf(TEXT("RetailContract native %s = %d"), *Function->GetPathName(), Function->iNative);
}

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
	const UBOOL bVerifySource = ParseParam(*Params,TEXT("VERIFYSOURCE"));
	for (INT FilenamesIndex = 0; FilenamesIndex < Filenames.Num(); ++FilenamesIndex)
	{
		const FString& Filename = Filenames(FilenamesIndex);
		if (bMapsOnly && FFilename(Filename).GetExtension() != FURL::DefaultMapExt)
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
		if (UPackage* Loaded = LoadPackage(NULL, *Filename, LOAD_None))
		{
			if (bVerifySource)
			{
				ULinkerLoad* Linker = ULinkerLoad::FindExistingLinkerForPackage(Loaded);
				const FString Expected = appCollapseRelativeDirectories(appConvertRelativePathToFull(Filename));
				const FString Actual = Linker ? appCollapseRelativeDirectories(appConvertRelativePathToFull(Linker->Filename)) : FString();
				if (!Linker || appStricmp(*Expected, *Actual) != 0)
					warnf(NAME_Error, TEXT("Package source mismatch: expected %s, loaded %s"), *Expected, *Actual);
				else
					debugf(TEXT("Loaded package %s from %s"), *Loaded->GetName(), *Actual);
			}
			else
				debugf(TEXT("Loaded package %s from %s"), *Loaded->GetName(), *Filename);
			if (ParseParam(*Params, TEXT("SCRIPTCONTRACT"))) RecordScriptContract(Loaded);
		}
		else
		{
			warnf(NAME_Error, TEXT("Error loading %s!"), *Filename);
		}
		GIsClient = GIsServer = GIsEditor = TRUE;
		if (!bVerifySource)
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

#include "SetPackageFlagsCommandlet.inl"

namespace
{
struct FPackageObjectCount
{
	FString ClassName;
	FString FileName;
	TArray<FString> ObjectNames;
	INT Count;

	FPackageObjectCount(const FString& InClassName, const FString& InFileName, INT InCount)
	: ClassName(InClassName), FileName(InFileName), Count(InCount)
	{}
};
}

IMPLEMENT_COMPARE_CONSTREF(FPackageObjectCount, RetailObjectCount,
	{
		const INT ClassOrder = appStricmp(*A.ClassName, *B.ClassName);
		return ClassOrder ? ClassOrder : B.Count - A.Count;
	});

INT UShowObjectCountCommandlet::Main(const FString& Params)
{
	GIsRequestingExit = TRUE;
	TArray<FString> Tokens, Switches;
	ParseCommandLine(*Params, Tokens, Switches);
	if (Tokens.Num() == 0)
	{
		warnf(TEXT("No class specified!"));
		return 1;
	}

	const UBOOL bExactClass = Switches.ContainsItem(TEXT("ExactClass"));
	const UBOOL bIgnoreScript = Switches.ContainsItem(TEXT("IgnoreScript"));
	const UBOOL bCookedOnly = Switches.ContainsItem(TEXT("CookedOnly"));
	const UBOOL bIncludeCooked = Switches.ContainsItem(TEXT("IncludeCooked"));
	const UBOOL bIgnoreWriteable = Switches.ContainsItem(TEXT("IgnoreWriteable"));
	const UBOOL bIgnoreMaps = Switches.ContainsItem(TEXT("IgnoreMaps"));
	const UBOOL bObjectNames = Switches.ContainsItem(TEXT("ObjectNames"));
	FString Match;
	Parse(*Params, TEXT("Match="), Match);

	EObjectFlags LoadMask = RF_LoadContextFlags;
	if (Switches.ContainsItem(TEXT("SkipClientOnly")))
	{
		LoadMask &= ~RF_LoadForClient;
	}
	if (Switches.ContainsItem(TEXT("SkipServerOnly")))
	{
		LoadMask &= ~RF_LoadForServer;
	}
	if (Switches.ContainsItem(TEXT("SkipEditorOnly")))
	{
		LoadMask &= ~RF_LoadForEdit;
	}

	TArray<UClass*> Classes;
	for (INT Index = 0; Index < Tokens.Num(); ++Index)
	{
		UClass* Class = LoadClass<UObject>(NULL, *Tokens(Index), NULL, LOAD_None, NULL);
		if (!Class)
		{
			warnf(TEXT("Failed to load class specified '%s'"), *Tokens(Index));
			return 1;
		}

		Classes.AddUniqueItem(Class);
	}

	TArray<FString> Files;
	if (!bCookedOnly)
	{
		Files = GPackageFileCache->GetPackageFileList();
	}
	if (bIncludeCooked || bCookedOnly)
	{
		FindPackageFiles(appGameDir() * TEXT("CookedXenon") * TEXT("*.xxx"), Files);
	}

	TArray<FPackageObjectCount> Results;
	INT FilesSinceCollection = 0;
	for (INT FileIndex = 0; FileIndex < Files.Num(); ++FileIndex)
	{
		const FString& File = Files(FileIndex);
		if ((bIgnoreWriteable && !GFileManager->IsReadOnly(*File)) ||
			(Match.Len() && !appStristr(*File, *Match)))
		{
			continue;
		}

		BeginLoad();
		ULinkerLoad* Linker = GetPackageLinker(NULL, *File, LOAD_NoVerify | LOAD_NoWarn | LOAD_Quiet, NULL, NULL);
		EndLoad();
		if (Linker &&
			(!bIgnoreScript || (Linker->LinkerRoot && !(Linker->LinkerRoot->PackageFlags & PKG_ContainsScript))) &&
			(!bIgnoreMaps || (Linker->LinkerRoot && !Linker->LinkerRoot->ContainsMap())))
		{
			TArray<INT> Counts;
			Counts.AddZeroed(Classes.Num());
			TArray<TArray<FString> > Names;
			if (bObjectNames)
			{
				Names.AddZeroed(Classes.Num());
			}

			for (INT Index = 0; Index < Linker->ExportMap.Num(); ++Index)
			{
				const FObjectExport& Export = Linker->ExportMap(Index);
				if (!(Export.ObjectFlags & LoadMask))
				{
					continue;
				}

				const FString ClassPath = Linker->GetExportClassPackage(Index).ToString()
					+ TEXT(".") + Linker->GetExportClassName(Index).ToString();
				UClass* ExportClass = FindObject<UClass>(ANY_PACKAGE, *ClassPath);
				if (!ExportClass)
				{
					ExportClass = LoadClass<UObject>(NULL, *ClassPath, NULL, LOAD_NoVerify | LOAD_NoWarn | LOAD_Quiet, NULL);
				}

				for (INT ClassIndex = 0; ExportClass && ClassIndex < Classes.Num(); ++ClassIndex)
				{
					UClass* Class = Classes(ClassIndex);
					if (bExactClass ? (ExportClass != Class) : !ExportClass->IsChildOf(Class))
					{
						continue;
					}

					++Counts(ClassIndex);
					if (bObjectNames)
					{
						Names(ClassIndex).AddItem(Linker->GetExportFullName(Index));
					}
				}
			}

			for (INT ClassIndex = 0; ClassIndex < Classes.Num(); ++ClassIndex)
			{
				if (Counts(ClassIndex))
				{
					FPackageObjectCount* Result = new(Results) FPackageObjectCount(Classes(ClassIndex)->GetName(), File, Counts(ClassIndex));
					if (bObjectNames)
					{
						Result->ObjectNames = Names(ClassIndex);
					}
				}
			}
		}

		if (++FilesSinceCollection == 10)
		{
			CollectGarbage(RF_Native);
			FilesSinceCollection = 0;
		}
	}

	if (Results.Num())
	{
		Sort<USE_COMPARE_CONSTREF(FPackageObjectCount, RetailObjectCount)>(&Results(0), Results.Num());

		INT ClassTotal = 0;
		INT GrandTotal = 0;
		INT CountWidth = 0;
		FString LastClass;
		for (INT Index = 0; Index < Results.Num(); ++Index)
		{
			const FPackageObjectCount& Result = Results(Index);
			if (Result.ClassName != LastClass)
			{
				if (LastClass.Len())
				{
					warnf(TEXT("    Total: %i"), ClassTotal);
				}
				ClassTotal = 0;
				LastClass = Result.ClassName;
				CountWidth = appItoa(Result.Count).Len();
				warnf(TEXT("\r\nPackages containing objects of class '%s':"), *LastClass);
			}

			warnf(TEXT("    Count: %*i    Package: %s"), CountWidth, Result.Count, *Result.FileName);
			ClassTotal += Result.Count;
			GrandTotal += Result.Count;
			if (bObjectNames)
			{
				warnf(TEXT("        Details:"));
				for (INT NameIndex = 0; NameIndex < Result.ObjectNames.Num(); ++NameIndex)
				{
					warnf(TEXT("        %*i) %s"), CountWidth, NameIndex, *Result.ObjectNames(NameIndex));
				}
			}
		}
		warnf(TEXT("    Total: %i"), ClassTotal);
		warnf(TEXT("\r\nTotal number of object instances: %i"), GrandTotal);
	}
	return 0;
}

#include "PackageInfoCommandlet.inl"

IMPLEMENT_CLASS(UPkgInfoCommandlet)
IMPLEMENT_CLASS(USetPackageFlagsCommandlet)
IMPLEMENT_CLASS(UShowObjectCountCommandlet)
IMPLEMENT_CLASS(ULoadPackageCommandlet)
IMPLEMENT_CLASS(UListPackagesReferencingCommandlet)
IMPLEMENT_CLASS(UMergePackagesCommandlet)

namespace UE3::RetailEditor
{
UClass* StaticClassLoadPackageCommandlet() { return ULoadPackageCommandlet::StaticClass(); }
UClass* StaticClassListPackagesReferencingCommandlet() { return UListPackagesReferencingCommandlet::StaticClass(); }
UClass* StaticClassMergePackagesCommandlet() { return UMergePackagesCommandlet::StaticClass(); }
UClass* StaticClassPkgInfoCommandlet() { return UPkgInfoCommandlet::StaticClass(); }
UClass* StaticClassSetPackageFlagsCommandlet() { return USetPackageFlagsCommandlet::StaticClass(); }
UClass* StaticClassShowObjectCountCommandlet() { return UShowObjectCountCommandlet::StaticClass(); }
}
#endif
