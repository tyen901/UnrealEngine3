/*=============================================================================
	UnActorNative.cpp: Native script bindings for the retail Actor class.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnCoreNative.h"

static_assert(sizeof(AActor) == 0x1c0);

namespace
{
const Native* FindActorNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Callback;
	} Entries[] = {
#define RETAIL_ACTOR_NATIVE(Function) { TEXT("intAActor" #Function), static_cast<Native>(&AActor::Function) }
		RETAIL_ACTOR_NATIVE(execGetPackageGuid),
		RETAIL_ACTOR_NATIVE(execNativePostRenderFor),
		RETAIL_ACTOR_NATIVE(execSetHUDLocation),
		RETAIL_ACTOR_NATIVE(execGetTargetLocation),
		RETAIL_ACTOR_NATIVE(execGetTeamNum),
		RETAIL_ACTOR_NATIVE(execIsPlayerOwned),
		RETAIL_ACTOR_NATIVE(execSetNetUpdateTime),
		RETAIL_ACTOR_NATIVE(execGetGravityZ),
		RETAIL_ACTOR_NATIVE(execLocalPlayerControllers),
		RETAIL_ACTOR_NATIVE(execAllOwnedComponents),
		RETAIL_ACTOR_NATIVE(execComponentList),
		RETAIL_ACTOR_NATIVE(execOverlappingActors),
		RETAIL_ACTOR_NATIVE(execCollidingActors),
		RETAIL_ACTOR_NATIVE(execVisibleCollidingActors),
		RETAIL_ACTOR_NATIVE(execVisibleActors),
		RETAIL_ACTOR_NATIVE(execTraceActors),
		RETAIL_ACTOR_NATIVE(execTouchingActors),
		RETAIL_ACTOR_NATIVE(execBasedActors),
		RETAIL_ACTOR_NATIVE(execChildActors),
		RETAIL_ACTOR_NATIVE(execDynamicActors),
		RETAIL_ACTOR_NATIVE(execAllActors),
		RETAIL_ACTOR_NATIVE(execGetURLMap),
		RETAIL_ACTOR_NATIVE(execGetDestination),
		RETAIL_ACTOR_NATIVE(execSuggestTossVelocity),
		RETAIL_ACTOR_NATIVE(execPlayerCanSeeMe),
		RETAIL_ACTOR_NATIVE(execMakeNoise),
		RETAIL_ACTOR_NATIVE(execPlaySound),
		RETAIL_ACTOR_NATIVE(execCreateAudioComponent),
		RETAIL_ACTOR_NATIVE(execGetTimerRate),
		RETAIL_ACTOR_NATIVE(execGetTimerCount),
		RETAIL_ACTOR_NATIVE(execIsTimerActive),
		RETAIL_ACTOR_NATIVE(execClearTimer),
		RETAIL_ACTOR_NATIVE(execSetTimer),
		RETAIL_ACTOR_NATIVE(execDestroy),
		RETAIL_ACTOR_NATIVE(execSpawn),
		RETAIL_ACTOR_NATIVE(execGetBoundingCylinder),
		RETAIL_ACTOR_NATIVE(execGetComponentsBoundingBox),
		RETAIL_ACTOR_NATIVE(execIsOverlapping),
		RETAIL_ACTOR_NATIVE(execContainsPoint),
		RETAIL_ACTOR_NATIVE(execFindSpot),
		RETAIL_ACTOR_NATIVE(execFastTrace),
		RETAIL_ACTOR_NATIVE(execPointCheckComponent),
		RETAIL_ACTOR_NATIVE(execTraceComponent),
		RETAIL_ACTOR_NATIVE(execTrace),
		RETAIL_ACTOR_NATIVE(execClampRotation),
		RETAIL_ACTOR_NATIVE(execSetTickGroup),
		RETAIL_ACTOR_NATIVE(execDetachComponent),
		RETAIL_ACTOR_NATIVE(execAttachComponent),
		RETAIL_ACTOR_NATIVE(execUnClock),
		RETAIL_ACTOR_NATIVE(execClock),
		RETAIL_ACTOR_NATIVE(execSetPhysics),
		RETAIL_ACTOR_NATIVE(execSetOnlyOwnerSee),
		RETAIL_ACTOR_NATIVE(execSetHidden),
		RETAIL_ACTOR_NATIVE(execChartData),
		RETAIL_ACTOR_NATIVE(execDrawDebugArc),
		RETAIL_ACTOR_NATIVE(execDrawDebugCone),
		RETAIL_ACTOR_NATIVE(execDrawDebugCylinder),
		RETAIL_ACTOR_NATIVE(execDrawDebugSphereTime),
		RETAIL_ACTOR_NATIVE(execDrawDebugSphere),
		RETAIL_ACTOR_NATIVE(execDrawDebugCoordinateSystem),
		RETAIL_ACTOR_NATIVE(execDrawDebugBox),
		RETAIL_ACTOR_NATIVE(execDrawDebugBoxTime),
		RETAIL_ACTOR_NATIVE(execDrawDebugLineTime),
		RETAIL_ACTOR_NATIVE(execDrawDebugLine),
		RETAIL_ACTOR_NATIVE(execFlushPersistentDebugLines),
		RETAIL_ACTOR_NATIVE(execSetForcedInitialReplicatedProperty),
		RETAIL_ACTOR_NATIVE(execIsOwnedBy),
		RETAIL_ACTOR_NATIVE(execGetBaseMost),
		RETAIL_ACTOR_NATIVE(execIsBasedOn),
		RETAIL_ACTOR_NATIVE(execFindBase),
		RETAIL_ACTOR_NATIVE(execSetOwner),
		RETAIL_ACTOR_NATIVE(execSetBase),
		RETAIL_ACTOR_NATIVE(execGetTerminalVelocity),
		RETAIL_ACTOR_NATIVE(execAutonomousPhysics),
		RETAIL_ACTOR_NATIVE(execMoveSmooth),
		RETAIL_ACTOR_NATIVE(execSetHardAttach),
		RETAIL_ACTOR_NATIVE(execSetRelativeLocation),
		RETAIL_ACTOR_NATIVE(execSetRelativeRotation),
		RETAIL_ACTOR_NATIVE(execSetZone),
		RETAIL_ACTOR_NATIVE(execMovingWhichWay),
		RETAIL_ACTOR_NATIVE(execSetRotation),
		RETAIL_ACTOR_NATIVE(execSetLocation),
		RETAIL_ACTOR_NATIVE(execMove),
		RETAIL_ACTOR_NATIVE(execSetDrawScale3D),
		RETAIL_ACTOR_NATIVE(execSetDrawScale),
		RETAIL_ACTOR_NATIVE(execSetCollisionType),
		RETAIL_ACTOR_NATIVE(execSetCollisionSize),
		RETAIL_ACTOR_NATIVE(execSetCollision),
		RETAIL_ACTOR_NATIVE(execFinishAnim),
		RETAIL_ACTOR_NATIVE(execSleep),
		RETAIL_ACTOR_NATIVE(execConsoleCommand),
		RETAIL_ACTOR_NATIVE(execForceUpdateComponents),
#undef RETAIL_ACTOR_NATIVE
	};
	static_assert(ARRAY_COUNT(Entries) == 92);
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
			return &Entry.Callback;
	}
	return NULL;
}
}

void InitializeRetailActorRegistrant(INT& Lookup)
{
	AActor::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindActorNative);
}
