/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineDecalClasses.h"

IMPLEMENT_CLASS(ADecalManager);

#if UE3_RETAIL_TD
#include "UnCoreNative.h"

#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(ADecalManager) == 0x1e8);
static_assert(offsetof(ADecalManager, ActiveDecals) == 0x1dc);
static_assert(sizeof(FActiveDecalInfo) == 0x8);
#endif

namespace
{
const Native* FindDecalManagerNative(const TCHAR* Name)
{
	static const Native AreDynamicDecalsEnabled = static_cast<Native>(&ADecalManager::execAreDynamicDecalsEnabled);
	return appStrcmp(Name, TEXT("intADecalManagerexecAreDynamicDecalsEnabled")) == 0 ? &AreDynamicDecalsEnabled : NULL;
}
}

void InitializeRetailDecalManagerRegistrant(INT& Lookup)
{
	ADecalManager::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindDecalManagerNative);
}
#endif

/** @return whether dynamic decals are enabled */
UBOOL ADecalManager::AreDynamicDecalsEnabled()
{
	return GSystemSettings.bAllowDynamicDecals;
}

void ADecalManager::TickSpecial(FLOAT DeltaTime)
{
	Super::TickSpecial(DeltaTime);

	for (INT i = 0; i < ActiveDecals.Num(); i++)
	{
		FActiveDecalInfo& DecalInfo = ActiveDecals(i); //@warning: will be invalidated by the various Remove() calls below
#if UE3_RETAIL_TD
		if (DecalInfo.Decal == NULL || DecalInfo.Decal->IsPendingKill())
#else
		if (DecalInfo.Decal == NULL || DecalInfo.Decal->HasAnyFlags(RF_PendingKill))
#endif
		{
			ActiveDecals.Remove(i--);
		}
		else if (DecalInfo.Decal->DecalReceivers.Num() == 0)
		{
			// not projecting on anything, so no point in keeping it around
			eventDecalFinished(DecalInfo.Decal);
			ActiveDecals.Remove(i--);
		}
		else
		{
			// update lifetime and remove if it ran out
			DecalInfo.LifetimeRemaining -= DeltaTime;
			if (DecalInfo.LifetimeRemaining <= 0.f)
			{
				eventDecalFinished(DecalInfo.Decal);
				ActiveDecals.Remove(i--);
			}
		}
	}
}
