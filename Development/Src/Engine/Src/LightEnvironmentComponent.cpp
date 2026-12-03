/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#include "EnginePrivate.h"
#include "ScenePrivate.h"

IMPLEMENT_CLASS(ULightEnvironmentComponent);

#if UE3_RETAIL_TD
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(ULightEnvironmentComponent) == 0x60);
static_assert(offsetof(ULightEnvironmentComponent, LastRenderTime) == 0x5c);
#endif

namespace
{
const Native* FindLightEnvironmentComponentNative(const TCHAR* Name)
{
	static const Native SetEnabled = static_cast<Native>(&ULightEnvironmentComponent::execSetEnabled);
	return appStrcmp(Name, TEXT("intULightEnvironmentComponentexecSetEnabled")) == 0 ? &SetEnabled : NULL;
}
}

void InitializeRetailLightEnvironmentComponentRegistrant(INT& Lookup)
{
	ULightEnvironmentComponent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindLightEnvironmentComponentNative);
}
#endif

void ULightEnvironmentComponent::SetEnabled(UBOOL bNewEnabled)
{
#if UE3_RETAIL_TD
	AActor* const LightOwner = GetOwner();
	if (LightOwner)
	{
		LightOwner->ClearComponents();
	}
	bEnabled = bNewEnabled;
	if (LightOwner)
	{
		LightOwner->ConditionalUpdateComponents(FALSE);
	}
#else
	if (bNewEnabled != bEnabled) 
	{
		bEnabled = bNewEnabled;

		// Reattach the primitive components using this light environment with the updated state.
		for (INT ComponentIndex = 0; ComponentIndex < AffectedComponents.Num(); ComponentIndex++)
		{
			if (AffectedComponents(ComponentIndex) && AffectedComponents(ComponentIndex)->IsAttached())
			{
				AffectedComponents(ComponentIndex)->BeginDeferredReattach();
			}
		}

		if (IsAttached())
		{
			// Reattach the light environment so it will update it's internal state.
			BeginDeferredReattach();
		}
	}
#endif
}

void ULightEnvironmentComponent::execSetEnabled(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL(bNewEnabled);
	P_FINISH;
	SetEnabled(bNewEnabled);
}

UBOOL ULightEnvironmentComponent::IsEnabled() const
{
	return bEnabled;
}

#if !UE3_RETAIL_TD
void ULightEnvironmentComponent::AddAffectedComponent(UPrimitiveComponent* NewComponent)
{
	AffectedComponents.AddItem(NewComponent);
}

void ULightEnvironmentComponent::RemoveAffectedComponent(UPrimitiveComponent* OldComponent)
{
	// The order of primitive components using this light environment does not matter
	AffectedComponents.RemoveItemSwap(OldComponent);
}
#endif
