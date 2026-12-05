#include "RetailEditorFrame.h"
#include "BusyCursor.h"
#include "EditorLevelDocument.h"
#include "FileHelpers.h"
#include "LevelUtils.h"
#include "MRUList.h"
#include "RetailEditorModes.h"
#include "UnEdTran.h"

namespace
{
UBOOL SaveWorldToFile(UWorld* World, const FFilename& Filename, UBOOL bAutosave)
{
	UPackage* Package = World ? Cast<UPackage>(World->GetOuter()) : NULL;
	if (!Package)
	{
		return FALSE;
	}

	const FString PackageName = Filename.GetBaseFilename();
	const FString Path = Filename.GetPath() + PATH_SEPARATOR + Filename.GetCleanFilename();
	if (!bAutosave && !Package->Rename(*PackageName, NULL, REN_Test))
	{
		appMsgf(AMT_OK, *LocalizeUnrealEd("Error_PackageNameExists"));
		return FALSE;
	}
	if (GFileManager->IsReadOnly(*Path))
	{
		appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd("PackageFileIsReadOnly"), *Path));
		return FALSE;
	}

	const FScopedBusyCursor BusyCursor;
	GWarn->BeginSlowTask(*LocalizeUnrealEd("SavingMap"), TRUE);
	const UBOOL bSaved = World->SaveWorld(Path, !bAutosave, bAutosave, FALSE);
	GWarn->EndSlowTask();

	if (bSaved && !bAutosave)
	{
		Package->Rename(*PackageName, NULL, REN_ForceNoResetLoaders);
	}
	return bSaved;
}
}

UBOOL FEditorFileUtils::SaveMap(UWorld* World, const FFilename& Filename)
{
	UE3::RetailUnrealEd::FEditorModeTools& ModeTools = UE3::RetailUnrealEd::GEditorModeTools();
	if (ModeTools.GetCurrentModeID() == UE3::RetailUnrealEd::EM_InterpEdit)
	{
		if (!appMsgf(AMT_YesNo, *LocalizeUnrealEd("Prompt_21")))
		{
			return FALSE;
		}
		ModeTools.SetCurrentMode(UE3::RetailUnrealEd::EM_Default);
	}

	GWorld->UpdateCullDistanceVolumes();
	UE3::EditorLevelDocument::SaveViewportViews(World);
	const UBOOL bSaved = SaveWorldToFile(World, Filename, FALSE);
	if (bSaved)
	{
		UE3::EditorLevelDocument::RegisterLevelFilename(World, Filename);
		World->MarkPackageDirty(FALSE);
		GApp->EditorFrame->GetMRUFiles()->AddMRUItem(Filename);
		GApp->LastDir[LD_UNR] = Filename.GetPath();
		GCallbackEvent->Send(CALLBACK_LevelDirtied);
	}

	GEditor->Trans->Reset(*LocalizeUnrealEd("MapSaved"));
	GFileManager->SetDefaultDirectory();
	return bSaved;
}

UBOOL FEditorFileUtils::AutosaveMap(const FString& Directory, INT Index)
{
	const FScopedBusyCursor BusyCursor;
	GWorld->UpdateCullDistanceVolumes();
	TArray<UWorld*> Worlds;
	FLevelUtils::GetWorlds(Worlds, TRUE);
	UBOOL bSaved = FALSE;
	for (INT WorldIndex = 0; WorldIndex < Worlds.Num(); ++WorldIndex)
	{
		UWorld* World = Worlds(WorldIndex);
		UPackage* Package = CastChecked<UPackage>(World->GetOuter());
		if (!Package->IsDirty()) continue;
		const FString Name = FFilename(Package->GetName()).GetBaseFilename();
		const FFilename Filename(Directory * FString::Printf(TEXT("%s_Auto%i.%s"), *Name, Index, *GApp->DefaultMapExt));
		bSaved |= SaveWorldToFile(World, Filename, TRUE);
		Package->MarkPackageDirty();
	}
	return bSaved;
}
