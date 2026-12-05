#include "RetailEditorFrame.h"
#include "BusyCursor.h"
#include "EngineAudioDeviceClassesProfile.h"
#include "RetailUnrealEdEngine.h"
#include "ScopedTransaction.h"
#include "UnAudio.h"

UWorld* SetPlayInEditorWorld(UWorld* PlayWorld)
{
	check(!GIsPlayInEditorWorld);
	UWorld* EditorWorld = GWorld;
	GIsPlayInEditorWorld = TRUE;
	GIsGame = TRUE;
	GWorld = PlayWorld;
	return EditorWorld;
}

void RestoreEditorWorld(UWorld* EditorWorld)
{
	check(GIsPlayInEditorWorld);
	GIsPlayInEditorWorld = FALSE;
	GWorld = EditorWorld;
	GIsGame = !GIsEditor;
}

void FEditorLevelViewportClient::RestoreRealtime()
{
	bIsRealtime |= bStoredRealtime;
}

void UEditorEngine::RestoreRealtimeViewports()
{
	for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
	{
		if (FEditorLevelViewportClient* Viewport = ViewportClients(Index))
		{
			Viewport->RestoreRealtime();
		}
	}
	RedrawLevelEditingViewports(TRUE);
	GCallbackEvent->Send(CALLBACK_UpdateUI);
}

void UEditorEngine::EndPlayMap()
{
	const FScopedBusyCursor BusyCursor;
	GCallbackEvent->Send(CALLBACK_EndPIE);

	if (GameViewport && GameViewport->Viewport)
	{
		GameViewport->CloseRequested(GameViewport->Viewport);
	}
	CleanupGameViewport();
	bIsPlayWorldQueued = FALSE;

	if (Client)
	{
		if (UAudioDevice* Audio = Client->GetAudioDevice())
		{
			Audio->Flush(PlayWorld->Scene);
		}
	}

	for (FObjectIterator It; It; ++It)
	{
		UObject* Object = *It;
		if (Object->HasAnyFlags(RF_Standalone) && (Object->GetOutermost()->PackageFlags & PKG_PlayInEditor))
		{
			Object->ClearFlags(RF_Standalone);
		}
	}

	UWorld* EditorWorld = GWorld;
	GWorld = PlayWorld;
	PlayWorld->TermWorldRBPhys();
	PlayWorld->CleanupWorld(TRUE);
	PlayWorld = NULL;
	GWorld = EditorWorld;

	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, TRUE);
	for (FObjectIterator It; It; ++It)
	{
		UObject* Object = *It;
		UPackage* Package = Object->GetOutermost();
		if (Package->PackageFlags & PKG_PlayInEditor)
		{
			UObject::StaticExec(*FString::Printf(TEXT("OBJ REFS CLASS=WORLD NAME=%s.TheWorld"), *Package->GetName()), *GLog);
			const TMap<UObject*, UProperty*> Route = FArchiveTraceRoute::FindShortestRootPath(
				Object, TRUE, GARBAGE_COLLECTION_KEEPFLAGS);
			FArchiveTraceRoute::PrintRootPath(Route, Object);
		}
	}

	UPackage* EditorPackage = GWorld->GetOutermost();
	EditorPackage->MarkPackageDirty(bWorldPackageWasDirty);
	if (GEngine->PendingDroppedNotes.Num() > 0)
	{
		const FScopedTransaction Transaction(TEXT("Create PIE Notes"));
		for (INT Index = 0; Index < GEngine->PendingDroppedNotes.Num(); ++Index)
		{
			const FDropNoteInfo& Info = GEngine->PendingDroppedNotes(Index);
			if (ANote* Note = Cast<ANote>(GWorld->SpawnActor(ANote::StaticClass(), NAME_None, Info.Location, Info.Rotation)))
			{
				Note->Text = Info.Comment;
				Note->Tag = FName(*Info.Comment);
				Note->SetDrawScale(2.0f);
			}
		}
		EditorPackage->MarkPackageDirty(TRUE);
		GEngine->PendingDroppedNotes.Empty();
	}

	RestoreRealtimeViewports();
	GUnrealEd->ResetAutosaveTimer();
}
