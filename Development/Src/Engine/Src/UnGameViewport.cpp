#include "EnginePrivate.h"
#include "EngineUtils.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"
#if WITH_GFx
#include "GFxUIClasses.h"
#endif

#if UE3_RETAIL_TD
#include "UnSubtitleManager.h"
#include "EngineAudioDeviceClassesProfile.h"
#include "EngineSoundClasses.h"
#include "UIScene.h"
#include "FullScreenMovie.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(UGameViewportClient);

namespace
{
	const Native* FindGameViewportClientNative(const TCHAR* Name)
	{
		struct FEntry
		{
			const TCHAR* Name;
			Native Function;
		};
		static const FEntry Entries[] =
		{
			{ TEXT("intUGameViewportClientexecIsFullScreenViewport"), static_cast<Native>(&UGameViewportClient::execIsFullScreenViewport) },
			{ TEXT("intUGameViewportClientexecGetViewportSize"), static_cast<Native>(&UGameViewportClient::execGetViewportSize) },
			{ TEXT("intUGameViewportClientexecConsoleCommand"), static_cast<Native>(&UGameViewportClient::execConsoleCommand) }
		};
		for (const FEntry& Entry : Entries)
		{
			if (appStrcmp(Entry.Name, Name) == 0)
			{
				return &Entry.Function;
			}
		}
		return NULL;
	}
}

void InitializeRetailGameViewportClientRegistrant(INT& Lookup)
{
	UGameViewportClient::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindGameViewportClientNative);
}

UBOOL GPrecacheNextFrame = FALSE;
UBOOL GIsTiledScreenshot = FALSE;
INT GScreenshotResolutionMultiplier = 2;
INT GScreenshotMargin = 64;
INT GScreenshotTile = 0;
FIntRect GScreenshotRect;
UBOOL GScreenShotRequest = FALSE;
FString GScreenShotName;
UBOOL GTickAndRenderUI = TRUE;

static_assert(offsetof(UGameViewportClient, Viewport) == 0x44);
static_assert(offsetof(UGameViewportClient, ViewportFrame) == 0x48);
static_assert(offsetof(UGameViewportClient, GlobalInteractions) == 0x4c);
static_assert(offsetof(UGameViewportClient, UIController) == 0x5c);
static_assert(offsetof(UGameViewportClient, ViewportConsole) == 0x60);
static_assert(sizeof(UGameViewportClient) == 0x100);
static_assert(offsetof(UGameViewportClient, ShowFlags) == 0x64);
static_assert(offsetof(UGameViewportClient, TitleSafeZone) == 0xac);
static_assert(offsetof(UGameViewportClient, SplitscreenType) == 0xc8);
static_assert(offsetof(UGameViewportClient, SubtitleMinRegion) == 0xcc);
static_assert(offsetof(UGameViewportClient, __HandleInputKey__Delegate) == 0xdc);
static_assert(sizeof(GameViewportClient_eventGetSubtitleRegion_Parms) == 0x14);
static_assert(offsetof(GameViewportClient_eventGetSubtitleRegion_Parms, ReturnValue) == 0x10);
static_assert(sizeof(FSceneViewFamily) == 0x40);
static_assert(offsetof(FSceneViewFamily, GammaCorrection) == 0x3c);
static_assert(offsetof(FSceneViewFamily, ShowFlags) == 0x14);
static_assert(offsetof(FSceneViewFamily, bAllowMotionBlur) == 0x2c);

UGameViewportClient::UGameViewportClient()
	: ShowFlags(MakeRetailShowFlags(RetailDefaultGameShowMask))
{
	bDisplayingUIMouseCursor = FALSE;
	bUIMouseCaptureOverride = FALSE;
}

UBOOL UGameViewportClient::IsFocused(FViewport* InViewport)
{
	return InViewport->HasFocus() || InViewport->HasMouseCapture();
}

UBOOL UGameViewportClient::RequiresUncapturedAxisInput() const
{
	return Viewport && bDisplayingUIMouseCursor && Viewport->HasFocus();
}

void UGameViewportClient::SetDisplayingUIMouseCursor(UBOOL bDisplay)
{
	bDisplayingUIMouseCursor = bDisplay;
}

