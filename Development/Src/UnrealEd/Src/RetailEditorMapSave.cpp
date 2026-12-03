#include "RetailEditorFrame.h"
#include "BusyCursor.h"
#include "EditorLevelDocument.h"
#include "FileHelpers.h"
#include "MRUList.h"
#include "RetailEditorModes.h"
#include "UnEdTran.h"

namespace
{
UBOOL SaveWorldToFile(UWorld* World, const FFilename& Filename)
{
	UPackage* Package = World ? Cast<UPackage>(World->GetOuter()) : NULL;
	if (!Package)
	{
		return FALSE;
	}

	const FString PackageName = Filename.GetBaseFilename();
	const FString Path = Filename.GetPath() + PATH_SEPARATOR + Filename.GetCleanFilename();
	if (!Package->Rename(*PackageName, NULL, REN_Test))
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
	const UBOOL bSaved = World->SaveWorld(Path, TRUE, FALSE, FALSE);
	GWarn->EndSlowTask();

	if (bSaved)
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
	const UBOOL bSaved = SaveWorldToFile(World, Filename);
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
