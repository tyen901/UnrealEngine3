#include "RetailEditorFrame.h"
#include "BusyCursor.h"
#include "BSPOps.h"
#include "CrossLevelReferences.h"
#include "LevelUtils.h"
#include "RetailEditorModes.h"
#include "RetailEditorMapIO.h"
#include "UnConsoleSupportContainer.h"
#include "EngineDecalClasses.h"
#include "EngineAudioDeviceClassesProfile.h"
#include "RetailUnrealEdEngine.h"
#include "ScopedTransaction.h"
#include "UnAudio.h"
#include "NativeEditorFixture.inl"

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

namespace
{
void CaptureInitialEditorViewport(UUnrealEdEngine& Editor)
{
	static FString CapturePath;
	static FString InitialMap;
	static const UBOOL Requested = Parse(appCmdLine(), TEXT("EditorViewportCapture="), CapturePath)
		&& FFilename(CapturePath).GetExtension() == TEXT("bmp");
	static UBOOL Captured = FALSE;
	if (!Requested || Captured || !GWorld || !GWorld->PersistentLevel || GUsingNullRHI)
		return;
	const TCHAR* Cmd = appCmdLine();
	if (!ParseToken(Cmd, InitialMap, FALSE) || GWorld->GetMapName() != FFilename(InitialMap).GetBaseFilename())
		return;
	for (INT I = 0; I < Editor.ViewportClients.Num(); ++I)
	{
		FEditorLevelViewportClient* View = Editor.ViewportClients(I);
		if (!View || View->ViewportType != LVT_Perspective || !View->Viewport ||
			View->GetScene() != GWorld->Scene || !View->Viewport->GetSizeX() || !View->Viewport->GetSizeY())
			continue;
		View->ShowFlags = (View->ShowFlags & ~SHOW_ViewMode_Mask) | SHOW_ViewMode_Lit;
		View->Viewport->Draw();
		TArray<FColor> Bitmap;
		const INT Width = View->Viewport->GetSizeX();
		const INT Height = View->Viewport->GetSizeY();
		if (View->Viewport->ReadPixels(Bitmap) && Bitmap.Num() == Width * Height)
		{
			for (INT Pixel = 1; Pixel < Bitmap.Num(); ++Pixel)
			{
				if (Bitmap(Pixel) != Bitmap(0))
				{
					Captured = appCreateBitmap(*CapturePath, Width, Height, &Bitmap(0));
					if (Captured) debugf(TEXT("Editor viewport saved for %s: %s"), *GWorld->GetMapName(), *CapturePath);
					return;
				}
			}
		}
		return;
	}
}

void TestEditorMap(UUnrealEdEngine& Editor)
{
	static UBOOL Initialized = FALSE, Finished = FALSE;
	static FString Source, Destination, ActorName;
	if (!Initialized)
	{
		Initialized = TRUE;
		if (!ParseParam(appCmdLine(), TEXT("unattended")) ||
			!Parse(appCmdLine(), TEXT("EditorTestMap="), Source)) { Finished = TRUE; return; }
		Parse(appCmdLine(), TEXT("EditorTestSave="), Destination);
		Parse(appCmdLine(), TEXT("EditorTestActor="), ActorName);
		if (GFileManager->FileSize(*Source) < 0 || ActorName.Len() == 0 ||
			(Destination.Len() && GFileManager->FileSize(*Destination) >= 0))
		{
			warnf(NAME_Error, TEXT("EditorMapTest: missing input, actor, or nonempty output"));
			Finished = TRUE; appRequestExit(FALSE); return;
		}
		if (!Editor.Exec(*FString::Printf(TEXT("MAP LOAD FILE=\"%s\""), *Source), *GLog))
		{
			warnf(NAME_Error, TEXT("EditorMapTest: MAP LOAD rejected %s"), *Source);
			Finished = TRUE; appRequestExit(FALSE);
		}
		return;
	}
	if (Finished || !GWorld || !GWorld->PersistentLevel ||
		GWorld->GetMapName() != FFilename(Source).GetBaseFilename()) return;
	FEditorLevelViewportClient* Target = NULL;
	for (INT I = 0; I < Editor.ViewportClients.Num(); ++I)
	{
		FEditorLevelViewportClient* View = Editor.ViewportClients(I);
		if (View && View->ViewportType == LVT_Perspective && View->Viewport &&
			View->GetScene() == GWorld->Scene && View->Viewport->GetSizeX() && View->Viewport->GetSizeY())
		{
			Target = View; break;
		}
	}
	if (!Target || GUsingNullRHI) return;
	Target->Viewport->Draw();
	TArray<FColor> Pixels;
	if (!Target->Viewport->ReadPixels(Pixels) || !Pixels.Num()) return;
	UBOOL Colored = FALSE;
	for (INT I = 1; I < Pixels.Num() && !Colored; ++I) Colored = Pixels(I) != Pixels(0);
	if (!Colored) return;
	Finished = TRUE;
	AActor* Chosen = NULL;
	for (INT I = 0; I < GWorld->PersistentLevel->Actors.Num(); ++I)
	{
		AActor* Actor = GWorld->PersistentLevel->Actors(I);
		if (Actor && Actor->GetName() == ActorName) { Chosen = Actor; break; }
	}
	if (!Chosen) { warnf(NAME_Error, TEXT("EditorMapTest: actor not found: %s"), *ActorName); appRequestExit(FALSE); return; }
	Editor.SelectActor(Chosen, TRUE, Target, TRUE);
	if (Destination.Len())
	{
		Chosen->Modify();
		Chosen->EditorApplyTranslation(FVector(64.f,0.f,0.f), FALSE, FALSE, FALSE);
		Chosen->PostEditMove(TRUE);
		Chosen->MarkPackageDirty();
		Editor.Exec(*FString::Printf(TEXT("MAP SAVE FILE=\"%s\""), *Destination), *GLog);
		if (GFileManager->FileSize(*Destination) <= 0)
		{
			warnf(NAME_Error,TEXT("EditorMapTest: failed MAP SAVE to %s"),*Destination);
			appRequestExit(FALSE); return;
		}
	}
	debugf(TEXT("EditorMapTest: actor=%s class=%s location=%.9g,%.9g,%.9g component=%s"), *ActorName,
		*Chosen->GetClass()->GetPathName(), Chosen->Location.X, Chosen->Location.Y, Chosen->Location.Z,
		Chosen->CollisionComponent ? *Chosen->CollisionComponent->GetName() : TEXT("None"));
	appRequestExit(FALSE);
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
	TickNativeEditorFixture(*this);
	if (GUnrealEd == this)
	{
		CaptureInitialEditorViewport(*GUnrealEd);
		TestEditorMap(*GUnrealEd);
	}
}

namespace
{
const TCHAR PlayStartTag[] = TEXT("PlayWorldStart");

class FScopedPlayPropagationPause
{
public:
	FScopedPlayPropagationPause() { GObjectPropagator->Pause(); }
	~FScopedPlayPropagationPause() { GObjectPropagator->Unpause(); }
};

FString PlayPackagePath(const FString& Directory, const FString& PackageName)
{
	return Directory * (PackageName + TEXT(".") + FURL::DefaultMapExt);
}

class FScopedPlayPackageNames
{
public:
	FScopedPlayPackageNames(const TCHAR* Prefix, const TArray<UWorld*>& Worlds)
		: Manager(*GCrossLevelReferenceManager), PreviousPrefix(Manager.GetPIEPrefix())
	{
		Manager.SetPIEPrefix(Prefix);
		const FString NamePrefix(Prefix);
		const TArray<ULevelStreaming*>& Levels = GWorld->GetWorldInfo()->StreamingLevels;
		for (INT Index = 0; Index < Levels.Num(); ++Index)
		{
			if (Levels(Index) && Levels(Index)->PackageName != NAME_None)
			{
				PrefixName(Levels(Index)->PackageName, NamePrefix);
			}
		}
		for (INT WorldIndex = 0; WorldIndex < Worlds.Num(); ++WorldIndex)
		{
			UPackage* Package = Worlds(WorldIndex)->GetOutermost();
			const INT SavedIndex = OriginalImports.AddItem(FImportRestore());
			OriginalImports(SavedIndex).Package = Package;
			OriginalImports(SavedIndex).Imports = Package->ImportGuids;
			for (INT ImportIndex = 0; ImportIndex < Package->ImportGuids.Num(); ++ImportIndex)
			{
				FName& LevelName = Package->ImportGuids(ImportIndex).LevelName;
				LevelName = FName(*(NamePrefix + LevelName.ToString()));
			}
		}
	}

