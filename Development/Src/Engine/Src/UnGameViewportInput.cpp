#include "EnginePrivate.h"

#if UE3_RETAIL_TD
#include "EngineUserInterfaceClasses.h"
#include "FullScreenMovie.h"

UBOOL UGameViewportClient::InputKey(FViewport* InViewport, INT ControllerId, FName Key,
	EInputEvent EventType, FLOAT AmountDepressed, UBOOL bGamepad)
{
	if (GFullScreenMovie && GFullScreenMovie->GameThreadIsMoviePlaying(TEXT(""))
		&& GFullScreenMovie->InputKey(InViewport, ControllerId, Key, EventType, AmountDepressed, bGamepad))
	{
		return TRUE;
	}

	if (DELEGATE_IS_SET(HandleInputKey) && delegateHandleInputKey(ControllerId, Key, EventType, AmountDepressed, bGamepad))
	{
		return TRUE;
	}

	for (INT Index = 0; Index < GlobalInteractions.Num(); ++Index)
	{
		UInteraction* Interaction = GlobalInteractions(Index);
		if ((OBJ_DELEGATE_IS_SET(Interaction, OnReceivedNativeInputKey)
				&& Interaction->delegateOnReceivedNativeInputKey(ControllerId, Key, EventType, AmountDepressed, bGamepad))
			|| Interaction->InputKey(ControllerId, Key, EventType, AmountDepressed, bGamepad))
		{
			return TRUE;
		}
	}

	return FALSE;
}

UBOOL UGameViewportClient::InputAxis(FViewport* InViewport, INT ControllerId, FName Key,
	FLOAT Delta, FLOAT DeltaTime, UBOOL bGamepad)
{
	if (DELEGATE_IS_SET(HandleInputAxis) && delegateHandleInputAxis(ControllerId, Key, Delta, DeltaTime, bGamepad))
	{
		return TRUE;
	}

	for (INT Index = 0; Index < GlobalInteractions.Num(); ++Index)
	{
		UInteraction* Interaction = GlobalInteractions(Index);
		if ((OBJ_DELEGATE_IS_SET(Interaction, OnReceivedNativeInputAxis)
				&& Interaction->delegateOnReceivedNativeInputAxis(ControllerId, Key, Delta, DeltaTime, bGamepad))
			|| Interaction->InputAxis(ControllerId, Key, Delta, DeltaTime, bGamepad))
		{
			return TRUE;
		}
	}

	return FALSE;
}

UBOOL UGameViewportClient::InputChar(FViewport* InViewport, INT ControllerId, TCHAR Character)
{
	FString Unicode;
	Unicode += Character;

	if (DELEGATE_IS_SET(HandleInputChar) && delegateHandleInputChar(ControllerId, Unicode))
	{
		return TRUE;
	}

	for (INT Index = 0; Index < GlobalInteractions.Num(); ++Index)
	{
		UInteraction* Interaction = GlobalInteractions(Index);
		if ((OBJ_DELEGATE_IS_SET(Interaction, OnReceivedNativeInputChar)
				&& Interaction->delegateOnReceivedNativeInputChar(ControllerId, Unicode))
			|| Interaction->InputChar(ControllerId, Character))
		{
			return TRUE;
		}
	}

	return FALSE;
}

EMouseCursor UGameViewportClient::GetCursor(FViewport* InViewport, INT X, INT Y)
{
	const UBOOL bMoviePlaying = GFullScreenMovie && GFullScreenMovie->GameThreadIsMoviePlaying(TEXT(""));

	POINT ScreenPosition = { X, Y };
	RECT WindowBounds;
	const HWND Window = static_cast<HWND>(InViewport->GetWindow());
	ClientToScreen(Window, &ScreenPosition);
	GetWindowRect(Window, &WindowBounds);
	const UBOOL bOverTitleBar = Y < 0 &&
		ScreenPosition.x >= WindowBounds.left && ScreenPosition.x <= WindowBounds.right &&
		ScreenPosition.y >= WindowBounds.top && ScreenPosition.y <= WindowBounds.bottom;
	return (!bDisplayingUIMouseCursor && bMoviePlaying) || (!InViewport->IsFullscreen() && bOverTitleBar)
		? MC_Arrow : MC_None;
}

UBOOL UGameViewportClient::IsKeyboardAvailable(INT ControllerId) const
{
	return !Viewport || Viewport->IsKeyboardAvailable(ControllerId);
}

UBOOL UGameViewportClient::IsMouseAvailable(INT ControllerId) const
{
	return !Viewport || Viewport->IsMouseAvailable(ControllerId);
}

UForceFeedbackManager* UGameViewportClient::GetForceFeedbackManager(INT ControllerId)
{
	for (INT Index = 0; Index < GEngine->GamePlayers.Num(); ++Index)
	{
		const ULocalPlayer* Player = GEngine->GamePlayers(Index);
		if (Player->ViewportClient == this && Player->ControllerId == ControllerId)
		{
			return Player->Actor ? Player->Actor->ForceFeedbackManager : NULL;
		}
	}

	return NULL;
}
#endif
