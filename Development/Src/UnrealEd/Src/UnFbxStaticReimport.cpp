// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

#include "UnrealEd.h"
#include "Factories.h"
#include "UnObjectTools.h"

#if WITH_FBX
#include "UnFbxStaticImport.h"
#endif

UBOOL UReimportFbxStaticMeshFactory::Reimport( UObject* Obj )
{
	if(!Obj || !Obj->IsA(UStaticMesh::StaticClass()))
	{
		return FALSE;
	}

	UStaticMesh* Mesh = Cast<UStaticMesh>(Obj);

	FFilename Filename = Mesh->SourceFilePath;
	const FString FileExtension = Filename.GetExtension();
	const UBOOL bIsFBX = appStricmp(*FileExtension, TEXT("FBX")) == 0;

	if ( !bIsFBX )
	{
		return FALSE;
	}

	if(!(Filename.Len()))
	{
		// Since this is a new system most static meshes don't have paths, so logging has been commented out
		//GWarn->Log( TEXT("-- cannot reimport: static mesh resource does not have path stored."));
		return FALSE;
	}

	GWarn->Log( FString::Printf(TEXT("Performing atomic reimport of [%s]"), *Filename ) );

	FFileManager::FTimeStamp TS,MyTS;
	if (!GFileManager->GetTimestamp( *Filename, TS ))
	{
		GWarn->Log( TEXT("-- cannot reimport: source file cannot be found."));
		UFactory* Factory = ConstructObject<UFactory>( UFbxFactory::StaticClass() );

		UBOOL bNewSourceFound = FALSE;
		FString NewFileName;
		if (ObjectTools::FindFileFromFactory (Factory, LocalizeUnrealEd("Import_SourceFileNotFound"), NewFileName))
		{
			Filename = NewFileName;
			bNewSourceFound = GFileManager->GetTimestamp(*Filename, TS);
		}
		// If a new source wasn't found or the user canceled out of the dialog, we cannot proceed, but this reimport factory
		// has still technically "handled" the reimport, so return TRUE instead of FALSE
		if (!bNewSourceFound)
		{
			return TRUE;
		}
	}
#if WITH_FBX
	// Pull the timestamp from the user readable string.
	// It would be nice if this was stored directly, and maybe it will be if
	// its decided that UTC dates are too confusing to the users.
	FFileManager::FTimeStamp::FStringToTimestamp(Mesh->SourceFileTimestamp, /*out*/ MyTS);

	UBOOL bImport = FALSE;
	if (MyTS >= TS)
	{

		// Allow the user to import older files if desired, this allows for issues
		// that would arise when reverting to older assets via version control.
		GWarn->Log( TEXT("-- file on disk exists but has an equal or older timeStamp."));

		WxSuppressableWarningDialog ReimportingOlderFileWarning( FString::Printf(LocalizeSecure( LocalizeUnrealEd("Error_Reimport_StaticMeshFactory_FileOlderThanCurrentWarning"), *(Mesh->GetName()) )),
																 LocalizeUnrealEd("Error_Reimport_FileOlderThanCurrentTitle"),
																 "Warning_ReimportingOlderStaticMeshFactory",
																 TRUE );

		if (ReimportingOlderFileWarning.ShowModal() != wxID_CANCEL)
		{
			bImport = TRUE;
			GWarn->Log( TEXT("-- The user has opted to import regardless."));
		}
		else
		{
			GWarn->Log( TEXT("-- The user has opted to NOT import."));
		}
	}
	else
	{
		// if the file is newer, perform import.
		bImport = TRUE;
		GWarn->Log( TEXT("-- file on disk exists and is newer.  Performing import."));
	}

	// Perform import if the file is newer or the user wants to regardless.
	if (bImport)
	{
		GWarn->Log( TEXT("-- file on disk exists and is newer.  Performing import."));

		CurrentFilename = Filename;
		if (UnFbx::ReimportStaticScene(*Mesh, *Filename, *ImportUI, *GWarn))
		{
			GWarn->Log(TEXT("-- imported successfully"));
			if (Mesh->GetOuter())
			{
				Mesh->GetOuter()->MarkPackageDirty();
			}
			else
			{
				Mesh->MarkPackageDirty();
			}
		}
		else
		{
			GWarn->Log(TEXT("-- import failed"));
		}
	}
#else
	GWarn->Log( TEXT("-- no FBX importer, import failed") );
#endif //WITH_FBX
	return TRUE;
}
