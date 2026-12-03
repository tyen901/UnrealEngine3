#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"

IMPLEMENT_CLASS(UPlayerManagerInteraction);

#if UE3_RETAIL_TD
static_assert(sizeof(UPlayerManagerInteraction) == 0x6c);
static_assert(sizeof(UPlayerManagerInteraction) == sizeof(UInteraction));
static_assert(offsetof(APlayerController, Interactions) == 0x448);
#endif

UBOOL UPlayerManagerInteraction::InputKey(INT ControllerId,FName Key,EInputEvent Event,FLOAT AmountDepressed,UBOOL bGamepad)
{
	UBOOL bResult = FALSE;

	INT PlayerIndex = UUIInteraction::GetPlayerIndex(ControllerId);
	if ( GEngine->GamePlayers.IsValidIndex(PlayerIndex) )
	{
		ULocalPlayer* TargetPlayer = GEngine->GamePlayers(PlayerIndex);
		if ( TargetPlayer != NULL && TargetPlayer->Actor != NULL )
		{
			APlayerController* PC = TargetPlayer->Actor;
			for ( INT InteractionIndex = 0; !bResult && InteractionIndex < PC->Interactions.Num(); InteractionIndex++ )
			{
				UInteraction* PlayerInteraction = PC->Interactions(InteractionIndex);
				if ( OBJ_DELEGATE_IS_SET(PlayerInteraction,OnReceivedNativeInputKey) )
				{
					bResult = PlayerInteraction->delegateOnReceivedNativeInputKey(ControllerId, Key, Event, AmountDepressed, bGamepad);
				}

				bResult = bResult || PlayerInteraction->InputKey(ControllerId, Key, Event, AmountDepressed, bGamepad);
			}
		}
	}

	return bResult;
}

UBOOL UPlayerManagerInteraction::InputAxis( INT ControllerId, FName Key, FLOAT Delta, FLOAT DeltaTime, UBOOL bGamepad )
{
	UBOOL bResult = FALSE;

	INT PlayerIndex = UUIInteraction::GetPlayerIndex(ControllerId);
	if ( GEngine->GamePlayers.IsValidIndex(PlayerIndex) )
	{
		ULocalPlayer* TargetPlayer = GEngine->GamePlayers(PlayerIndex);
		if ( TargetPlayer != NULL && TargetPlayer->Actor != NULL )
		{
			APlayerController* PC = TargetPlayer->Actor;
			for ( INT InteractionIndex = 0; !bResult && InteractionIndex < PC->Interactions.Num(); InteractionIndex++ )
			{
				UInteraction* PlayerInteraction = PC->Interactions(InteractionIndex);
				if ( OBJ_DELEGATE_IS_SET(PlayerInteraction,OnReceivedNativeInputAxis) )
				{
					bResult = PlayerInteraction->delegateOnReceivedNativeInputAxis(ControllerId, Key, Delta, DeltaTime, bGamepad);
				}

				bResult = bResult || PlayerInteraction->InputAxis(ControllerId, Key, Delta, DeltaTime, bGamepad);
			}
		}
	}

	return bResult;
}

UBOOL UPlayerManagerInteraction::InputChar( INT ControllerId, TCHAR Character )
{
	UBOOL bResult = FALSE;

	INT PlayerIndex = UUIInteraction::GetPlayerIndex(ControllerId);
	if ( GEngine->GamePlayers.IsValidIndex(PlayerIndex) )
	{
		ULocalPlayer* TargetPlayer = GEngine->GamePlayers(PlayerIndex);
		if ( TargetPlayer != NULL && TargetPlayer->Actor != NULL )
		{
			APlayerController* PC = TargetPlayer->Actor;
			for ( INT InteractionIndex = 0; !bResult && InteractionIndex < PC->Interactions.Num(); InteractionIndex++ )
			{
				UInteraction* PlayerInteraction = PC->Interactions(InteractionIndex);
				if ( OBJ_DELEGATE_IS_SET(PlayerInteraction,OnReceivedNativeInputChar) )
				{
					TCHAR CharString[2] = { Character, 0 };
					bResult = PlayerInteraction->delegateOnReceivedNativeInputChar(ControllerId, CharString);
				}

				bResult = bResult || PlayerInteraction->InputChar(ControllerId, Character);
			}
		}
	}

	return bResult;
}
