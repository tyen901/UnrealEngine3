/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "StartupPackages.h"
#include "ScopedPointer.h"
#include "../Inc/CookPackageInputs.h"
#include "../Inc/CookPackagesOptions.h"
#include "../Inc/PersistentCookerData.h"

namespace UE3::RetailEditor
{
namespace
{
void AppendNames(TArray<FString>& Destination, void (*Append)(Launch::PackageNames&, bool), UBOOL bIncludeEditor)
{
	Launch::PackageNames Names;
	Append(Names, bIncludeEditor != FALSE);
	for (const std::u16string& Name : Names)
	{
		FString Converted;
		for (char16_t Character : Name)
		{
			Converted += static_cast<TCHAR>(Character);
		}
		Destination.AddItem(Converted);
	}
}

FFilename GetCookedPackageFilename(const FCookPackagesOptions& Options, const FFilename& SourceFilename)
{
	if (GIsCookingForDemo)
	{
		return Options.CookedOutputDirectory + SourceFilename.GetCleanFilename();
	}
	if (Options.Platform != PLATFORM_Windows)
	{
		return Options.CookedOutputDirectory + SourceFilename.GetBaseFilename() + TEXT(".xxx");
	}

	const FString Full = appCollapseRelativeDirectories(appConvertRelativePathToFull(SourceFilename)).Replace(TEXT("/"), TEXT("\\"));
	for (const FString& Directory : { FString(TEXT("..\\Engine")), appGameDir() })
	{
		FString Root = appCollapseRelativeDirectories(appConvertRelativePathToFull(Directory)).Replace(TEXT("/"), TEXT("\\"));
		if (!Root.EndsWith(TEXT("\\"))) Root += TEXT("\\");
		if (Full.Left(Root.Len()) != Root) continue;
		const FString Relative = Full.Mid(Root.Len());
		const INT Separator = Relative.InStr(TEXT("\\"));
		if (Separator != INDEX_NONE)
			return Options.CookedOutputDirectory * Relative.Mid(Separator + 1);
	}
	return Options.CookedOutputDirectory * SourceFilename.GetCleanFilename();
}
}

void GetConfiguredCookPackages(TArray<FString>& Names, const TCHAR* SectionName,
	const TCHAR* Key, const TCHAR* PlatformEngineConfigFilename)
{
	FConfigSection* Section = GConfig->GetSectionPrivate(SectionName, FALSE, TRUE, PlatformEngineConfigFilename);
	if (Section)
	{
		for (FConfigSectionMap::TIterator It(*Section); It; ++It)
		{
			FString Filename;
			if (It.Key() == Key && GPackageFileCache->FindPackageFile(*It.Value(), NULL, Filename))
			{
				Names.AddItem(It.Value().ToUpper());
			}
		}
	}
}

FCookScriptPackages::FCookScriptPackages(UBOOL bIncludeEditor)
{
	AppendNames(EngineNative, Launch::AppendEngineScriptPackages, bIncludeEditor);
	AppendNames(GameNative, Launch::GameStartup::AppendNativeScriptPackages, bIncludeEditor);
	AppendNames(Game, Launch::GameStartup::AppendScriptPackages, bIncludeEditor);
}

FCookPackageInputs::FCookPackageInputs(const FCookPackagesOptions& Options, const TCHAR* PlatformEngineConfigFilename)
	: TargetScripts(Options.Platform == PLATFORM_Windows)
	, AllScripts(TRUE)
{
	appGetAllPotentialStartupPackageNames(StartupPackages, PlatformEngineConfigFilename);
	GetConfiguredCookPackages(SeekFreeAlwaysCook, TEXT("Engine.PackagesToAlwaysCook"),
		TEXT("SeekFreePackage"), PlatformEngineConfigFilename);
	GetConfiguredCookPackages(NeverCompress, TEXT("Engine.PackagesToNeverCompress"),
		TEXT("Package"), PlatformEngineConfigFilename);
	const TArray<FString> Candidates = GPackageFileCache->GetPackageFileList();
	for (INT Index = 0; Index < Candidates.Num(); ++Index)
	{
		TScopedPointer<FArchive> Input(GFileManager->CreateFileReader(*Candidates(Index)));
		if (!Input) continue;
		FPackageFileSummary Summary;
		*Input << Summary;
		if (!Input->IsError() && !(Summary.PackageFlags & PKG_Cooked))
			SourceFiles.AddItem(Candidates(Index));
	}
}

FCookPackageFiles::FCookPackageFiles(const FCookPackagesOptions& Options, const FFilename& InSourceFilename)
	: SourceFilename(InSourceFilename)
	, DestinationFilename(GetCookedPackageFilename(Options, InSourceFilename))
{
}

FFilename FCookPackageFiles::GetStandaloneSeekFreeFilename() const
{
	return DestinationFilename.GetBaseFilename(FALSE) + STANDALONE_SEEKFREE_SUFFIX
		+ TEXT(".") + DestinationFilename.GetExtension();
}

FCookPackageFiles::FState FCookPackageFiles::GetCookedState(const UPersistentCookerData& CookerData) const
{
	const DOUBLE DestinationTime = CookerData.GetFileTime(*DestinationFilename);
	const DOUBLE SourceTime = GFileManager->GetFileTimestamp(*SourceFilename);
	const UBOOL bExists = GFileManager->FileSize(*DestinationFilename) > 0;
	return { bExists, DestinationTime >= 0 && DestinationTime >= SourceTime, SourceTime };
}

FFilename GetCookedStartupFilename(const FCookPackagesOptions& Options, const TCHAR* Language)
{
	return FString::Printf(TEXT("%s%s\\Startup_%s.%s"), *appGameDir(), *Options.GetCookedDirectory(),
		Language, Options.Platform == PLATFORM_Windows ? TEXT("upk") : TEXT("xxx"));
}
}
