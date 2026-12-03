#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"

IMPLEMENT_CLASS(UUIRoot);
IMPLEMENT_CLASS(UInteraction);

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