	~FScopedPlayPackageNames()
	{
		for (INT Index = 0; Index < Names.Num(); ++Index)
		{
			*Names(Index).Destination = Names(Index).Original;
		}
		for (INT Index = 0; Index < OriginalImports.Num(); ++Index)
		{
			OriginalImports(Index).Package->ImportGuids = OriginalImports(Index).Imports;
		}
		Manager.SetPIEPrefix(*PreviousPrefix);
	}

private:
	void PrefixName(FName& Destination, const FString& Prefix)
	{
		FNameRestore Restore = { &Destination, Destination };
		Names.AddItem(Restore);
		Destination = FName(*(Prefix + Destination.ToString()));
	}

	struct FNameRestore
	{
		FName* Destination;
		FName Original;
	};
	struct FImportRestore
	{
		UPackage* Package;
		TArray<FLevelGuids> Imports;
	};
	FCrossLevelReferenceManager& Manager;
	FString PreviousPrefix;
	TArray<FNameRestore> Names;
	TArray<FImportRestore> OriginalImports;
};
}

UBOOL UEditorEngine::SavePlayWorldPackages(const TCHAR* Prefix, UBOOL bConsolePlay)
{
	if (bConsolePlay && !GUnrealEd->SaveDirtyPackages(FALSE, FALSE))
	{
		return FALSE;
	}

	GWorld->UpdateCullDistanceVolumes();
	const FString Directory = FString(appBaseDir()) * AutoSaveDir;
	GFileManager->MakeDirectory(*Directory, TRUE);
	TArray<UWorld*> Worlds;
	FLevelUtils::GetWorlds(Worlds, TRUE);
	const FScopedPlayPackageNames PlayNames(Prefix, Worlds);
	UBOOL bSaved = TRUE;
	for (INT Index = 0; Index < Worlds.Num(); ++Index)
	{
		UWorld* World = Worlds(Index);
		UPackage* Package = World->GetOutermost();
		const UBOOL bWasDirty = Package->IsDirty();
		const FString Name = FString(Prefix) + Package->GetName();
		bSaved &= World->SaveWorld(PlayPackagePath(Directory, Name), FALSE, FALSE, TRUE);
		Package->MarkPackageDirty(bWasDirty);
	}
	return bSaved;
}

FString UEditorEngine::BuildPlayWorldURL(const TCHAR* MapName)
{
	FString URL(MapName);
	if (bHasPlayWorldPlacement)
	{
		URL += TEXT("#");
		URL += PlayStartTag;
	}
	URL += InEditorGameURLOptions;
	return URL;
}

UBOOL UEditorEngine::SpawnPlayFromHereTeleporter(UWorld* World, ATeleporter*& PlayerStart)
{
	PlayerStart = NULL;
	if (!bHasPlayWorldPlacement)
	{
		return TRUE;
	}

	AWorldInfo* WorldInfo = World->GetWorldInfo();
	const UBOOL bPathsWereBuilt = WorldInfo->bPathsRebuilt;
	PlayerStart = Cast<ATeleporter>(World->SpawnActor(ATeleporter::StaticClass(), NAME_None,
		PlayWorldLocation, PlayWorldRotation));
	WorldInfo->bPathsRebuilt = bPathsWereBuilt;
	if (!PlayerStart)
	{
		appMsgf(AMT_OK, *LocalizeUnrealEd("Prompt_22"));
		return FALSE;
	}
	World->PersistentLevel->AddToNavList(PlayerStart);
	PlayerStart->Tag = FName(PlayStartTag);
	return TRUE;
}

void UEditorEngine::PlayInEditor()
{
	UE3::RetailUnrealEd::FEditorModeTools& ModeTools = UE3::RetailUnrealEd::GEditorModeTools();
	if (ModeTools.GetCurrentModeID() == UE3::RetailUnrealEd::EM_InterpEdit)
	{
		if (!appMsgf(AMT_YesNo, *LocalizeUnrealEd("PIENeedsToCloseMatineeQ")))
		{
			return;
		}
		ModeTools.SetCurrentMode(UE3::RetailUnrealEd::EM_Default);
	}

	const FScopedBusyCursor BusyCursor;
	const FScopedPlayPropagationPause Pause;
	if (PlayWorld)
	{
		EndPlayMap();
	}

	UWorld* EditorWorld = GWorld;
	bWorldPackageWasDirty = EditorWorld->GetOutermost()->IsDirty();
	const FString PlayMapName = FString(PLAYWORLD_PACKAGE_PREFIX) + EditorWorld->GetOutermost()->GetName();
	if (!SavePlayWorldPackages(PLAYWORLD_PACKAGE_PREFIX, FALSE))
	{
		return;
	}

	const FString Directory = FString(appBaseDir()) * AutoSaveDir;
	SetPlayInEditorWorld(NULL);
	FCrossLevelReferenceManager::SwitchToPIEManager();
	TArray<FString> StreamingFilenames;
	const AWorldInfo* EditorWorldInfo = EditorWorld->GetWorldInfo();
	for (INT Index = 0; Index < EditorWorldInfo->StreamingLevels.Num(); ++Index)
	{
		ULevelStreaming* StreamingLevel = EditorWorldInfo->StreamingLevels(Index);
		if (StreamingLevel && StreamingLevel->PackageName != NAME_None)
		{
			const FString PackageName = FString(PLAYWORLD_PACKAGE_PREFIX) + StreamingLevel->PackageName.ToString();
			StreamingFilenames.AddItem(PlayPackagePath(Directory, PackageName));
		}
	}
	UWorld* LoadedWorld = UE3::RetailUnrealEd::LoadEditorMapPackages(
		*this, *PlayPackagePath(Directory, PlayMapName), StreamingFilenames, TRUE);
	if (LoadedWorld)
	{
		UE3::RetailUnrealEd::FinishEditorMapActorLoad(LoadedWorld);
	}
	FCrossLevelReferenceManager::SwitchToStandardManager();
	RestoreEditorWorld(EditorWorld);

	if (!LoadedWorld)
	{
		appMsgf(AMT_OK, *LocalizeUnrealEd("Error_FailedCreateEditorPreviewWorld"));
		return;
	}

	PlayWorld = LoadedWorld;
	PlayWorld->ClearFlags(RF_Standalone);
	ATeleporter* PlayerStart;
	if (!SpawnPlayFromHereTeleporter(PlayWorld, PlayerStart))
	{
		EndPlayMap();
		return;
	}

	SetPlayInEditorWorld(PlayWorld);
	const FURL URL(NULL, *BuildPlayWorldURL(*PlayMapName), TRAVEL_Absolute);
	PlayWorld->SetGameInfo(URL);
	PlayWorld->BeginPlay(URL);

	FString Error;
	if (Client)
	{
		GameViewport = ConstructObject<UGameViewportClient>(GameViewportClientClass, this);
		if (!GameViewport->eventInit(Error))
		{
			appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd("Error_CouldntSpawnPlayer"), *Error));
			RestoreEditorWorld(EditorWorld);
			EndPlayMap();
			return;
		}
	}
	for (FLocalPlayerIterator Player(this); Player; ++Player)
	{
		if (!Player->SpawnPlayActor(URL.String(TRUE), Error))
		{
			appMsgf(AMT_OK, LocalizeSecure(LocalizeUnrealEd("Error_CouldntSpawnPlayer"), *Error));
			RestoreEditorWorld(EditorWorld);
			EndPlayMap();
			return;
		}
	}
	if (Client)
	{
		for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
		{
			if (FEditorLevelViewportClient* Viewport = ViewportClients(Index))
			{
				Viewport->SetRealtime(FALSE, TRUE);
			}
		}
		FViewportFrame* ViewportFrame = Client->CreateViewportFrame(GameViewport,
			TEXT("In Editor Game"), GSystemSettings.ResX, GSystemSettings.ResY, FALSE);
		GameViewport->SetViewportFrame(ViewportFrame);
		if (GameViewport->Viewport)
		{
			GameViewport->Viewport->SetPlayInEditorViewport();
		}
	}
	RestoreEditorWorld(EditorWorld);
}

