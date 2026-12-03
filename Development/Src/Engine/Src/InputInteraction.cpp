#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"

IMPLEMENT_CLASS(UUIRoot);
IMPLEMENT_CLASS(UInteraction);

#if UE3_RETAIL_TD
static_assert(sizeof(UUIRoot) == 0x3c);
static_assert(sizeof(UInteraction) == 0x6c);
static_assert(sizeof(FUIInputActionAlias) == 0x14);
static_assert(sizeof(FUIInputAliasValue) == 0x0c);
static_assert(offsetof(FUIInputAliasValue, InputAliasName) == 0x04);
static_assert(sizeof(FUIInputAliasMap) == 0x3c);
static_assert(sizeof(FUIInputAliasStateMap) == 0x1c);
static_assert(sizeof(FUIInputAliasClassMap) == 0x94);
static_assert(offsetof(FUIInputAliasClassMap, StateLookupTable) == 0x1c);
static_assert(offsetof(FUIInputAliasClassMap, StateReverseLookupTable) == 0x58);
static_assert(sizeof(FUIKeyRepeatData) == 0x10);
static_assert(sizeof(FUIAxisEmulationData) == 0x14);
static_assert(sizeof(UUIInteraction) == 0x1a8);
static_assert(offsetof(UUIInteraction, SceneClientClass) == 0x74);
static_assert(offsetof(UUIInteraction, UISoundCueNames) == 0x88);
static_assert(offsetof(UUIInteraction, UIInputConfig) == 0xa4);
static_assert(offsetof(UUIInteraction, WidgetInputAliasLookupTable) == 0xa8);
static_assert(offsetof(UUIInteraction, AxisEmulationDefinitions) == 0x118);
static_assert(offsetof(UUIInteraction, AxisInputEmulation) == 0x154);
static_assert(offsetof(UUIInteraction, CanvasScene) == 0x1a4);

const FUIInputAliasClassMap* UUIInteraction::FindInputAliasMap(UClass* WidgetClass) const
{
	FUIInputAliasClassMap* const* Found = WidgetInputAliasLookupTable.Find(WidgetClass);
	return Found ? *Found : NULL;
}

namespace UE3::RetailEngine
{
const TArray<FName>& GetUISoundCueNames(const UUIInteraction& Controller)
{
	return Controller.UISoundCueNames;
}
}
#endif

UClass* UUIRoot::GetUIControllerClass()
{
	UClass* GameViewportClass = GEngine->GameViewportClientClass;
#if !UE3_RETAIL_TD
	check(GameViewportClass);
#endif
	UGameViewportClient* DefaultGameViewport = GameViewportClass->GetDefaultObject<UGameViewportClient>();
	if (!DefaultGameViewport)
	{
		DefaultGameViewport = UGameViewportClient::StaticClass()->GetDefaultObject<UGameViewportClient>();
	}
#if !UE3_RETAIL_TD
	check(DefaultGameViewport);
#endif
	return DefaultGameViewport->UIControllerClass;
}

UUIInteraction* UUIRoot::GetDefaultUIController()
{
	UClass* UIControllerClass = GetUIControllerClass();
#if !UE3_RETAIL_TD
	check(UIControllerClass);
#endif
	UUIInteraction* Controller = UIControllerClass->GetDefaultObject<UUIInteraction>();
	if (!Controller)
	{
		Controller = UUIInteraction::StaticClass()->GetDefaultObject<UUIInteraction>();
	}
#if !UE3_RETAIL_TD
	check(Controller);
#endif
	return Controller;
}

UUIInteraction* UUIRoot::GetCurrentUIController()
{
	return GEngine && GEngine->GameViewport ? GEngine->GameViewport->UIController : NULL;
}

void UUIRoot::execGetCurrentUIController(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*(UUIInteraction**)Result = GetCurrentUIController();
}

/**
 * Retrieves the ControllerId for the player specified.
 *
 * @param	PlayerIndex		the index [into the Engine.GamePlayers array] for the player to retrieve the ControllerId for
 *
 * @return	the ControllerId for the player at the specified index in the GamePlayers array, or INDEX_NONE if the index is invalid
 */
INT UUIInteraction::GetPlayerControllerId( INT PlayerIndex )
{
	INT Result = INDEX_NONE;

	if ( GEngine != NULL && GEngine->GamePlayers.IsValidIndex(PlayerIndex) )
	{
		Result = GEngine->GamePlayers(PlayerIndex)->ControllerId;
	}

	return Result;
}

UInteraction::UInteraction()
{
#if defined(UE3_RETAIL_TD)
	if (!HasAnyFlags(RF_ClassDefaultObject))
#endif
	{
		InitExecution();
	}
}

void UInteraction::Init()
{
#if defined(UE3_RETAIL_TD)
	delegateOnInitialize();
#endif
}

#if defined(UE3_RETAIL_TD)
#include "UnCoreNative.h"

namespace
{
	const Native* FindInteractionNative(const TCHAR* Name)
	{
		if (appStrcmp(Name, TEXT("intUInteractionexecInit")) == 0)
		{
			static const Native Init = static_cast<Native>(&UInteraction::execInit);
			return &Init;
		}
		return nullptr;
	}
}

void InitializeRetailInteractionRegistrant(INT& Lookup)
{
	UInteraction::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindInteractionNative);
}
#endif