void UGameViewportClient::SetDropDetail(FLOAT DeltaSeconds)
{
	if (GEngine->Client)
	{
		const FLOAT FrameRate = DeltaSeconds > 0.0f ? 1.0f / DeltaSeconds : 0.0f;
		AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
		const FLOAT Desired = GEngine->Client->MinDesiredFrameRate;
		WorldInfo->bDropDetail = FrameRate < Clamp(Desired, 1.0f, 100.0f) && !GIsBenchmarking;
		WorldInfo->bAggressiveLOD = FrameRate < Clamp(Desired - 5.0f, 1.0f, 100.0f) && !GIsBenchmarking;
	}
}

void DrawRetailViewportStats(FViewport* Viewport, FCanvas* Canvas);

static void SetViewportCanvas(UCanvas* Canvas, FSceneView* View, UINT Width, UINT Height)
{
	Canvas->Init();
	Canvas->SizeX = Width;
	Canvas->SizeY = Height;
	Canvas->SceneView = View;
	Canvas->Update();
}

static void DrawUncoveredViewport(FViewport* Viewport, FCanvas* Canvas, const FSceneViewFamily& Family,
	UBOOL bDisableWorldRendering)
{
	UINT MinX = Viewport->GetSizeX();
	UINT MinY = Viewport->GetSizeY();
	UINT MaxX = 0;
	UINT MaxY = 0;
	UINT TotalArea = 0;
	for (INT ViewIndex = 0; ViewIndex < Family.Views.Num(); ++ViewIndex)
	{
		const FSceneView* View = Family.Views(ViewIndex);
		INT X, Y;
		UINT SizeX, SizeY;
		GSystemSettings.UnScaleScreenCoords(X, Y, SizeX, SizeY, View->X, View->Y, View->SizeX, View->SizeY);
		MinX = Min<UINT>(MinX, X);
		MinY = Min<UINT>(MinY, Y);
		MaxX = Max<UINT>(MaxX, X + SizeX);
		MaxY = Max<UINT>(MaxY, Y + SizeY);
		TotalArea += SizeX * SizeY;
	}

	const UINT Width = Viewport->GetSizeX();
	const UINT Height = Viewport->GetSizeY();
	if (!Family.Views.Num() || TotalArea != (MaxX - MinX) * (MaxY - MinY) || bDisableWorldRendering)
	{
		DrawTile(Canvas, 0, 0, Width, Height, 0, 0, 1, 1, FLinearColor::Black, NULL, FALSE);
	}
	else
	{
		if (MinX > 0)
			DrawTile(Canvas, 0, 0, MinX, Height, 0, 0, 1, 1, FLinearColor::Black, NULL, FALSE);
		if (MaxX < Width)
			DrawTile(Canvas, MaxX, 0, Width, Height, 0, 0, 1, 1, FLinearColor::Black, NULL, FALSE);
		if (MinY > 0)
			DrawTile(Canvas, MinX, 0, MaxX, MinY, 0, 0, 1, 1, FLinearColor::Black, NULL, FALSE);
		if (MaxY < Height)
			DrawTile(Canvas, MinX, MaxY, MaxX, Height, 0, 0, 1, 1, FLinearColor::Black, NULL, FALSE);
	}
}

void UGameViewportClient::CloseRequested(FViewport* InViewport)
{
	if (GFullScreenMovie)
	{
		GFullScreenMovie->GameThreadStopMovie(0, FALSE, TRUE);
	}
	GEngine->Client->CloseViewport(Viewport);
	SetViewportFrame(NULL);
}

void UGameViewportClient::Precache()
{
	if (!GIsEditor && GEngine->Client)
	{
		if (UAudioDevice* AudioDevice = GEngine->Client->GetAudioDevice())
		{
			for (TObjectIterator<USoundNodeWave> Wave; Wave; ++Wave)
			{
				AudioDevice->Precache(*Wave);
			}
		}
	}
}

