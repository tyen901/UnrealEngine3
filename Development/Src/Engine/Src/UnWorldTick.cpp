/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnWorldTick.h"
#include "UnNet.h"
#include "DemoRecording.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineParticleClasses.h"
#include "EngineAIClasses.h"
#include "EngineUserInterfaceClasses.h"

DECLARE_CYCLE_STAT(TEXT("World Tick Time"),STAT_WorldTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Tick Time"),STAT_TickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Kismet Time"),STAT_KismetTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Async Work Wait"),STAT_AsyncWorkWaitTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Async Physics Time"),STAT_PhysicsTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Update Particle Data"),STAT_ParticleManagerUpdateData,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("GC Sweep Time"),STAT_GCSweepTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("GC Mark Time"),STAT_GCMarkTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Post Tick Component Update"),STAT_PostTickComponentUpdate,STATGROUP_Game);

#if STATS
namespace
{
enum
{
	STAT_PostUpdateWorkComponentsTicked = STAT_PawnPhysics + 1,
#if !UE3_RETAIL_TD
	STAT_EffectsUpdateTickTime,
	STAT_EffectsUpdateComponentTickTime,
	STAT_EffectsUpdateWorkActorsTicked,
	STAT_EffectsUpdateWorkComponentsTicked,
#endif
	STAT_WorldTickStatEnd
};
static_assert((DWORD)STAT_WorldTickStatEnd <= (DWORD)STAT_NetFirstStat);

DECLARE_CYCLE_STAT(TEXT("Pre AW Actor Tick"),STAT_PreAsyncTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("During AW Actor Tick"),STAT_DuringAsyncTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Post AW Actor Tick"),STAT_PostAsyncTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Post Update Actor Tick"),STAT_PostUpdateTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Pre AW Comp Tick"),STAT_PreAsyncComponentTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("During AW Comp Tick"),STAT_DuringAsyncComponentTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Post AW Comp Tick"),STAT_PostAsyncComponentTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Post Update Comp Tick"),STAT_PostUpdateComponentTickTime,STATGROUP_Game);

DECLARE_DWORD_COUNTER_STAT(TEXT("Pre AW Actors Ticked"),STAT_PreAsyncActorsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("During AW Actors Ticked"),STAT_DuringAsyncActorsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("Post AW Actors Ticked"),STAT_PostAsyncActorsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("Post UW Actors Ticked"),STAT_PostUpdateWorkActorsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("Pre AW Comps Ticked"),STAT_PreAsyncComponentsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("During AW Comps Ticked"),STAT_DuringAsyncComponentsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("Post AW Comps Ticked"),STAT_PostAsyncComponentsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("Post UW Comps Ticked"),STAT_PostUpdateWorkComponentsTicked,STATGROUP_Game);

struct FTickGroupStats
{
	DWORD ActorTime;
	DWORD ActorCount;
	DWORD ComponentTime;
	DWORD ComponentCount;
};

static_assert(TG_PreAsyncWork == 0 && TG_DuringAsyncWork == 1 &&
	TG_PostAsyncWork == 2 && TG_PostUpdateWork == 3);

#if !UE3_RETAIL_TD
static_assert(TG_EffectsUpdateWork == 4);
DECLARE_CYCLE_STAT(TEXT("Effects Update Actor Tick"),STAT_EffectsUpdateTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Effects Update Comp Tick"),STAT_EffectsUpdateComponentTickTime,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("Effects Update Actors Ticked"),STAT_EffectsUpdateWorkActorsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("Effects Update Comps Ticked"),STAT_EffectsUpdateWorkComponentsTicked,STATGROUP_Game);
#endif

const FTickGroupStats TickGroupStats[] =
{
	{STAT_PreAsyncTickTime, STAT_PreAsyncActorsTicked, STAT_PreAsyncComponentTickTime, STAT_PreAsyncComponentsTicked},
	{STAT_DuringAsyncTickTime, STAT_DuringAsyncActorsTicked, STAT_DuringAsyncComponentTickTime, STAT_DuringAsyncComponentsTicked},
	{STAT_PostAsyncTickTime, STAT_PostAsyncActorsTicked, STAT_PostAsyncComponentTickTime, STAT_PostAsyncComponentsTicked},
	{STAT_PostUpdateTickTime, STAT_PostUpdateWorkActorsTicked, STAT_PostUpdateComponentTickTime, STAT_PostUpdateWorkComponentsTicked},
#if !UE3_RETAIL_TD
	{STAT_EffectsUpdateTickTime, STAT_EffectsUpdateWorkActorsTicked, STAT_EffectsUpdateComponentTickTime, STAT_EffectsUpdateWorkComponentsTicked},
#endif
};
}
#endif

#if !UE3_RETAIL_TD
//@todo hack: Remove this hackiness after we have played with the decrease tick frequency stuff
FVector HACK_PlayerLocation;
#endif

extern FParticleDataManager	GParticleDataManager;
extern UBOOL GShouldLogOutAFrameOfSkelCompTick;
extern UBOOL GShouldLogOutAFrameOfLightEnvTick;
extern UBOOL GShouldLogOutAFrameOfIsOverlapping;
extern UBOOL GShouldLogOutAFrameOfMoveActor;
extern UBOOL GShouldLogOutAFrameOfPhysAssetBoundsUpdate;
extern UBOOL GShouldLogOutAFrameOfComponentUpdates;
extern UBOOL GShouldTraceOutAFrameOfPain;
extern UBOOL GShouldLogOutAFrameOfSkelCompLODs;
extern UBOOL GShouldLogOutAFrameOfSkelMeshLODs;
extern UBOOL GShouldLogOutAFrameOfFaceFXDebug;
extern UBOOL GShouldLogOutAFrameOfFaceFXBones;

/*-----------------------------------------------------------------------------
	FTickableObject implementation.
-----------------------------------------------------------------------------*/

/** Static array of tickable objects */
TArrayNoInit<FTickableObject*> FTickableObject::TickableObjects;

/**
 * Class that holds lists of objects that need deferred ticking
 */
class FDeferredTickList
{
	/**
	 * During async operations list for Actors
	 */
	TArray<AActor*> ActorsDuringAsync;
	/**
	 * During async operations list for ActorComponents
	 */
	TArray<UActorComponent*> ComponentsDuringAsync;
	/**
	 * Post async operations list for Actors
	 */
	TArray<AActor*> ActorsPostAsync;
	/**
	 * Post async operations list for ActorComponents
	 */
	TArray<UActorComponent*> ComponentsPostAsync;
	/**
	 * Post update operations list for Actors
	 */
	TArray<AActor*> ActorsPostUpdate;
	/**
	 * Post update operations list for ActorComponents
	 */
	TArray<UActorComponent*> ComponentsPostUpdate;
#if !UE3_RETAIL_TD
	/**
	 * Effects update operations list for Actors
	 */
	TArray<AActor*> ActorsEffectsUpdate;
	/**
	 * Effects update operations list for ActorComponents
	 */
	TArray<UActorComponent*> ComponentsEffectsUpdate;
#endif

public:
	/**
	 * Default ctor, starts by ticking pre async work
	 */
	FDeferredTickList(void)
	{
	}

