#include "EnginePrivate.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP) && PLATFORM_32BITS
static_assert(sizeof(GameInfo_eventLogin_Parms) == 0x28);
static_assert(offsetof(GameInfo_eventLogin_Parms, ErrorMessage) == 0x18);
#endif

APlayerController* UWorld::SpawnPlayActor(UPlayer* Player, ENetRole RemoteRole, const FURL& URL,
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	const FUniqueNetId& UniqueId,
#endif
	FString& Error, BYTE InNetPlayerIndex)
{
	Error = TEXT("");

	// Make the option string.
	FString Options;
	for (INT i = 0; i < URL.Op.Num(); i++)
	{
		Options += TEXT('?');
		Options += URL.Op(i);
	}

	// Tell UnrealScript to log in.
	APlayerController* Actor = GetGameInfo()->eventLogin(*URL.Portal, Options,
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		UniqueId,
#endif
		Error);
	if (Actor == NULL)
	{
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		debugf( NAME_Warning, TEXT("Login failed: %s"), *Error);
#endif
		return NULL;
	}

	// Possess the newly-spawned player.
	Actor->NetPlayerIndex = InNetPlayerIndex;
	Actor->SetPlayer(Player);
	Actor->Role = ROLE_Authority;
	Actor->RemoteRole = RemoteRole;
	GetGameInfo()->eventPostLogin(Actor);

	return Actor;
}
