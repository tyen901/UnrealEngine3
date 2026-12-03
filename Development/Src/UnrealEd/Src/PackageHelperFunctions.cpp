/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "FConfigCacheIni.h"
#include "../Inc/PackageHelperFunctions.h"

/*-----------------------------------------------------------------------------
	Package Helper Functions (defined in PackageHelperFunctions.h
-----------------------------------------------------------------------------*/

void SearchDirectoryRecursive( const FFilename& SearchPathMask, TArray<FString>& out_PackageNames, TArray<FFilename>& out_PackageFilenames )
{
	const FFilename SearchPath = SearchPathMask.GetPath();
	TArray<FString> PackageNames;
	GFileManager->FindFiles( PackageNames, *SearchPathMask, TRUE, FALSE );
	if ( PackageNames.Num() > 0 )
	{
		for ( INT PkgIndex = 0; PkgIndex < PackageNames.Num(); PkgIndex++ )
		{
			new(out_PackageFilenames) FFilename( SearchPath * PackageNames(PkgIndex) );
		}

		out_PackageNames += PackageNames;
	}

	// now search all subdirectories
	TArray<FString> Subdirectories;
	GFileManager->FindFiles( Subdirectories, *(SearchPath * TEXT("*")), FALSE, TRUE );
	for ( INT DirIndex = 0; DirIndex < Subdirectories.Num(); DirIndex++ )
	{
		SearchDirectoryRecursive( SearchPath * Subdirectories(DirIndex) * SearchPathMask.GetCleanFilename(), out_PackageNames, out_PackageFilenames);
	}
}

/**
* Takes an array of package names (in any format) and converts them into relative pathnames for each package.
*
* @param	PackageNames		the array of package names to normalize.  If this array is empty, the complete package list will be used.
* @param	PackagePathNames	will be filled with the complete relative path name for each package name in the input array
* @param	PackageWildcard		if specified, allows the caller to specify a wildcard to use for finding package files
* @param	PackageFilter		allows the caller to limit the types of packages returned.
*
* @return	TRUE if packages were found successfully, FALSE otherwise.
*/
UBOOL NormalizePackageNames( TArray<FString> PackageNames, TArray<FFilename>& PackagePathNames, const FString& PackageWildcard, BYTE PackageFilter )
{
	if ( PackageNames.Num() == 0 )
	{
		GFileManager->FindFiles( PackageNames, *PackageWildcard, TRUE, FALSE );
	}

	if( PackageNames.Num() == 0 )
	{
		// if no files were found, it might be an unqualified path; try prepending the .u output path
		// if one were going to make it so that you could use unqualified paths for package types other
		// than ".u", here is where you would do it
		SearchDirectoryRecursive( appScriptOutputDir() * PackageWildcard, PackageNames, PackagePathNames );
		if ( PackageNames.Num() == 0 )
		{
			TArray<FString> Paths;
			if ( GConfig->GetArray( TEXT("Core.System"), TEXT("Paths"), Paths, GEngineIni ) > 0 )
			{
				for ( INT i = 0; i < Paths.Num(); i++ )
				{
					FFilename SearchWildcard = Paths(i) * PackageWildcard;
					SearchDirectoryRecursive( SearchWildcard, PackageNames, PackagePathNames );
				}
			}
		}
		else
		{
			PackagePathNames.Empty(PackageNames.Num());

			// re-add the path information so that GetPackageLinker finds the correct version of the file.
			FFilename WildcardPath = appScriptOutputDir() * PackageWildcard;
			for ( INT FileIndex = 0; FileIndex < PackageNames.Num(); FileIndex++ )
			{
				PackagePathNames.AddItem( WildcardPath.GetPath() * PackageNames(FileIndex) );
			}
		}

		// Try finding package in package file cache.
		if ( PackageNames.Num() == 0 )
		{
			FString Filename;
			if( GPackageFileCache->FindPackageFile( *PackageWildcard, NULL, Filename ) )
			{
				new(PackagePathNames) FString(Filename);
			}
		}
	}
	else
	{
		// re-add the path information so that GetPackageLinker finds the correct version of the file.
		const FString WildcardPath = FFilename(*PackageWildcard).GetPath();
		for ( INT FileIndex = 0; FileIndex < PackageNames.Num(); FileIndex++ )
		{
			PackagePathNames.AddItem(WildcardPath * PackageNames(FileIndex));
		}
	}

	if ( PackagePathNames.Num() == 0 )
	{
		warnf(TEXT("No packages found using '%s'!"), *PackageWildcard);
		return FALSE;
	}

	// now apply any filters to the list of packages
	for ( INT PackageIndex = PackagePathNames.Num() - 1; PackageIndex >= 0; PackageIndex-- )
	{
		FString PackageExtension = PackagePathNames(PackageIndex).GetExtension();
		if ( !GSys->Extensions.ContainsItem(PackageExtension) )
		{
			// not a valid package file - remove it
			PackagePathNames.Remove(PackageIndex);
		}
		else
		{
			if ( (PackageFilter&NORMALIZE_ExcludeMapPackages) != 0 )
			{
				if ( PackageExtension == FURL::DefaultMapExt )
				{
					PackagePathNames.Remove(PackageIndex);
					continue;
				}
			}
			if ( (PackageFilter&NORMALIZE_ExcludeContentPackages) != 0 )
			{
				if ( PackageExtension != FURL::DefaultMapExt )
				{
					PackagePathNames.Remove(PackageIndex);
					continue;
				}
			}
			if ( (PackageFilter&NORMALIZE_IncludeCookedPackages) == 0 )
			{
				if ( PackageExtension == TEXT("xxx") )
				{
					PackagePathNames.Remove(PackageIndex);
					continue;
				}
			}
		}
	}

	if ( (PackageFilter&NORMALIZE_ResetExistingLoaders) != 0 )
	{
		// reset the loaders for the packages we want to load so that we don't find the wrong version of the file
		for ( INT PackageIndex = 0; PackageIndex < PackageNames.Num(); PackageIndex++ )
		{
			// (otherwise, attempting to run a commandlet on e.g. Engine.xxx will always return results for Engine.u instead)
			const FString& PackageName = FPackageFileCache::PackageFromPath(*PackageNames(PackageIndex));
			UPackage* ExistingPackage = FindObject<UPackage>(NULL, *PackageName, TRUE);
			if ( ExistingPackage != NULL )
			{
				UObject::ResetLoaders(ExistingPackage);
			}
		}
	}

	return TRUE;
}
