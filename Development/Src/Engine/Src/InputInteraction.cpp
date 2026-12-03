#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"

IMPLEMENT_CLASS(UUIRoot);
IMPLEMENT_CLASS(UInteraction);

#if UE3_RETAIL_TD
static_assert(sizeof(UUIRoot) == 0x3c);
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