	/**
	 * Resets the internal state of the object between Tick()s
	 * NOTE: Uses pre-sized arrays to minimize memory allocations
	 */
	void Reset(void)
	{
		const INT NumActorsPreSize = 500;
		const INT NumComponentsPreSize = NumActorsPreSize * 4;
		// Presize each array with the sizes above. Use the max size in case
		// the number of ticked/deferred actor/components is beyond our expected
		// sizes. This prevents memory thrashing when the expected size is exceeded
		ActorsDuringAsync.Empty(Max<INT>(NumActorsPreSize,ActorsDuringAsync.Num()));
		ComponentsDuringAsync.Empty(Max<INT>(NumComponentsPreSize,ComponentsDuringAsync.Num()));
		ActorsPostAsync.Empty(Max<INT>(NumActorsPreSize,ActorsPostAsync.Num()));
		ComponentsPostAsync.Empty(Max<INT>(NumComponentsPreSize,ComponentsPostAsync.Num()));
		ActorsPostUpdate.Empty(Max<INT>(NumActorsPreSize,ActorsPostUpdate.Num()));
		ComponentsPostUpdate.Empty(Max<INT>(NumComponentsPreSize,ComponentsPostUpdate.Num()));
#if !UE3_RETAIL_TD
		ActorsEffectsUpdate.Empty(Max<INT>(NumActorsPreSize,ActorsEffectsUpdate.Num()));
		ComponentsEffectsUpdate.Empty(Max<INT>(NumComponentsPreSize,ComponentsEffectsUpdate.Num()));
#endif
	}

	/**
	 * Decides whether to defer ticking of this actor. If the actor is
	 * deferred, it is added to the correct list.
	 *
	 * NOTE: This is done externally to actor until we have enough information
	 * about what classes/types of things need to be checked. So for now, it
	 * is here and inlined. If need be, we'll move this to an actor method and
	 * make it virtual, for now speed rules.
	 *
	 * @param Actor the actor to check for deferring ticking
	 *
	 * @return TRUE if the actor was deferred, FALSE if it needs ticking
	 */
	FORCEINLINE UBOOL ConditionalDefer(AActor* Actor)
	{
		UBOOL bDeferred = FALSE;
		// Defer based upon tick group setting
		if (GWorld->TickGroup < TG_DuringAsyncWork &&
			Actor->TickGroup == TG_DuringAsyncWork)
		{
			bDeferred = TRUE;
			ActorsDuringAsync.AddItem(Actor);
		}
		else if (GWorld->TickGroup < TG_PostAsyncWork &&
			Actor->TickGroup == TG_PostAsyncWork)
		{
			bDeferred = TRUE;
			ActorsPostAsync.AddItem(Actor);
		}
		else if (GWorld->TickGroup < TG_PostUpdateWork &&
			Actor->TickGroup == TG_PostUpdateWork)
		{
			bDeferred = TRUE;
			ActorsPostUpdate.AddItem(Actor);
		}
#if !UE3_RETAIL_TD
		else if ((GWorld->TickGroup < TG_EffectsUpdateWork) && (Actor->TickGroup == TG_EffectsUpdateWork))
		{
			bDeferred = TRUE;
			checkf(Actor->IsA(AEmitter::StaticClass()),
				TEXT("Invalid actor type being inserted into the Effect update work group! %s"),
				*(Actor->GetFullName()));
			ActorsEffectsUpdate.AddItem(Actor);
		}
#endif
		return bDeferred;
	}

	/**
	 * Places a newly spawned actor in the post async work list
	 *
	 * @param Actor the actor to check for deferring ticking
	 */
	FORCEINLINE void AddNewlySpawned(AActor* Actor)
	{
		check(GWorld->TickGroup < TG_PostAsyncWork);
		ActorsPostAsync.AddItem(Actor);
		if (Actor->TickGroup == TG_PostAsyncWork)
		{
			ActorsPostAsync.AddItem(Actor);
		}
		else if (Actor->TickGroup == TG_PostUpdateWork)
		{
			ActorsPostUpdate.AddItem(Actor);
		}
#if !UE3_RETAIL_TD
		else if (Actor->TickGroup == TG_EffectsUpdateWork)
		{
			checkf(Actor->IsA(AEmitter::StaticClass()),
				TEXT("Invalid actor type being inserted into the Effect update work group! %s"),
				*(Actor->GetFullName()));
			ActorsEffectsUpdate.AddItem(Actor);
		}
#endif
	}

	/**
	 * Decides whether to defer ticking of this component. If the component is
	 * deferred, it is added to the correct list.
	 *
	 * @param Component the component to check for deferring ticking
	 *
	 * @return TRUE if the component was deferred, FALSE if it needs ticking
	 */
	FORCEINLINE UBOOL ConditionalDefer(UActorComponent* Component)
	{
		UBOOL bDeferred = FALSE;
		// Components are only deferred based upon tick group
		if (GWorld->TickGroup < TG_DuringAsyncWork &&
			Component->TickGroup == TG_DuringAsyncWork)
		{
			bDeferred = TRUE;
			ComponentsDuringAsync.AddItem(Component);
		}
		else if (GWorld->TickGroup < TG_PostAsyncWork &&
			Component->TickGroup == TG_PostAsyncWork)
		{
			bDeferred = TRUE;
			ComponentsPostAsync.AddItem(Component);
		}
		else if (GWorld->TickGroup < TG_PostUpdateWork &&
			Component->TickGroup == TG_PostUpdateWork)
		{
			bDeferred = TRUE;
			ComponentsPostUpdate.AddItem(Component);
		}
#if !UE3_RETAIL_TD
		else if ((GWorld->TickGroup < TG_EffectsUpdateWork) && (Component->TickGroup == TG_EffectsUpdateWork))
		{
			bDeferred = TRUE;
			checkf(Component->IsA(UParticleSystemComponent::StaticClass()),
				TEXT("Invalid component type being inserted into the Effect update work group! %s"),
				*(Component->GetFullName()));
			ComponentsEffectsUpdate.AddItem(Component);
		}
#endif
		return bDeferred;
	}

	/**
	 * Common class for iterating a deferred array of tickable items
	 */
	template<typename CONTAINED_TYPE> class TDeferredArrayIterator
	{
		/**
		 * The current index that we are at
		 */
		INT Index;
		/**
		 * The object array that is being iterated
		 */
		TArray<CONTAINED_TYPE*>& Array;

	protected:
		/**
		 * Used by derived classes to tell it which array to iterate
		 */
		TDeferredArrayIterator(TArray<CONTAINED_TYPE*>& InArray) :
			Index(0),
			Array(InArray)
		{
		}

	public:
		/**
		 * Returns the current object pointed at by the Iterator
		 *
		 * @return	Current object in the array
		 */
		FORCEINLINE CONTAINED_TYPE* operator*(void)
		{
			return Array(Index);
		}

		/**
		 * Returns the current suitable actor pointed at by the Iterator
		 *
		 * @return	Current suitable actor
		 */
		FORCEINLINE CONTAINED_TYPE* operator->(void)
		{
			return Array(Index);
		}

		/**
		 * Returns whether the iterator has reached the end of the array or not
		 *
		 * @return TRUE if iterator points to a suitable item, FALSE if it has reached the end
		 */
		FORCEINLINE operator UBOOL(void)
		{
			return Array.IsValidIndex(Index);
		}

		/**
		 * Updates the index of the iterator
		 */
		FORCEINLINE	void operator++(void)
		{
			++Index;
		}
	};

