/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"

BEGIN_COMMANDLET(ExportLoc,Editor)
END_COMMANDLET

static_assert(sizeof(UExportLocCommandlet) == 0x7c);
#else
#include "UnrealEd.h"
#endif

#include "FConfigCacheIni.h"
#include "LocalizationExport.h"

/*-----------------------------------------------------------------------------
	UExportLocCommandlet.
-----------------------------------------------------------------------------*/
INT UExportLocCommandlet::Main( const FString& Params )
{
	const TCHAR* Parms = *Params;
	const TCHAR* LangExt = UObject::GetLanguage();

	TArray<FString> Tokens, Switches;
	ParseCommandLine(Parms, Tokens, Switches);

	INT OutputPathTokenIndex=1;

	//@todo ronp - support exporting all possible loc data by using the 
	TArray<FString> PackageNames;
	if ( Switches.ContainsItem(TEXT("FULL")) )
	{
		OutputPathTokenIndex = 0;

		// build the list of package names to load from the names of the existing INT files
		TArray<FString> ExistingLocFiles;
		for( INT PathIndex=0; PathIndex < GSys->LocalizationPaths.Num(); PathIndex++ )
		{
			const FString PathToSearch = FString::Printf( TEXT("%s") PATH_SEPARATOR TEXT("%s") PATH_SEPARATOR TEXT("*.%s"), 
				*GSys->LocalizationPaths(PathIndex), LangExt, LangExt );

			GFileManager->FindFiles(ExistingLocFiles, *PathToSearch, TRUE, FALSE);
		}

		// now strip the extension from the list of files found and use those as the package names
		for ( INT FileIndex = 0; FileIndex < ExistingLocFiles.Num(); FileIndex++ )
		{
			FFilename LocFilename = ExistingLocFiles(FileIndex);
			PackageNames.AddUniqueItem(LocFilename.GetBaseFilename());
		}
	}
	else
	{
		if ( Tokens.Num() == 0 )
		{
			warnf(NAME_Error, *LocalizeUnrealEd("Error_PackageFileNotSpecified"));
			return 1;
		}

		PackageNames.AddItem(Tokens(0));
	}

	// parse the OutputPath from the command-line, or use the default if none was specified
	FString OutputPath;
	if ( Tokens.Num() > OutputPathTokenIndex )
	{
		OutputPath = Tokens(OutputPathTokenIndex);
	}
	else
	{
		OutputPath = FString::Printf(TEXT("ExportedLocFiles") PATH_SEPARATOR TEXT("%s"), LangExt);
	}

	if ( !GFileManager->MakeDirectory(*OutputPath) )
	{
		warnf(NAME_Error, TEXT("Failed to create or find %s directory path: %s"), Tokens.Num() <= OutputPathTokenIndex ? TEXT("default") : TEXT(""), *OutputPath);
		return 1;
	}

	INT GCIndex=0;
	for ( INT PackageIndex = 0; PackageIndex < PackageNames.Num(); PackageIndex++ )
	{
		FString& PackageName = PackageNames(PackageIndex);

		warnf( NAME_Log, TEXT("Loading %s"), *PackageName );
		UPackage* Package = LoadPackage( NULL, *PackageName, LOAD_None );

		// skip over script files
		if( Package && (Package->PackageFlags&PKG_ContainsScript) == 0 )
		{
			FFilename LocFilename;
			FLocalizationExport::GenerateIntNameFromPackageName( *PackageName, LocFilename );

			LocFilename = OutputPath * (LocFilename.GetBaseFilename() + TEXT(".") + LangExt);

			warnf(NAME_Log, TEXT("Exporting localized data to %s"), *LocFilename);
			FLocalizationExport::ExportPackage( Package, *LocFilename, FALSE, TRUE );
		}

		// only GC every 10 packages (A LOT faster this way, and is safe, since we are not 
		// acting on objects that would need to go away or anything)
		if ((++GCIndex % 10) == 0)
		{
			UObject::CollectGarbage(RF_Native);
		}
	}

	return 0;
}
IMPLEMENT_CLASS(UExportLocCommandlet)

#if UE3_RETAIL_TD
namespace UE3::RetailEditor
{
UClass* StaticClassExportLocCommandlet()
{
    return UExportLocCommandlet::StaticClass();
}
}
#endif
