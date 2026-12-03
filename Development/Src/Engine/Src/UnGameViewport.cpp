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