void UEditorEngine::PlayOnConsole(INT ConsoleIndex)
{
	FConsoleSupport* Console = FConsoleSupportContainer::GetConsoleSupportContainer()->GetConsoleSupport(ConsoleIndex);
	if (!Console)
	{
		return;
	}

	const FScopedPlayPropagationPause Pause;
	ATeleporter* PlayerStart;
	if (!SpawnPlayFromHereTeleporter(GWorld, PlayerStart))
	{
		return;
	}

	FString PlatformName(Console->GetPlatformName());
	if (PlatformName == CONSOLESUPPORT_NAME_360)
	{
		PlatformName = CONSOLESUPPORT_NAME_360_SHORT;
	}
	const FString Prefix = FString(PLAYWORLD_CONSOLE_BASE_PACKAGE_PREFIX) + PlatformName;
	const FString MapName = Prefix + GWorld->GetOutermost()->GetName();
	const UBOOL bSaved = SavePlayWorldPackages(*Prefix, TRUE);
	if (PlayerStart)
	{
		GWorld->DestroyActor(PlayerStart);
	}
	if (!bSaved)
	{
		return;
	}

	const FString Directory = FString(appBaseDir()) * AutoSaveDir;
	FString MapFiles = FString::Printf(TEXT("\"%s\""), *PlayPackagePath(Directory, MapName));
	const AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
	for (INT Index = 0; Index < WorldInfo->StreamingLevels.Num(); ++Index)
	{
		ULevelStreaming* StreamingLevel = WorldInfo->StreamingLevels(Index);
		if (StreamingLevel && StreamingLevel->PackageName != NAME_None)
		{
			const FString Name = Prefix + StreamingLevel->PackageName.ToString();
			MapFiles += FString::Printf(TEXT(" \"%s\""), *PlayPackagePath(Directory, Name));
		}
	}
	TCHAR OutputCommand[1024] = {};
	const FString URL = BuildPlayWorldURL(*MapName);

	// The retail Tools.dll RunGame slot takes no target list, and its buffer
	// size is bytes. The later UnConsoleTools.h virtual has a different ABI.
	using FLegacyRunGame = void (__thiscall*)(FConsoleSupport*, const TCHAR*, const TCHAR*, TCHAR*, INT);
	static_assert(sizeof(void*) == 4 && sizeof(FLegacyRunGame) == sizeof(void*));
	constexpr INT LegacyRunGameIndex = 0x44 / sizeof(void*);
	const void* const* ConsoleVTable;
	appMemcpy(&ConsoleVTable, Console, sizeof(ConsoleVTable));
	FLegacyRunGame RunGame;
	appMemcpy(&RunGame, ConsoleVTable + LegacyRunGameIndex, sizeof(RunGame));
	RunGame(Console, *MapFiles, *URL, OutputCommand, sizeof(OutputCommand));
	if (OutputCommand[0])
	{
		GEngine->Exec(OutputCommand, *GLog);
	}
}