	/**
	 * Global actor iterator
	 */
	class FGlobalActorIterator :
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		public FDynamicActorIterator
#else
		public FTickableActorIterator
#endif
	{
	public:
		/**
		 * Ctor to meet the interface. Ignores the parameter
		 */
		FGlobalActorIterator(FDeferredTickList&)
		{
		}
	};

	/**
	 * Iterator for actors in the during async group
	 */
	class FActorDuringAsyncWorkIterator :
		public TDeferredArrayIterator<AActor>
	{
	public:
		/**
		 * Passes the during async work list to the base iterator
		 */
		FActorDuringAsyncWorkIterator(FDeferredTickList& List) :
			TDeferredArrayIterator<AActor>(List.ActorsDuringAsync)
		{
		}
	};

	/**
	 * Iterator for actors in the post async group
	 */
	class FActorPostAsyncWorkIterator :
		public TDeferredArrayIterator<AActor>
	{
	public:
		/**
		 * Passes the post async work list to the base iterator
		 */
		FActorPostAsyncWorkIterator(FDeferredTickList& List) :
			TDeferredArrayIterator<AActor>(List.ActorsPostAsync)
		{
		}
	};

	/**
	 * Iterator for actors in the post update group
	 */
	class FActorPostUpdateWorkIterator :
		public TDeferredArrayIterator<AActor>
	{
	public:
		/**
		 * Passes the post update work list to the base iterator
		 */
		FActorPostUpdateWorkIterator(FDeferredTickList& List) :
			TDeferredArrayIterator<AActor>(List.ActorsPostUpdate)
		{
		}
	};

#if !UE3_RETAIL_TD
	/**
	 * Iterator for actors in the effects update group
	 */
	class FActorEffectsUpdateWorkIterator :
		public TDeferredArrayIterator<AActor>
	{
	public:
		/**
		 * Passes the post update work list to the base iterator
		 */
		FActorEffectsUpdateWorkIterator(FDeferredTickList& List) :
			TDeferredArrayIterator<AActor>(List.ActorsEffectsUpdate)
		{
		}
	};

#endif
	/**
	 * Iterator for deferred components. Handles ticking during the async work
	 */
	class FComponentDuringAsyncWorkIterator :
		public TDeferredArrayIterator<UActorComponent>
	{
	public:
		/**
		 * Passes the during async work list to the base iterator
		 */
		FComponentDuringAsyncWorkIterator(FDeferredTickList& List) :
			TDeferredArrayIterator<UActorComponent>(List.ComponentsDuringAsync)
		{
		}
	};

	/**
	 * Iterator for deferred components. Handles ticking after the async work
	 */
	class FComponentPostAsyncWorkIterator :
		public TDeferredArrayIterator<UActorComponent>
	{
	public:
		/**
		 * Passes the during async work list to the base iterator
		 */
		FComponentPostAsyncWorkIterator(FDeferredTickList& List) :
			TDeferredArrayIterator<UActorComponent>(List.ComponentsPostAsync)
		{
		}
	};

	/**
	 * Iterator for deferred components. Handles ticking after the update work
	 */
	class FComponentPostUpdateWorkIterator :
		public TDeferredArrayIterator<UActorComponent>
	{
	public:
		/**
		 * Passes the during update work list to the base iterator
		 */
		FComponentPostUpdateWorkIterator(FDeferredTickList& List) :
			TDeferredArrayIterator<UActorComponent>(List.ComponentsPostUpdate)
		{
		}
	};

#if !UE3_RETAIL_TD
	/**
	 * Iterator for deferred components. Handles ticking after the update work
	 */
	class FComponentEffectsUpdateWorkIterator :
		public TDeferredArrayIterator<UActorComponent>
	{
	public:
		/**
		 * Passes the during update work list to the base iterator
		 */
		FComponentEffectsUpdateWorkIterator(FDeferredTickList& List) :
			TDeferredArrayIterator<UActorComponent>(List.ComponentsEffectsUpdate)
		{
		}
	};

#endif
	// Friend access since these are internal to FDeferredTickList anyway
	friend class FComponentPostAsyncWorkIterator;
	friend class FComponentDuringAsyncWorkIterator;
	friend class FActorPostAsyncWorkIterator;
	friend class FActorDuringAsyncWorkIterator;
	friend class FActorPostUpdateWorkIterator;
	friend class FComponentPostUpdateWorkIterator;
};

/*-----------------------------------------------------------------------------
	Tick a single actor.
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	Main level timer tick handler.
-----------------------------------------------------------------------------*/
/**
 * Ticks a set of deferred components
 *
 * @param DeltaSeconds - the amount of time that has elapsed since last frame
 * @param DeferredList - the list holding all of the deferred tickable items
 */
template<typename ITER> void TickDeferredComponents(FLOAT DeltaSeconds,
	FDeferredTickList& DeferredList)
{
	// Iterate through the list of components
	for (ITER It(DeferredList); It; ++It)
	{
		UActorComponent* Component = *It;
		// Don't tick a component whose owner is going away
		if (Component->IsPendingKill() == FALSE)
		{
			It->ConditionalTick(DeltaSeconds);
			debugfSlow(NAME_DevTick,TEXT("Ticked deferred component (%s) in group (%d)"), *Component->GetName(),(INT)GWorld->TickGroup);
		}
	}
}

/**
 * Ticks the set of components for a given actor
 *
 * @param Actor - the actor to tick the components of
 * @param DeltaSeconds - time in seconds since last tick
 * @param TickType - type of tick (viewports only, time only, etc)
 * @param DeferredList - The list object that manages deferred ticking
 */
void TickActorComponents(AActor* Actor,FLOAT DeltaSeconds,ELevelTick TickType,
	FDeferredTickList* DeferredList)
{
#if STATS
	const FTickGroupStats& GroupStats = TickGroupStats[GWorld->TickGroup];
	const DWORD ComponentTimeStat = GroupStats.ComponentTime;
	SCOPE_CYCLE_COUNTER(ComponentTimeStat);
#endif
	const UBOOL bShouldTick = ((TickType != LEVELTICK_ViewportsOnly) ||
		Actor->PlayerControlled());
	// Update components. We do this after the position has been updated so
	// stuff like animation can update using the new position.
	for (INT ComponentIndex = 0; ComponentIndex < Actor->AllComponents.Num(); ComponentIndex++)
	{
		UActorComponent* ActorComp = Actor->AllComponents(ComponentIndex);
		if (ComponentIndex+1 < Actor->AllComponents.Num())
		{
			CONSOLE_PREFETCH(Actor->AllComponents(ComponentIndex+1));
			CONSOLE_PREFETCH_NEXT_CACHE_LINE(Actor->AllComponents(ComponentIndex+1));

		}
		if (ActorComp != NULL)
		{
			if (bShouldTick ||
				(ActorComp->bTickInEditor && !GWorld->HasBegunPlay()))
			{
				// Don't tick this component if it was deferred until later
				if (DeferredList == NULL ||
					DeferredList->ConditionalDefer(ActorComp) == FALSE)
				{
#if STATS
					INC_DWORD_STAT(GroupStats.ComponentCount);
#endif
					{
						// Tick the component
						ActorComp->ConditionalTick(DeltaSeconds);
					}
					// Log it for debugging
					debugfSlow(NAME_DevTick,TEXT("Ticked component (%s) in group (%d)"), *ActorComp->GetName(),(INT)GWorld->TickGroup);
				}
			}
		}
	}
}

