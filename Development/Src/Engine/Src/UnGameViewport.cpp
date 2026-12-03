#include "EnginePrivate.h"
#include "EngineUtils.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"
#if WITH_GFx
#include "GFxUIClasses.h"
#endif

#if UE3_RETAIL_TD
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
