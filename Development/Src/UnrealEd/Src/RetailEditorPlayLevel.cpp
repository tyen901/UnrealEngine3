#include "RetailEditorFrame.h"
#include "BusyCursor.h"
#include "EngineDecalClasses.h"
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

namespace
{
void PreviewStreamingLevels(const FEditorLevelViewportClient& View)
{
	TMap<ALevelStreamingVolume*, UBOOL> VolumeVisibility;
	UBOOL bChanged = FALSE;
	AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
	for (INT Index = 0; Index < WorldInfo->StreamingLevels.Num(); ++Index)
	{
		ULevelStreaming* Level = WorldInfo->StreamingLevels(Index);
		if (!Level)
		{
			continue;
		}
		UBOOL bHasVolume = FALSE;
		UBOOL bVisible = FALSE;
		for (INT VolumeIndex = 0; VolumeIndex < Level->EditorStreamingVolumes.Num(); ++VolumeIndex)
		{
			ALevelStreamingVolume* Volume = Level->EditorStreamingVolumes(VolumeIndex);
			if (!Volume || Volume->bDisabled)
			{
				continue;
			}
			bHasVolume = TRUE;
			if (const UBOOL* Cached = VolumeVisibility.Find(Volume))
			{
				bVisible = *Cached;
			}
			else
			{
				bVisible = Volume->Encompasses(View.ViewLocation);
				VolumeVisibility.Set(Volume, bVisible);
			}
			if (bVisible)
			{
				break;
			}
		}
		if (bHasVolume && Level->bShouldBeVisibleInEditor != bVisible)
		{
			Level->bShouldBeVisibleInEditor = bVisible;
			bChanged = TRUE;
		}
	}
	if (bChanged)
	{
		GWorld->UpdateLevelStreaming();
		GCallbackEvent->Send(CALLBACK_RefreshEditor_LevelBrowser);
	}
}
}

void UEditorEngine::StartQueuedPlayMapRequest()
{
	bIsPlayWorldQueued = FALSE;
	if (PlayWorldDestination == INDEX_NONE)
	{
		PlayInEditor();
	}
	else
	{
		PlayOnConsole(PlayWorldDestination);
	}
}

void UEditorEngine::Tick(FLOAT DeltaSeconds)
{
	if (Client)
	{
		Client->Tick(DeltaSeconds);
	}
	CleanupGameViewport();
	if (!GameViewport && PlayWorld)
	{
		EndPlayMap();
	}
	UObject::StaticTick(DeltaSeconds);

	UBOOL bRealtime = FALSE;
	UBOOL bRealtimeAudio = FALSE;
	for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
	{
		FEditorLevelViewportClient* View = ViewportClients(Index);
		if (View->GetScene() == GWorld->Scene && View->IsRealtime())
		{
			bRealtime = TRUE;
			bRealtimeAudio = TRUE;
		}
		bRealtimeAudio |= View->bWantAudioRealtime;
	}
	GWorld->Tick(bRealtime ? LEVELTICK_ViewportsOnly : LEVELTICK_TimeOnly, DeltaSeconds);
	if (!PlayWorld)
	{
		for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
		{
			if (ViewportClients(Index)->bLevelStreamingVolumePrevis)
			{
				PreviewStreamingLevels(*ViewportClients(Index));
				break;
			}
		}
	}
	if (bIsPlayWorldQueued)
	{
		StartQueuedPlayMapRequest();
	}
	if (PlayWorld)
	{
		UWorld* EditorWorld = SetPlayInEditorWorld(PlayWorld);
		if (GameViewport && GameViewport->Viewport)
		{
			GameViewport->SetDropDetail(DeltaSeconds);
		}
		GameCycles = 0;
		PlayWorld->Tick(LEVELTICK_All, DeltaSeconds);
		if (GameViewport)
		{
			GameViewport->Tick(DeltaSeconds);
		}
		RestoreEditorWorld(EditorWorld);
	}
	CleanupGameViewport();
	if (!GameViewport && PlayWorld)
	{
		EndPlayMap();
	}
	if (bDecalUpdateRequested)
	{
		bDecalUpdateRequested = FALSE;
		for (FActorIterator It; It; ++It)
		{
			ADecalActor* Actor = Cast<ADecalActor>(*It);
			if (Actor && Actor->Decal)
			{
				FComponentReattachContext Reattach(Actor->Decal);
			}
		}
	}
	for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
	{
		ViewportClients(Index)->Tick(DeltaSeconds);
	}
	GWorld->CommitModelSurfaces();
	for (INT Pass = 0; Pass < 2; ++Pass)
	{
		for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
		{
			FEditorLevelViewportClient* View = ViewportClients(Index);
			if (View->ViewState->IsViewParent() != (Pass == 0))
			{
				continue;
			}
			if (View->ViewportType == LVT_Perspective)
			{
				const FLOAT Width = View->Viewport->GetSizeX();
				GStreamingManager->AddViewInformation(View->ViewLocation, Width, Width / appTan(View->ViewFOV));
			}
			if (View->IsRealtime())
			{
				View->Viewport->Draw();
			}
			if (View->NumPendingRedraws)
			{
				View->Viewport->Draw();
				--View->NumPendingRedraws;
			}
		}
	}
	if (PlayWorld)
	{
		UWorld* EditorWorld = SetPlayInEditorWorld(PlayWorld);
		if (GameViewport)
		{
			GameViewport->eventLayoutPlayers();
			GameViewport->Viewport->Draw();
		}
		RestoreEditorWorld(EditorWorld);
	}
	GStreamingManager->UpdateResourceStreaming(DeltaSeconds);
	if (Client && Client->GetAudioDevice())
	{
		UWorld* EditorWorld = PlayWorld ? SetPlayInEditorWorld(PlayWorld) : NULL;
		Client->GetAudioDevice()->Update(bRealtimeAudio || (PlayWorld && !PlayWorld->IsPaused()));
		if (EditorWorld)
		{
			RestoreEditorWorld(EditorWorld);
		}
	}
}