/**
 * Ticks the newly spawned actors. NOTE: Newly spawned actors
 * have all of their components ticked without deferral
 *
 * @param World the world being ticked
 * @param DeltaSeconds - time in seconds since last tick
 * @param TickType - type of tick (viewports only, time only, etc)
 */
static void TickNewlySpawned(UWorld* World,FLOAT DeltaSeconds,
	ELevelTick TickType)
{
	// Tick any actors that were spawned during the ticking. Array might grow during ticking!
	for( INT NewlySpawnedIndex=0; NewlySpawnedIndex<World->NewlySpawned.Num(); NewlySpawnedIndex++ )
	{
		AActor* Actor = World->NewlySpawned(NewlySpawnedIndex);
		if( Actor
		&&	Actor->bTicked != (DWORD)World->Ticked
		&&	!Actor->ActorIsPendingKill() )
		{
			checkf(!Actor->HasAnyFlags(RF_Unreachable), TEXT("%s"), *Actor->GetFullName());
			UBOOL bTicked;
			{
				GAMEPLAY_PROFILER_TRACK_ACTOR_WITH_ASSET(Actor, NULL);
				bTicked = Actor->Tick(DeltaSeconds*Actor->CustomTimeDilation,TickType);
				GAMEPLAY_PROFILER_SET_ACTOR_TICKING(Actor, bTicked);
			}
			// If this actor actually ticked, ticks it's components
			if (bTicked == TRUE)
			{
				debugfSlow(NAME_DevTick,TEXT("Ticked newly spawned (%s) in group (%d)"), *Actor->GetName(),(INT)GWorld->TickGroup);
				TickActorComponents(Actor,DeltaSeconds*Actor->CustomTimeDilation,TickType,NULL);
			}
		}
	}
	World->NewlySpawned.Empty();
}

/**
 * Defers a list of newly spawned actors until post async work
 *
 * @param World the world we're operating on
 * @param DeferredList - The list object that manages deferred ticking
 */
void DeferNewlySpawned(UWorld* World,FDeferredTickList& DeferredList)
{
	// Add each newly spawned/deferred actor to the post async work list
	for( INT NewlySpawnedIndex=0; NewlySpawnedIndex<World->NewlySpawned.Num(); NewlySpawnedIndex++ )
	{
		AActor* Actor = World->NewlySpawned(NewlySpawnedIndex);
		if( Actor
		&&	Actor->bTicked != (DWORD)World->Ticked
		&&	!Actor->ActorIsPendingKill() )
		{
			debugfSlow(NAME_DevTick,TEXT("Deferring newly spawned actor (%s) in group (%d)"), *Actor->GetName(),(INT)GWorld->TickGroup);
			DeferredList.AddNewlySpawned(Actor);
		}
	}
	World->NewlySpawned.Empty();
}

/**
 * Ticks the world's dynamic actors based upon their tick group. This function
 * is called once for each ticking group
 *
 * @param World - The being ticked
 * @param DeltaSeconds - time in seconds since last tick
 * @param TickType - type of tick (viewports only, time only, etc)
 * @param DeferredList - The list object that manages deferred ticking
 */
template<typename ITER> void TickActors(UWorld* World,FLOAT DeltaSeconds,
	ELevelTick TickType,FDeferredTickList& DeferredList)
{
#if STATS
	const FTickGroupStats& GroupStats = TickGroupStats[World->TickGroup];
	const DWORD ActorTimeStat = GroupStats.ActorTime;
	SCOPE_CYCLE_COUNTER(ActorTimeStat);
#endif
	World->NewlySpawned.Reset();
	// Use the specified iterator to iterate through the list of actors
	// that should be ticked (ticking group dependent)
	for (ITER It(DeferredList); It; ++It)
	{
		AActor* Actor = *It;
		// Tick this actor if it isn't dead and it isn't being deferred
		if (Actor->ActorIsPendingKill() == FALSE &&
			DeferredList.ConditionalDefer(Actor) == FALSE)
		{
			checkf(!Actor->HasAnyFlags(RF_Unreachable), TEXT("%s"), *Actor->GetFullName());
			UBOOL bTicked;
			{
				// Don't tick the actor if it was already ticked this frame
				if (Actor->bTicked != GWorld->Ticked)
				{
					GAMEPLAY_PROFILER_TRACK_ACTOR_WITH_ASSET(Actor, NULL);
					bTicked = Actor->Tick(DeltaSeconds*Actor->CustomTimeDilation,TickType);
					GAMEPLAY_PROFILER_SET_ACTOR_TICKING(Actor, bTicked);
				}
				else
				{
					// The actor was manually ticked, so let its components get sorted into their groups
					bTicked = TRUE;
				}
			}

			// If this actor actually ticked, ticks it's components
			if (bTicked == TRUE)
			{
				debugfSlow(NAME_DevTick,TEXT("Ticked actor (%s) in group (%d)"), *Actor->GetName(),(INT)World->TickGroup);
#if STATS
				INC_DWORD_STAT(GroupStats.ActorCount);
#endif
				TickActorComponents(Actor,DeltaSeconds,TickType,&DeferredList);
			}
		}
	}

	// If an actor was spawned during the async work, tick it in the post
	// async work, so that it doesn't try to interact with the async threads
	if (World->TickGroup == TG_DuringAsyncWork)
	{
		DeferNewlySpawned(World,DeferredList);
	}
	else
	{
		TickNewlySpawned(World,DeltaSeconds,TickType);
	}

}

/**
 * Global instance of our deferred list. It's global so that we can minimize
 * the allocating/freeing of memory per frame
 */
FDeferredTickList GDeferredList;

/**
 * Ticks any of our async worker threads (notifies them of their work to do)
 *
 * @param DeltaSeconds - The elapsed time between frames
 */
void UWorld::TickAsyncWork(FLOAT DeltaSeconds)
{
	// Currently just tick physics
	TickWorldRBPhys(DeltaSeconds);
	//@todo joeg -- Kick off async line/box check thread
	//@todo joeg -- Kick off async pathing thread
}

/**
 * Waits for any async work that needs to be done before continuing
 */
void UWorld::WaitForAsyncWork(void)
{
	SCOPE_CYCLE_COUNTER(STAT_AsyncWorkWaitTime);
	// Block until physics is done
	WaitWorldRBPhys();
	//@todo joeg -- Figure out if we need to block on other things here
}

namespace
{
constexpr FLOAT MatineeSkipDelay = 2.0f;
FLOAT GMatineeSkipTimeRemaining = 0.0f;
}

void BeginMatineeSkipDelay()
{
	GMatineeSkipTimeRemaining = MatineeSkipDelay;
}

/**
 * Update the level after a variable amount of time, DeltaSeconds, has passed.
 * All child actors are ticked after their owners have been ticked.
 */