void UGameViewportClient::Draw(FViewport* InViewport, FCanvas* Canvas)
{
	if (GPrecacheNextFrame)
	{
		FSceneViewFamilyContext Family(InViewport, GWorld->Scene, ShowFlags,
			GWorld->GetTimeSeconds(), GWorld->GetDeltaSeconds(), GWorld->GetRealTimeSeconds(),
			NULL, FALSE, FALSE, TRUE, TRUE, 1.0f);
		const FMatrix ViewMatrix(
			FPlane(1.0f / WORLD_MAX, 0, 0, 0),
			FPlane(0, 1.0f / WORLD_MAX, 0, 0),
			FPlane(0, 0, 1.0f / WORLD_MAX, 0),
			FPlane(0.5f, 0.5f, 0.5f, 1.0f));
		Family.Views.AddItem(new FSceneView(&Family, NULL, INDEX_NONE, NULL, NULL, NULL, NULL,
			NULL, NULL, 0, 0, 1, 1, ViewMatrix, FMatrix::Identity, FLinearColor::Black,
			FLinearColor(0, 0, 0, 0), FLinearColor::White, TArray<FPrimitiveSceneInfo*>()));
		BeginRenderingViewFamily(Canvas, &Family);
		GPrecacheNextFrame = FALSE;
	}

	static const FName CanvasName(TEXT("CanvasObject"));
	UCanvas* CanvasObject = FindObject<UCanvas>(UObject::GetTransientPackage(), TEXT("CanvasObject"));
	if (!CanvasObject)
	{
		CanvasObject = ConstructObject<UCanvas>(UCanvas::StaticClass(), UObject::GetTransientPackage(), CanvasName);
		CanvasObject->AddToRoot();
	}
	CanvasObject->Canvas = Canvas;

	TArray<TArray<FString> >* const ShadowStats = GWorld->bDumpDynamicShadowStats ? &GWorld->DynamicShadowStats : NULL;
	if (ShadowStats)
	{
		ShadowStats->Empty();
	}

	UBOOL bUIDisableWorldRendering = FALSE;
	if (const UGameUISceneClient* SceneClient = UUIRoot::GetSceneClient())
	{
		for (INT Index = 0; Index < SceneClient->ActiveScenes.Num(); ++Index)
		{
			bUIDisableWorldRendering |= SceneClient->ActiveScenes(Index)->bDisableWorldRendering;
		}
	}
	FCanvasScene* const UIPrimitiveScene = UIController->HasUIPrimitives() ? UIController->GetUIPrimitiveScene() : NULL;
	const UBOOL bHasUIPrimitives = UIPrimitiveScene && UIPrimitiveScene->GetPrimitiveCount() > 0;

	FSceneViewFamilyContext Family(InViewport, GWorld->Scene, ShowFlags,
		GWorld->GetTimeSeconds(), GWorld->GetDeltaSeconds(), GWorld->GetRealTimeSeconds(),
		ShadowStats, TRUE, FALSE, GEngine->bEnableColorClear, !(GTickAndRenderUI && bHasUIPrimitives), 1.0f);

	TMap<INT, FSceneView*> PlayerViews;
	UBOOL bReverbSettingsSet = FALSE;
	for (INT PlayerIndex = 0; PlayerIndex < GEngine->GamePlayers.Num(); ++PlayerIndex)
	{
		ULocalPlayer* Player = GEngine->GamePlayers(PlayerIndex);
		if (!Player->Actor)
			continue;

		FVector ViewLocation;
		FRotator ViewRotation;
		FSceneView* View = Player->CalcSceneView(&Family, ViewLocation, ViewRotation, InViewport);
		if (!View)
			continue;

		Player->LastViewLocation = ViewLocation;
		if (GIsTiledScreenshot)
		{
			InViewport->CalculateTiledScreenshotSettings(View);
		}
		PlayerViews.Set(PlayerIndex, View);

		if (UAudioDevice* AudioDevice = GEngine->Client->GetAudioDevice())
		{
			const FMatrix CameraToWorld = View->ViewMatrix.Inverse();
			FVector Up = CameraToWorld.TransformNormal(FVector(0, 1000, 0));
			FVector Right = CameraToWorld.TransformNormal(FVector(1000, 0, 0));
			FVector Front = Right ^ Up;
			Up.Z = Abs(Up.Z);
			Up.Normalize();
			Right.Normalize();
			Front.Normalize();
			const APawn* Pawn = Player->Actor->Pawn;
			AudioDevice->SetListener(PlayerIndex, ViewLocation, Up, Right, Front, Pawn ? Pawn->Velocity : FVector::ZeroVector);

			if (!bReverbSettingsSet)
			{
				FReverbSettings Settings;
				GWorld->GetWorldInfo()->GetReverbSettings(ViewLocation, TRUE, &Settings);
				AudioDevice->SetReverbSettings(Settings);
				bReverbSettingsSet = TRUE;
			}
		}

		if (!bDisableWorldRendering && !bUIDisableWorldRendering)
		{
			SetViewportCanvas(CanvasObject, View, appTrunc(View->SizeX), appTrunc(View->SizeY));
			Canvas->PushAbsoluteTransform(FTranslationMatrix(FVector(View->X, View->Y, 0)));
			Player->Actor->eventPreRender(CanvasObject);
			Canvas->PopTransform();
		}

		GStreamingManager->AddViewInformation(View->ViewOrigin, View->SizeX, View->SizeX * View->ProjectionMatrix.M[0][0]);
		if (View->Family->Scene && GSystemSettings.SceneCaptureStreamingMultiplier > 0.f)
		{
			View->Family->Scene->AddSceneCaptureViewInformation(GStreamingManager, View);
		}
	}

	GWorld->UpdateLevelStreaming(&Family);
	if (!bDisableWorldRendering && !bUIDisableWorldRendering)
	{
		BeginRenderingViewFamily(Canvas, &Family);
	}

	if (GWorld->LineBatcher && GWorld->LineBatcher->BatchedLines.Num())
	{
		GWorld->LineBatcher->BatchedLines.Empty();
		GWorld->LineBatcher->BatchedPoints.Empty();
		GWorld->LineBatcher->BeginDeferredReattach();
	}

	if (GWorld->bDumpDynamicShadowStats)
	{
		GWorld->bDumpDynamicShadowStats = FALSE;
		if (!GIsEditor)
		{
			for (INT Index = 0; Index < GWorld->DynamicShadowStats.Num(); ++Index)
			{
				const TArray<FString>& Row = GWorld->DynamicShadowStats(Index);
				FString Line;
				for (INT Column = 0; Column < Row.Num(); ++Column)
				{
					Line += Row(Column);
					Line += TEXT(",");
				}
				debugf(TEXT("%s"), *Line);
			}
		}
	}

	if (bHasUIPrimitives)
	{
		FSceneViewFamilyContext UIFamily(InViewport, UIPrimitiveScene, ShowFlags,
			GWorld->GetTimeSeconds(), GWorld->GetDeltaSeconds(), GWorld->GetRealTimeSeconds(),
			NULL, TRUE, FALSE, FALSE, TRUE, 1.0f);
		UIPrimitiveScene->AddView(UIFamily, FVector2D(0, 0), FVector2D(1, 1), InViewport, FALSE, FALSE);
		BeginRenderingViewFamily(Canvas, &UIFamily);
	}

	if (GTickAndRenderUI)
	{
		for (INT PlayerIndex = 0; PlayerIndex < GEngine->GamePlayers.Num(); ++PlayerIndex)
		{
			ULocalPlayer* Player = GEngine->GamePlayers(PlayerIndex);
			FSceneView* View = PlayerViews.FindRef(PlayerIndex);
			if (!Player->Actor || !View)
				continue;

			INT X, Y;
			UINT SizeX, SizeY;
			GSystemSettings.UnScaleScreenCoords(X, Y, SizeX, SizeY, View->X, View->Y, View->SizeX, View->SizeY);
			SetViewportCanvas(CanvasObject, View, SizeX, SizeY);
			Canvas->PushAbsoluteTransform(FTranslationMatrix(FVector(X, Y, 0)));
			if (Player->Actor->myHUD)
			{
				Player->Actor->myHUD->Canvas = CanvasObject;
				Player->Actor->myHUD->eventPostRender();
				Player->Actor->myHUD->Canvas = NULL;
			}
			Canvas->PopTransform();

			if (PlayerIndex == 0 && !GWorld->IsPaused())
			{
				FVector2D Min(0, 0), Max(1, 1);
				eventGetSubtitleRegion(Min, Max);
				const FRenderTarget* Target = Canvas->GetRenderTarget();
				const UINT Width = Target->GetSizeX();
				const FLOAT SubtitleHeightPerPixel = 0.56249994f;
				const UINT SubtitleHeight = appTrunc(Width * SubtitleHeightPerPixel);
				const UINT YOffset = (Target->GetSizeY() - SubtitleHeight) / 2;
				FIntRect SubtitleRegion(appTrunc(Width * Min.X), appTrunc(YOffset + SubtitleHeight * Min.Y),
					appTrunc(Width * Max.X), appTrunc(YOffset + SubtitleHeight * Max.Y));
				FSubtitleManager::GetSubtitleManager()->DisplaySubtitles(Canvas, SubtitleRegion);
			}
		}

		SetViewportCanvas(CanvasObject, NULL, InViewport->GetSizeX(), InViewport->GetSizeY());
		UIController->Render(Canvas);
		eventPostRender(CanvasObject);
	}

	DrawUncoveredViewport(InViewport, Canvas, Family, bDisableWorldRendering);
	DrawRetailViewportStats(InViewport, Canvas);

	if (GIsDumpingMovie || GScreenShotRequest)
	{
		Canvas->Flush();
		TArray<FColor> Bitmap;
		if (InViewport->ReadPixels(Bitmap))
		{
			GFileManager->MakeDirectory(*appScreenShotDir(), TRUE);
			const FString Name = GIsDumpingMovie ? TEXT("MovieFrame") :
				(GScreenShotName.Len() ? GScreenShotName : TEXT("ScreenShot"));
			const FString Filename = appScreenShotDir() * Name;
			appCreateBitmap(*Filename, InViewport->GetSizeX(), InViewport->GetSizeY(), Bitmap.GetData(), GFileManager);
		}
		GScreenShotRequest = FALSE;
	}
}
#endif

