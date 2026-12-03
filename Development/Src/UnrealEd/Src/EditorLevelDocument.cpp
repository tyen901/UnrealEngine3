/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#if UE3_RETAIL_TD
#include "RetailEditorFrame.h"
#else
#include "UnrealEd.h"
#endif
#include "EditorLevelDocument.h"

namespace UE3::EditorLevelDocument
{
/**
 * Maps loaded level packages to the package filenames.
 */
static TMap<FName, FFilename> LevelFilenames;

void RegisterLevelFilename(UObject* Object, const FFilename& NewLevelFilename)
{
	const FName PackageName(*Object->GetOutermost()->GetName());
	FFilename* ExistingFilenamePtr = LevelFilenames.Find( PackageName );
	if ( ExistingFilenamePtr )
	{
		// Update the existing entry with the new filename.
		*ExistingFilenamePtr = NewLevelFilename;
	}
	else
	{
		// Set for the first time.
		LevelFilenames.Set( PackageName, NewLevelFilename );
	}

	// Mirror the world's filename to UnrealEd's title bar.
	if ( Object == GWorld )
	{
		GApp->EditorFrame->RefreshCaption( &NewLevelFilename );
	}
}

void ResetLevelFilenames()
{
	LevelFilenames.Empty();
	RegisterLevelFilename(GWorld, FFilename());
}

FFilename GetFilename(const FName& PackageName)
{
	FFilename* Result = LevelFilenames.Find( PackageName );
	if ( !Result )
	{
		return FFilename(TEXT(""));
	}
	// Verify that the file still exists, if it does not, reset the level filename
	else if ( GFileManager->FileSize( **Result ) == INDEX_NONE )
	{
		*Result = FFilename(TEXT(""));
		if ( GWorld && GWorld->GetOutermost()->GetFName() == PackageName )
		{
			GApp->EditorFrame->RefreshCaption( Result );
		}
	}

	return *Result;
}

FFilename GetFilename(UObject* LevelObject)
{
	return GetFilename( LevelObject->GetOutermost()->GetFName() );
}

/**
 * Writes current viewport views into the specified world in preparation for saving.
 */
void SaveViewportViews(UWorld* World)
{
	// Check that this world is GWorld to avoid stomping on the saved views of sub-levels.
	if ( World == GWorld )
	{
		for(INT i=0; i<4; i++)
		{
			WxLevelViewportWindow* VC = GApp->EditorFrame->ViewportConfigData->Viewports[i].ViewportWindow;
			if(VC && (VC->ViewportType != LVT_None))
			{
				check(VC->ViewportType >= 0 && VC->ViewportType < 4);
				World->EditorViews[VC->ViewportType] = FLevelViewportInfo( VC->ViewLocation, VC->ViewRotation, VC->OrthoZoom );
			}
		}
	}
}
}