void UWorld::Tick( ELevelTick TickType, FLOAT DeltaSeconds )
{
#if !UE3_RETAIL_TD
#if PS3
	// These are for an automated system to detect whether the PS3 has crashed or not.
	static DWORD PS3ProgressCounter = 0;
	if ( PS3ProgressCounter == 0 )
	{
		printf( "PS3Progress_FirstFrame\n" );
		PS3ProgressCounter++;
	}
	else if ( PS3ProgressCounter < 3 )
	{
		printf( "PS3Progress_Frame_%d\n", PS3ProgressCounter );
		PS3ProgressCounter++;
	}
	else if ( PS3ProgressCounter == 3 )
	{
		printf( "PS3Progress_Running\n" );
		PS3ProgressCounter++;
	}
#endif

#if LOG_DETAILED_PATHFINDING_STATS
	GDetailedPathFindingStats.Reset();
#endif

	SCOPE_CYCLE_COUNTER(STAT_WorldTickTime);

    //Let the line check trace code have a chance to print out stats this frame
    LINE_CHECK_TICK();


	// @todo hack: Remove when cleaning up TIck Frequency code
	for( INT Idx = 0; Idx < GEngine->GamePlayers.Num(); ++Idx )
	{
		if (GEngine->GamePlayers(Idx) != NULL &&
			GEngine->GamePlayers(Idx)->Actor != NULL &&
			GEngine->GamePlayers(Idx)->Actor->IsLocalPlayerController())
		{
			APlayerController* PC = Cast<APlayerController>(GEngine->GamePlayers(Idx)->Actor);
			if( ( PC != NULL ) && ( PC->Pawn != NULL ) )
			{
				FRotator ViewRot(0, 0, 0);
				PC->eventGetPlayerViewPoint( HACK_PlayerLocation, ViewRot);
				break;
			}
		}
	}

#endif
	AWorldInfo* Info = GetWorldInfo();
	const auto UpdateLineBatchers = [this]()
	{
		LineBatcher->UpdateComponent(Scene, NULL, FMatrix::Identity);
		PersistentLineBatcher->UpdateComponent(Scene, NULL, FMatrix::Identity);
	};

	FMemMark Mark(GMainThreadMemStack);
	GInitRunaway();
	GParticleDataManager.Clear();
	InTick=1;

	UBOOL RecordDemoFrame = FALSE;
	if (DemoRecDriver && !IsPaused())
	{
		// if we aren't interpolating on playback we need to include the full TimeDilation so that the driver can sleep
		// for the correct amount of real time
		if (DemoRecDriver->ServerConnection != NULL && !DemoRecDriver->ShouldInterpolate())
		{
			RecordDemoFrame = DemoRecDriver->UpdateDemoTime(&DeltaSeconds, Info->TimeDilation);
		}
		else
		{
			// otherwise, we only need to pass the difference in time dilation from when the demo was recorded
			RecordDemoFrame = DemoRecDriver->UpdateDemoTime(&DeltaSeconds, (DemoRecDriver->ServerConnection != NULL) ? Info->DemoPlayTimeDilation : 1.0f);
		}
		DemoRecDriver->TickDispatch( DeltaSeconds );

		// Fetch demo playback packets from demo file.
		if (DemoRecDriver->ServerConnection)
		{
			TickDemoPlayback(DeltaSeconds);
		}
	}

	// Update the net code and fetch all incoming packets.
	if( NetDriver )
	{
		NetDriver->TickDispatch( DeltaSeconds );
		if( NetDriver && NetDriver->ServerConnection )
		{
			TickNetClient( DeltaSeconds );
		}
	}
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// Update peer net driver to handle incoming packets as well as new peer connection requests
	if (PeerNetDriver != NULL)
	{
		PeerNetDriver->TickDispatch(DeltaSeconds);
	}

#endif
#if WITH_STEAMWORKS_SOCKETS
	// Update the redirect net driver to handle incoming packets
	if (RedirectNetDriver != NULL)
	{
		RedirectNetDriver->TickDispatch(DeltaSeconds);
	}
#endif

	// Update collision.
	if( Hash )
	{
		Hash->Tick();
	}

#if !UE3_RETAIL_TD
	// Update batched lines.
	if ( Info->NetMode == NM_DedicatedServer )
	{
		// make sure no persistent lines on dedicated server (leaks)
		PersistentLineBatcher->BatchedLines.Empty();
		PersistentLineBatcher->BeginDeferredReattach();
	}
	else
	{
		PersistentLineBatcher->Tick(DeltaSeconds);
	}

#endif
#if UE3_RETAIL_TD
	PersistentLineBatcher->Tick(DeltaSeconds);
	Info->SavedDeltaSeconds = DeltaSeconds;
#endif
	// Update time.
	Info->RealTimeSeconds += DeltaSeconds;

	// Audio always plays at real-time regardless of time dilation, but only when NOT paused
	if( !IsPaused() )
	{
		Info->AudioTimeSeconds += DeltaSeconds;
	}

	// apply time multipliers
	DeltaSeconds *= Info->TimeDilation;
	if (DemoRecDriver != NULL && DemoRecDriver->ServerConnection != NULL)
	{
		DeltaSeconds *= Info->DemoPlayTimeDilation;
	}
	// Clamp time between 2000 fps and 2.5 fps.
	DeltaSeconds = Clamp(DeltaSeconds,0.0005f,0.40f);
	Info->DeltaSeconds = DeltaSeconds;

	if ( !IsPaused() )
	{
		Info->TimeSeconds += DeltaSeconds;
	}

	if( Info->bPlayersOnly )
	{
		TickType = LEVELTICK_ViewportsOnly;
	}

	// give the async loading code more time if we're performing a high priority load
	if (Info->bHighPriorityLoading || Info->bHighPriorityLoadingLocal)
	{
		UObject::ProcessAsyncLoading(TRUE, 0.02f);
	}

#if !UE3_RETAIL_TD
	GDeferredList.Reset();
#endif

	// If caller wants time update only, or we are paused, skip the rest.
	if
	(	(TickType!=LEVELTICK_TimeOnly)
	&&	!IsPaused()
	&&	(!NetDriver || !NetDriver->ServerConnection || NetDriver->ServerConnection->State==USOCK_Open) )
	{
#if !UE3_RETAIL_TD
		Info->NumFacturedChunksSpawnedThisFrame = 0;
#endif

		// update the base sequence
		if (!Info->bPlayersOnly && GIsGame)
		{
			SCOPE_CYCLE_COUNTER(STAT_KismetTime);

			for (INT SeqIdx = 0; SeqIdx < CurrentLevel->GameSequences.Num(); SeqIdx++)
			{
				if (CurrentLevel->GameSequences(SeqIdx) != NULL)
				{
					CurrentLevel->GameSequences(SeqIdx)->UpdateOp( DeltaSeconds );
				}
			}
		}

		if (GMatineeSkipTimeRemaining > 0.0f)
		{
			GMatineeSkipTimeRemaining -= DeltaSeconds;
		}

		SCOPE_CYCLE_COUNTER(STAT_TickTime);
		TickGroup = TG_PreAsyncWork;
#if UE3_RETAIL_TD
		GDeferredList.Reset();
#endif
		// Tick all actors/components that need to do their work first
		TickActors<FDeferredTickList::FGlobalActorIterator>(this,DeltaSeconds,TickType,GDeferredList);

		{
			SCOPE_CYCLE_COUNTER(STAT_PhysicsTime);
			// Tick our async work (physics, etc.) and tick with no elapsed time for playersonly
			TickAsyncWork(Info->bPlayersOnly == FALSE ? DeltaSeconds : 0.f);
		}
		TickGroup = TG_DuringAsyncWork;
		// Tick all actors that can be done during async work
		TickActors<FDeferredTickList::FActorDuringAsyncWorkIterator>(this,DeltaSeconds,TickType,GDeferredList);
		// Tick all of the deferred components
		TickDeferredComponents<FDeferredTickList::FComponentDuringAsyncWorkIterator>(DeltaSeconds,GDeferredList);
		// Wait for async work to come back
		WaitForAsyncWork();
		TickGroup = TG_PostAsyncWork;
		// Fire collision notifies (OnRigidBodyCollision events)
		if(RBPhysScene)
		{
			DispatchRBCollisionNotifies(RBPhysScene);
		}
		// Now do the final ticking of actors
		TickActors<FDeferredTickList::FActorPostAsyncWorkIterator>(this,DeltaSeconds,TickType,GDeferredList);
		// And the final ticking of components
		TickDeferredComponents<FDeferredTickList::FComponentPostAsyncWorkIterator>(DeltaSeconds,GDeferredList);
	}
	else if( IsPaused() )
	{
#if WITH_NOVODEX && !UE3_RETAIL_TD
		// Clean up physics resources even if paused. This is implicitly handled in the unpaused case.
		if( RBPhysScene )
		{
			// wait for any scenes that may still be running.
			WaitPhysCompartments(RBPhysScene);

			// Clean up any physics engine resources (once a frame).
			DeferredRBResourceCleanup(RBPhysScene);
		}
#endif

		// Absorb input if paused.
		NewlySpawned.Empty();
	#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	for (FDynamicActorIterator It; It; ++It)
#else
	for (FTickableActorIterator It; It; ++It)
#endif
		{
			AActor*				Actor	= *It;
			if( Actor->bAlwaysTick && !Actor->ActorIsPendingKill() )
			{
				checkf(!Actor->HasAnyFlags(RF_Unreachable), TEXT("%s"), *Actor->GetFullName());
				GAMEPLAY_PROFILER_TRACK_ACTOR_WITH_ASSET(Actor, NULL);
				UBOOL bTicked = Actor->Tick(DeltaSeconds, TickType);
				GAMEPLAY_PROFILER_SET_ACTOR_TICKING(Actor, bTicked);
			}
			else
			{
				APlayerController*	PC		= Actor->GetAPlayerController();
				if( ( PC != NULL ) && ( PC->PlayerInput != NULL ) )
				{
					PC->PlayerInput->eventPlayerInput( DeltaSeconds );
					for( TFieldIterator<UFloatProperty> Jtr(PC->PlayerInput->GetClass()); Jtr; ++Jtr )
					{
						if( Jtr->PropertyFlags & CPF_Input )
						{
							for ( INT ArrayIndex = 0; ArrayIndex < Jtr->ArrayDim; ArrayIndex++ )
							{
								Jtr->ClearValue((BYTE*)PC->PlayerInput + Jtr->Offset + ArrayIndex * Jtr->ElementSize);
							}
						}
					}
				}

				Actor->bTicked = (DWORD)Ticked;
			}
		}

		// And anything that was spawned
		TickNewlySpawned(this,DeltaSeconds,TickType);

		// See if RealTimeToUnPause is non-zero, and if it is, see if it is time to unpause.
		if((Info->RealTimeToUnPause != 0.f) && (Info->RealTimeSeconds > Info->RealTimeToUnPause))
		{
			if ( GEngine->GamePlayers.Num() > 0 )
			{
				ULocalPlayer* LP = GEngine->GamePlayers(0);
				if(LP && LP->Actor)
				{
					LP->Actor->eventConditionalPause(FALSE);
				}
			}
			Info->RealTimeToUnPause = 0.f;
		}
	}
#if !UE3_RETAIL_TD
	//@todo joeg/matto remove this hack
	if (Info->NetMode == NM_Client)
	{
		UGameEngine* GameEngine = Cast<UGameEngine>(GEngine);
		if (GameEngine != NULL)
		{
			UBOOL bHasAPC = FALSE;
			for (INT Index = 0; Index < GameEngine->GamePlayers.Num(); Index++)
			{
				ULocalPlayer* LP = GameEngine->GamePlayers(0);
				if (LP && LP->Actor)
				{
					bHasAPC = TRUE;
					break;
				}
			}
			if (!bHasAPC)
			{
				if (GameEngine->GameViewport != NULL &&
					GameEngine->GameViewport->ProgressMessage[0].Len() == 0)
				{
					// show connection failure message when erroring out with no player
					GameEngine->SetProgress(PMT_AdminMessage,
						LocalizeError(TEXT("ConnectionFailed_Title"), TEXT("Engine")), LocalizeError(TEXT("ConnectionFailed"), TEXT("Engine")));
				}

				GameEngine->TravelURL = TEXT("?closed");
				GameEngine->TravelType = TRAVEL_Absolute;
			}
		}
	}

#endif
	// Handle ticking FTickableObjects based upon paused state and/or editorness
	if (TickType != LEVELTICK_TimeOnly && !IsPaused())
	{
		// Tick all objects inheriting from FTickableObjects.
		for( INT i=0; i<FTickableObject::TickableObjects.Num(); i++ )
		{
			FTickableObject* TickableObject = FTickableObject::TickableObjects(i);
			if( TickableObject->IsTickable() )
			{
				TickableObject->Tick(DeltaSeconds);
			}
		}
	}
	else if (IsPaused())
	{
		// Tick all objects that require ticking even when paused
		for( INT i=0; i<FTickableObject::TickableObjects.Num(); i++ )
		{
			FTickableObject* TickableObject = FTickableObject::TickableObjects(i);
			if( TickableObject->IsTickable() && TickableObject->IsTickableWhenPaused() )
			{
				TickableObject->Tick(DeltaSeconds);
			}
		}
	}
	else if ( GIsEditor && !GIsPlayInEditorWorld )
	{
		// otherwise, if we are running the editor and we aren't ticking the PIE world,
		// tick all FTickableObjects require ticking in the editor.
		// Tick all objects that require ticking even when paused
		for( INT i=0; i<FTickableObject::TickableObjects.Num(); i++ )
		{
			FTickableObject* TickableObject = FTickableObject::TickableObjects(i);
			if( TickableObject->IsTickable() && TickableObject->IsTickableInEditor() )
			{
				TickableObject->Tick(DeltaSeconds);
			}
		}
	}

	{
		SCOPE_CYCLE_COUNTER(STAT_PostTickComponentUpdate);

		// Update all dirty components.  So this is going to go over all Dynamic Actors and then call
		// ConditionalUpdateComponents() which will update their components iff they have been dirtied.
		bPostTickComponentUpdate = TRUE;
	#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	for (FDynamicActorIterator It; It; ++It)
#else
	for (FTickableActorIterator It; It; ++It)
#endif
		{
			AActor* Actor = *It;
			Actor->ConditionalUpdateComponents();
		}
#if UE3_RETAIL_TD
		UpdateLineBatchers();
#endif
		bPostTickComponentUpdate = FALSE;
	}

	if( !IsPaused() )
	{
		// Update cameras last. This needs to be done before NetUpdates, and after all actors have been ticked.
		for( AController *C = this->GetFirstController(); C != NULL; C = C->NextController)
		{
			APlayerController* PC = C->GetAPlayerController();

			// if it is a player, update the camra.
			if( PC && PC->PlayerCamera )
			{
				PC->PlayerCamera->eventUpdateCamera(DeltaSeconds);
			}
		}

		// Issues level streaming load/unload requests based on local players being inside/outside level streaming volumes.
		if( GIsGame && GWorld->GetNetMode() != NM_Client)
		{
			ProcessLevelStreamingVolumes();
		}
	}

	if ((TickType!=LEVELTICK_TimeOnly) &&
		!IsPaused() &&
		(!NetDriver || !NetDriver->ServerConnection || NetDriver->ServerConnection->State==USOCK_Open) )
	{
		SCOPE_CYCLE_COUNTER(STAT_TickTime);
		// Now do the post update ticking of actors and components
		TickGroup = TG_PostUpdateWork;
		TickActors<FDeferredTickList::FActorPostUpdateWorkIterator>(this, DeltaSeconds,TickType,GDeferredList);
		// And the post update ticking of components
		TickDeferredComponents<FDeferredTickList::FComponentPostUpdateWorkIterator>(DeltaSeconds,GDeferredList);

#if !UE3_RETAIL_TD
		// Now do the effects update ticking of actors and components
		TickGroup = TG_EffectsUpdateWork;
		TickActors<FDeferredTickList::FActorEffectsUpdateWorkIterator>(this, DeltaSeconds,TickType,GDeferredList);
		// And the post update ticking of components
		TickDeferredComponents<FDeferredTickList::FComponentEffectsUpdateWorkIterator>(DeltaSeconds,GDeferredList);
#endif
	}

	{
		SCOPE_CYCLE_COUNTER(STAT_ParticleManagerUpdateData);
		GParticleDataManager.UpdateDynamicData();
	}

	// Update net and flush networking.
	if (NetDriver != NULL)
	{
		if (NetDriver->ServerConnection != NULL)
		{
			// attempt to verify any packages that are pending
			// it's important to verify packages in order so that we're not reshuffling replicated indices during gameplay, so abort as soon as one fails
			while (NetDriver->ServerConnection->PendingPackageInfos.Num() > 0 && VerifyPackageInfo(NetDriver->ServerConnection->PendingPackageInfos(0)))
			{
				NetDriver->ServerConnection->PendingPackageInfos.Remove(0);
			}
		}
		else
		{
			TickNetServer(DeltaSeconds);
		}
		NetDriver->TickFlush();
	}
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// Update peer net driver connections
	if (PeerNetDriver != NULL)
	{
		APlayerController* NetOwner = (NetDriver != NULL && NetDriver->ServerConnection != NULL) ? NetDriver->ServerConnection->Actor : NULL;
		PeerNetDriver->UpdatePeerConnections(NetOwner);
		if (Info->PeerHostMigration.HostMigrationProgress != HostMigration_None)
		{
			TickHostMigration(DeltaSeconds);
		}
		PeerNetDriver->TickFlush();
	}

#endif
#if WITH_STEAMWORKS_SOCKETS
	// Update redirect net driver connections
	if (RedirectNetDriver != NULL)
	{
		RedirectNetDriver->TickFlush();
	}
#endif

#if !UE3_RETAIL_TD
	// All net drivers have had a chance to process local voice data so cleanup
	UNetDriver::ClearLocalVoicePackets();

#endif
	// Update and flush demo Recording.
	if (DemoRecDriver)
	{
		if (!DemoRecDriver->ServerConnection && RecordDemoFrame)
		{
			TickDemoRecord( DeltaSeconds );
		}
		DemoRecDriver->TickFlush();
	}

	// Update the object propagator (this is mostly for a networked propagator to poll)
	GObjectPropagator->Tick( DeltaSeconds );

#if UE3_RETAIL_TD
	Info = GetWorldInfo();
#endif
	if( Info->DeferredExecs.Num() > 0 )
	{
		// for each of the strings in the DeferredExec array we add them to the Engine's
		// DeferredCommands which will be executed when it is safe :-)
		for( INT Idx = 0; Idx < Info->DeferredExecs.Num(); Idx++ )
		{
			new(GEngine->DeferredCommands) FString( *Info->DeferredExecs(Idx) );
		}

		Info->DeferredExecs.Empty();
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// remove any Actors that no longer want to be ticked from the tickable list
	for (INT i = 0; i < Levels.Num(); i++)
	{
		for (INT j = 0; j < Levels(i)->PendingUntickableActors.Num(); j++)
		{
			// iterate in reverse order as Actors that change tickability during gameplay are more likely to be at the end
			for (INT k = Levels(i)->TickableActors.Num() - 1; k >= 0; k--)
			{
				if (Levels(i)->TickableActors(k) == Levels(i)->PendingUntickableActors(j))
				{
					Levels(i)->TickableActors.Remove(k, 1);
					break;
				}
			}
		}
		Levels(i)->PendingUntickableActors.Empty();
	}
#endif

#if !UE3_RETAIL_TD
	bPostTickComponentUpdate = TRUE;
	UpdateLineBatchers();
	bPostTickComponentUpdate = FALSE;
#endif

	// Finish up.
#if !UE3_RETAIL_TD
	Info->bDebugStepExecution = FALSE; // If debugging, clean out step check
#endif
	Ticked = !Ticked;
	InTick = 0;
	Mark.Pop();

	// Send end of world tick callback.
	GCallbackEvent->Send(CALLBACK_WorldTickFinished);

	if ( FullPurgeTriggered )
	{
		// NOTE: This will block until all current Async I/O requests have been completed before doing the GC.
		UObject::CollectGarbage( GARBAGE_COLLECTION_KEEPFLAGS, TRUE );
		FullPurgeTriggered = FALSE;
	}

	if( HasBegunPlay() )
	{
		TimeSinceLastPendingKillPurge += DeltaSeconds;
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		// See if we should delay garbage collect for this frame
		if (bShouldDelayGarbageCollect)
		{
			bShouldDelayGarbageCollect = FALSE;
		}
		else
#endif
		// Perform incremental purge update if it's pending or in progress.
		if( !IsIncrementalPurgePending()
		// Purge reference to pending kill objects every now and so often.
		&&	(TimeSinceLastPendingKillPurge > GEngine->TimeBetweenPurgingPendingKillObjects) && GEngine->TimeBetweenPurgingPendingKillObjects > 0 )
		{
			SCOPE_CYCLE_COUNTER(STAT_GCMarkTime);
			PerformGarbageCollection();
		}
		else
		{
			SCOPE_CYCLE_COUNTER(STAT_GCSweepTime);
			IncrementalPurgeGarbage( TRUE );
		}
	}

#if DO_CHARTING
	// Don't collect stats during the first 1.5 seconds of gameplay in order to not distort numbers.
	if( !HasBegunPlay() || GetTimeSeconds() < 1.5f )
	{
		GEngine->ResetFPSChart();
	}
#endif // DO_CHARTING

#if !UE3_RETAIL_TD
	// players only request from last frame
	if (Info != NULL &&
		Info->bPlayersOnlyPending)
	{
		Info->bPlayersOnly = Info->bPlayersOnlyPending;
		Info->bPlayersOnlyPending = FALSE;
	}

#if LOG_DETAILED_PATHFINDING_STATS
	GDetailedPathFindingStats.DumpStats();
#endif

#if !FINAL_RELEASE
    // This will show all of the SkeletalMeshComponents that were ticked for one frame
	if( GShouldLogOutAFrameOfSkelCompTick == TRUE )
	{
		GShouldLogOutAFrameOfSkelCompTick = FALSE;
	}

	if( GShouldLogOutAFrameOfLightEnvTick == TRUE )
	{
		GShouldLogOutAFrameOfLightEnvTick = FALSE;
	}

	// This will show all IsOverlapping calls for one frame
	if( GShouldLogOutAFrameOfIsOverlapping == TRUE )
	{
		GShouldLogOutAFrameOfIsOverlapping = FALSE;
	}

	if( GShouldLogOutAFrameOfMoveActor == TRUE )
	{
		GShouldLogOutAFrameOfMoveActor = FALSE;
	}

	if( GShouldLogOutAFrameOfPhysAssetBoundsUpdate == TRUE )
	{
		GShouldLogOutAFrameOfPhysAssetBoundsUpdate = FALSE;
	}

	if( GShouldLogOutAFrameOfComponentUpdates == TRUE )
	{
		GShouldLogOutAFrameOfComponentUpdates = FALSE;
	}

	if( GShouldTraceOutAFrameOfPain == TRUE )
	{
		GShouldTraceOutAFrameOfPain = FALSE;
	}

#if !FINAL_RELEASE
#if LOOKING_FOR_PERF_ISSUES || CONSOLE
	extern TArray<FString>	ThisFramePawnSpawns;
	if(ThisFramePawnSpawns.Num() > 1 && GIsGame && !GIsServer && ( GEngine->bCheckForMultiplePawnsSpawnedInAFrame == TRUE ) )
	{
		const FString WarningMessage = FString::Printf( TEXT("%d PAWN SPAWNS THIS FRAME! "), ThisFramePawnSpawns.Num() );

		debugf(NAME_PerfWarning, *WarningMessage );
		// print out the pawns that were spawned
		for(INT i=0; i<ThisFramePawnSpawns.Num(); i++)
		{
			debugf(NAME_PerfWarning,*ThisFramePawnSpawns(i));
		}

		if( GIsGame && GAreScreenMessagesEnabled && ThisFramePawnSpawns.Num() > GEngine->NumPawnsAllowedToBeSpawnedInAFrame )
		{
			GWorld->GetWorldInfo()->AddOnScreenDebugMessage((QWORD)((PTRINT)this), 5.f, FColor(255,0,0), *WarningMessage);

			for(INT i=0; i<ThisFramePawnSpawns.Num(); i++)
			{
				GWorld->GetWorldInfo()->AddOnScreenDebugMessage((QWORD)((PTRINT)+i), 5.f, FColor(255,0,0), *ThisFramePawnSpawns(i));
			}
		}
	}
	ThisFramePawnSpawns.Empty();
#endif
#endif // !FINAL_RELEASE

	if( GShouldLogOutAFrameOfSkelCompLODs == TRUE )
	{
		extern void PrintOutSkelMeshLODs();
		PrintOutSkelMeshLODs();
		extern void ClearSkelMeshLODsList();
		ClearSkelMeshLODsList();

		GShouldLogOutAFrameOfSkelCompLODs = FALSE;
	}

	if ( GShouldLogOutAFrameOfSkelMeshLODs == TRUE)
	{
		debugf(TEXT("============================================================"));
		debugf(TEXT("Verifying SkeleltalMesh : DONE"));
		debugf(TEXT("============================================================"));

		GShouldLogOutAFrameOfSkelMeshLODs = FALSE;
	}

	if ( GShouldLogOutAFrameOfFaceFXDebug == TRUE )
	{
		GShouldLogOutAFrameOfFaceFXDebug = FALSE;
	}

	if ( GShouldLogOutAFrameOfFaceFXBones == TRUE )
	{
		debugf(TEXT("============================================================"));
		debugf(TEXT("Verifying FaceFX Bones of SkeletalMeshComp : DONE"));
		debugf(TEXT("============================================================"));

		GShouldLogOutAFrameOfFaceFXBones = FALSE;
	}
#endif // !FINAL_RELEASE

#if WITH_EDITOR && !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if(GIsEditor && bDoDelayedUpdateCullDistanceVolumes)
	{
		bDoDelayedUpdateCullDistanceVolumes = FALSE;
		UpdateCullDistanceVolumes();
	}
#endif // WITH_EDITOR
#endif

}

/**
 *  Interface to allow WorldInfo to request immediate garbage collection
 */
void UWorld::PerformGarbageCollection()
{
	// We don't collect garbage while there are outstanding async load requests as we would need
	// to block on loading the remaining data.
	if( !UObject::IsAsyncLoading() )
	{
		// Perform housekeeping.
		UObject::CollectGarbage( GARBAGE_COLLECTION_KEEPFLAGS, FALSE );

		// Remove NULL entries from actor list. Only does so for dynamic actors to avoid resorting; in theory static
		// actors shouldn't be deleted during gameplay.
		for( INT LevelIndex=0; LevelIndex<Levels.Num(); LevelIndex++ )
		{
			ULevel* Level = Levels(LevelIndex);
			// Make sure the level ref is valid
			if( Level == NULL )
			{
				// The -- is required as we're forward iterating over the Levels array.
				Levels.Remove(LevelIndex--);
				continue;
			}
			// Don't compact actors array for levels that are currently in the process of being made visible as the
			// code that spreads this work across several frames relies on the actor count not changing as it keeps
			// an index into the array.
			if( !Level->bHasVisibilityRequestPending )
			{
				// Correctly handle never removing the first two entries in the case of iFirstDynamicActor not being set
				INT	FirstDynamicIndex = Max(2,Level->iFirstDynamicActor);
				// Remove NULL entries from array, we're iterating backwards to avoid unnecessary memcpys during removal.
				for( INT ActorIndex=Level->Actors.Num()-1; ActorIndex>=FirstDynamicIndex; ActorIndex-- )
				{
					if( Level->Actors(ActorIndex) == NULL )
					{
						Level->Actors.Remove( ActorIndex );
					}
				}
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
				for (INT ActorIndex = Level->TickableActors.Num() - 1; ActorIndex >= 0; ActorIndex--)
				{
					if (Level->TickableActors(ActorIndex) == NULL)
					{
						Level->TickableActors.Remove(ActorIndex);
					}
				}
#endif
			}
		}

		// Reset counter.
		TimeSinceLastPendingKillPurge = 0;
	}
}