void UGameViewportClient::DetachViewportClient()
{
	eventGameSessionEnded();

	if (UIController)
	{
		UIController->TearDownUI();
	}

	UIController = NULL;
	ViewportConsole = NULL;
	RemoveFromRoot();
}

void UGameViewportClient::Tick( FLOAT DeltaTime )
{
	eventTick(DeltaTime);

	for (INT Index = 0; Index < GlobalInteractions.Num(); ++Index)
	{
		GlobalInteractions(Index)->Tick(DeltaTime);
	}
#if UE3_RETAIL_TD
	bDisplayingUIMouseCursor = FALSE;
#endif
}

void UGameViewportClient::SetViewportFrame( FViewportFrame* InViewportFrame )
{
	ViewportFrame = InViewportFrame;
	SetViewport(ViewportFrame ? ViewportFrame->GetViewport() : NULL);
}

void UGameViewportClient::SetViewport( FViewport* InViewport )
{
	FViewport* PreviousViewport = Viewport;
	Viewport = InViewport;

	if (!PreviousViewport && Viewport)
	{
		eventLayoutPlayers();
	}

	if (UIController)
	{
		UIController->SceneClient->SetRenderViewport(Viewport);
	}

#if WITH_GFx
	if (ScaleformInteraction)
	{
		ScaleformInteraction->SetRenderViewport(InViewport);
	}
#endif
}

void UGameViewportClient::GetViewportSize( FVector2D& out_ViewportSize )
{
	if (Viewport)
	{
		out_ViewportSize.X = Viewport->GetSizeX();
		out_ViewportSize.Y = Viewport->GetSizeY();
	}
}

UBOOL UGameViewportClient::IsFullScreenViewport()
{
	return Viewport->IsFullscreen();
}

FString UGameViewportClient::ConsoleCommand(const FString& Command)
{
	FString TruncatedCommand = Command.Left(1000);
	FConsoleOutputDevice ConsoleOut(ViewportConsole);
	Exec(*TruncatedCommand,ConsoleOut);
	return *ConsoleOut;
}

void FConsoleOutputDevice::Serialize(const TCHAR* Text,EName Event)
{
	FStringOutputDevice::Serialize(Text,Event);
	FStringOutputDevice::Serialize(TEXT("\n"),Event);
	GLog->Serialize(Text,Event);

	if( Console != NULL )
	{
		Console->eventOutputText(Text);
	}
}
