/*=============================================================================
	UnLevTic.cpp: Level timer tick function
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineDecalClasses.h"
#include "UnNet.h"
#include "UnPath.h"
#include "DemoRecording.h"

#include "EngineUserInterfaceClasses.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineParticleClasses.h"
#include "EngineAIClasses.h"


// this will log out all of the objects that were ticked in the FDetailedTickStats struct so you can isolate what is expensive
#define LOG_DETAILED_DUMPSTATS 0

/** Global boolean to toggle the log of detailed tick stats. */
/** Needs LOG_DETAILED_DUMPSTATS to be 1 **/
UBOOL GLogDetailedDumpStats = TRUE; 

/** Game stats */
DECLARE_STATS_GROUP(TEXT("Game"),STATGROUP_Game);

DECLARE_CYCLE_STAT(TEXT("AI VisManager Time"),STAT_AIVisManagerTime,STATGROUP_Game);

DECLARE_CYCLE_STAT(TEXT("Async Work Wait"),STAT_AsyncWorkWaitTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Async Physics Time"),STAT_PhysicsTime,STATGROUP_Game);

DECLARE_CYCLE_STAT(TEXT("Update Particle Data"),STAT_ParticleManagerUpdateData,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("DecalMgr Tick Time"),STAT_DecalTime,STATGROUP_Game);

DECLARE_CYCLE_STAT(TEXT("Spawn Actor Time"),STAT_SpawnActorTime,STATGROUP_Game);

DECLARE_CYCLE_STAT(TEXT("GC Sweep Time"),STAT_GCSweepTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("GC Mark Time"),STAT_GCMarkTime,STATGROUP_Game);

DECLARE_CYCLE_STAT(TEXT("Farmove Actor Time"),STAT_FarMoveActorTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Move Actor Time"),STAT_MoveActorTime,STATGROUP_Game);

DECLARE_CYCLE_STAT(TEXT("Script Time"),STAT_UnrealScriptTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Kismet Time"),STAT_KismetTime,STATGROUP_Game);

DECLARE_CYCLE_STAT(TEXT("Post Tick Component Update"),STAT_PostTickComponentUpdate,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Update Components Time"),STAT_UpdateComponentsTime,STATGROUP_Game);

DECLARE_CYCLE_STAT(TEXT("Post Update Comp Tick"),STAT_PostUpdateComponentTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Post AW Comp Tick"),STAT_PostAsyncComponentTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("During AW Comp Tick"),STAT_DuringAsyncComponentTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Pre AW Comp Tick"),STAT_PreAsyncComponentTickTime,STATGROUP_Game);

DECLARE_CYCLE_STAT(TEXT("Post Update Actor Tick"),STAT_PostUpdateTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Post AW Actor Tick"),STAT_PostAsyncTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("During AW Actor Tick"),STAT_DuringAsyncTickTime,STATGROUP_Game);
DECLARE_CYCLE_STAT(TEXT("Pre AW Actor Tick"),STAT_PreAsyncTickTime,STATGROUP_Game);


DECLARE_CYCLE_STAT(TEXT("Tick Time"),STAT_TickTime,STATGROUP_Game);

DECLARE_CYCLE_STAT(TEXT("World Tick Time"),STAT_WorldTickTime,STATGROUP_Game);


// DECLARE_DWORD_COUNTER_STAT are displayed in the order listed here
DECLARE_DWORD_COUNTER_STAT(TEXT("Pre AW Actors Ticked"),STAT_PreAsyncActorsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("During AW Actors Ticked"),STAT_DuringAsyncActorsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("Post AW Actors Ticked"),STAT_PostAsyncActorsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("Post UW Actors Ticked"),STAT_PostUpdateWorkActorsTicked,STATGROUP_Game);

DECLARE_DWORD_COUNTER_STAT(TEXT("Pre AW Comps Ticked"),STAT_PreAsyncComponentsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("During AW Comps Ticked"),STAT_DuringAsyncComponentsTicked,STATGROUP_Game);
DECLARE_DWORD_COUNTER_STAT(TEXT("Post AW Comps Ticked"),STAT_PostAsyncComponentsTicked,STATGROUP_Game);


DECLARE_CYCLE_STAT(TEXT("Volume Streaming Tick"),STAT_VolumeStreamingTickTime,STATGROUP_StreamingDetails);
DECLARE_DWORD_COUNTER_STAT(TEXT("Streaming Volumes"),STAT_VolumeStreamingChecks,STATGROUP_StreamingDetails);


/*-----------------------------------------------------------------------------
	Externs.
-----------------------------------------------------------------------------*/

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
	Detailed tick stats helper classes.
-----------------------------------------------------------------------------*/

/** Constructor, private on purpose and initializing all members. */
FDetailedTickStats::FDetailedTickStats( INT InNumObjectsToReport, FLOAT InTimeBetweenLogDumps, FLOAT InMinTimeBetweenLogDumps, FLOAT InTimesToReport, const TCHAR* InOperationPerformed )
:	GCIndex( 0 )
,   GCCallBackRegistered( FALSE )
,	NumObjectsToReport( InNumObjectsToReport )
,	TimeBetweenLogDumps( InTimeBetweenLogDumps )
,	MinTimeBetweenLogDumps( InMinTimeBetweenLogDumps )
,	LastTimeOfLogDump( 0 )
,	TimesToReport( InTimesToReport )
,	OperationPerformed( InOperationPerformed )
{
}

/**  Destructor, unregisters the GC callback */
FDetailedTickStats::~FDetailedTickStats()
{
	// remove callback as we are dead
	GCallbackEvent->Unregister(CALLBACK_PreGarbageCollection, this);
}

/**
 * Starts tracking an object and returns whether it's a recursive call or not. If it is recursive
 * the function will return FALSE and EndObject should not be called on the object.
 *
 * @param	Object		Object to track
 * @return	FALSE if object is already tracked and EndObject should NOT be called, TRUE otherwise
 */
UBOOL FDetailedTickStats::BeginObject( UObject* Object )
{
	// If object is already tracked, tell calling code to not track again.
	if( ObjectsInFlight.Contains( Object ) )
	{
		return FALSE;
	}
	// Keep track of the fact that this object is being tracked.
	else
	{
		ObjectsInFlight.Add( Object );
		return TRUE;
	}
}


/**
 * Add instance of object to stats
 *
 * @param Object	Object instance
 * @param DeltaTime	Time operation took this instance
 * @param   bForSummary Object should be used for high level summary
 */
void FDetailedTickStats::EndObject( UObject* Object, FLOAT DeltaTime, UBOOL bForSummary )
{
	// Find existing entry and update it if found.
	INT* TickStatIndex = ObjectToStatsMap.Find( Object );
	UBOOL bCreateNewEntry = TRUE;
	if( TickStatIndex )
	{
		FTickStats* TickStats = &AllStats(*TickStatIndex);
		// If GC has occurred since we last checked, we need to validate that this is still the correct object
		if (TickStats->GCIndex == GCIndex || // was checked since last GC
			(Object->GetPathName() == TickStats->ObjectPathName && Object->GetClass()->GetFName() == TickStats->ObjectClassFName)) // still refers to the same object
		{
			TickStats->GCIndex = GCIndex;
			TickStats->TotalTime += DeltaTime;
			TickStats->Count++;
			bCreateNewEntry = FALSE;
		}
		// else this mapping is stale and the memory has been reused for a new object
	}
	// Create new entry.
	if (bCreateNewEntry)		
	{	
		// The GC callback cannot usually be registered at construction because this comes from a static data structure 
		// do it now if need be and it is ready
		if (!GCCallBackRegistered && GCallbackEvent)
		{
			GCCallBackRegistered = TRUE;
			// register callback so that we can avoid finding the wrong stats for new objects reusing memory that used to be associated with a different object
			GCallbackEvent->Register(CALLBACK_PreGarbageCollection, this);
		}
		FTickStats NewTickStats;
		NewTickStats.GCIndex			= GCIndex;
		NewTickStats.ObjectPathName		= Object->GetPathName();
		NewTickStats.ObjectDetailedInfo	= Object->GetDetailedInfo();
		NewTickStats.ObjectClassFName	= Object->GetClass()->GetFName();
		if (NewTickStats.ObjectDetailedInfo == TEXT("No_Detailed_Info_Specified"))
		{
			NewTickStats.ObjectDetailedInfo = TEXT(""); // This is a common, useless, case; save memory and clean up report by avoiding storing it
		}

		NewTickStats.Count			= 1;
		NewTickStats.TotalTime		= DeltaTime;
		NewTickStats.bForSummary	= bForSummary;
		INT Index = AllStats.AddItem(NewTickStats);
		ObjectToStatsMap.Set( Object, Index );
	}
	// Object no longer is in flight at this point.
	ObjectsInFlight.RemoveKey(Object);
}

/**
 * Reset stats to clean slate.
 */
void FDetailedTickStats::Reset()
{
	AllStats.Empty();
	ObjectToStatsMap.Empty();
}

/**
 * Dump gathered stats information to the log.
 */
void FDetailedTickStats::DumpStats()
{
	// Determine whether we should dump to the log.
	UBOOL bShouldDump = FALSE;
	
	// Dump request due to interval.
	if( GCurrentTime > (LastTimeOfLogDump + TimeBetweenLogDumps) )
	{
		bShouldDump = TRUE;
	}
	
	// Dump request due to low framerate.
	FLOAT TotalTime = 0;
	for( TArray<FTickStats>::TIterator It(AllStats); It; ++It )
	{
		const FTickStats& TickStat = *It;
		if( TickStat.bForSummary == TRUE )
		{
			TotalTime += TickStat.TotalTime;
		}
	}
	if( TotalTime * 1000 > TimesToReport )
	{
		bShouldDump = TRUE;
	}

	// Only dump every TimeBetweenLogDumps seconds.
	if( bShouldDump 
	&& ((GCurrentTime - LastTimeOfLogDump) > MinTimeBetweenLogDumps) )
	{
		LastTimeOfLogDump = GCurrentTime;

		// Array of stats, used for sorting.
		TArray<FTickStats> SortedTickStats;
		TArray<FTickStats> SortedTickStatsDetailed;
		// Populate from TArray in unsorted fashion.
		for( TArray<FTickStats>::TIterator It(AllStats); It; ++It )
		{
			const FTickStats& TickStat = *It;
			if(TickStat.bForSummary == TRUE )
			{
				SortedTickStats.AddItem( TickStat );
			}
			else
			{
				SortedTickStatsDetailed.AddItem( TickStat );
			}
		}
		// Sort stats by total time spent.
		Sort<FTickStats,FTickStats>( SortedTickStats.GetTypedData(), SortedTickStats.Num() ); 
		Sort<FTickStats,FTickStats>( SortedTickStatsDetailed.GetTypedData(), SortedTickStatsDetailed.Num() ); 


		// Keep track of totals.
		FTickStats Totals;
		Totals.TotalTime	= 0;
		Totals.Count		= 0;

		// Dump tick stats sorted by total time.
		debugf(TEXT("Per object stats, frame # %i"), GFrameCounter);
		for( INT i=0; i<SortedTickStats.Num(); i++ )
		{
			const FTickStats& TickStats = SortedTickStats(i);
			if( i<NumObjectsToReport )
			{
				debugf(TEXT("%5.2f ms, %4i instances, avg cost %5.3f, %s"), 1000 * TickStats.TotalTime, TickStats.Count, (TickStats.TotalTime/TickStats.Count) * 1000, *TickStats.ObjectPathName ); 
			}
			Totals.TotalTime += TickStats.TotalTime;
			Totals.Count	 += TickStats.Count;
		}
		debugf(TEXT("Total time spent %s %4i instances: %5.2f"), *OperationPerformed, Totals.Count, Totals.TotalTime * 1000 );

#if LOG_DETAILED_DUMPSTATS
		if (GLogDetailedDumpStats)
		{
			Totals.TotalTime	= 0;
			Totals.Count		= 0;

			debugf(TEXT("Detailed object stats, frame # %i"), GFrameCounter);
			for( INT i=0; i<SortedTickStatsDetailed.Num(); i++ )
			{
				const FTickStats& TickStats = SortedTickStatsDetailed(i);
				if( i<NumObjectsToReport*10 )
				{
					debugf(TEXT("avg cost %5.3f, %s %s"),(TickStats.TotalTime/TickStats.Count) * 1000, *TickStats.ObjectPathName, *TickStats.ObjectDetailedInfo ); 
				}
				Totals.TotalTime += TickStats.TotalTime;
				Totals.Count	 += TickStats.Count;
			}
			debugf(TEXT("Total time spent %s %4i instances: %5.2f"), *OperationPerformed, Totals.Count, Totals.TotalTime * 1000 );
		}
#endif // LOG_DETAILED_DUMPSTATS

	}
}


/**
 * Constructor, keeping track of object's class and start time.
 */
FScopedDetailTickStats::FScopedDetailTickStats( FDetailedTickStats& InDetailedTickStats, UObject* InObject )
:	Object( InObject )
,	StartCycles( appCycles() )
,	DetailedTickStats( InDetailedTickStats )
{
	bShouldTrackObjectClass = DetailedTickStats.BeginObject( Object->GetClass() );
	bShouldTrackObject = DetailedTickStats.BeginObject( Object );
}

/**
 * Destructor, calculating delta time and updating global helper.
 */
FScopedDetailTickStats::~FScopedDetailTickStats()
{
	const FLOAT DeltaTime = (appCycles() - StartCycles) * GSecondsPerCycle;	
	if( bShouldTrackObject )
	{
		DetailedTickStats.EndObject( Object, DeltaTime, FALSE );
	}
	if( bShouldTrackObjectClass )
	{
		DetailedTickStats.EndObject( Object->GetClass(), DeltaTime, TRUE );
	}
}

/* Controller Tick
Controllers are never animated, and do not look for an owner to be ticked before them
Non-player controllers don't support being an autonomous proxy
*/
UBOOL AController::Tick( FLOAT DeltaSeconds, ELevelTick TickType )
{
	bTicked = GWorld->Ticked;

	if (TickType == LEVELTICK_ViewportsOnly)
	{
		return TRUE;
	}

	if( Role>=ROLE_SimulatedProxy )
	{
		TickAuthoritative(DeltaSeconds);
	}
	
	// Update eyeheight and send visibility updates
	// with PVS, monsters look for other monsters, rather than sending msgs

	if( Role==ROLE_Authority && TickType==LEVELTICK_All )
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		TickPlayerVisibility(DeltaSeconds);
#else
		if( SightCounter < 0.0f )
		{
			if( IsProbing(NAME_EnemyNotVisible) )
			{
				CheckEnemyVisible();
			}
			SightCounter += 0.75f * SightCounterInterval + 0.5f * SightCounterInterval * appSRand();
		}

		SightCounter = SightCounter - DeltaSeconds;
		// for best performance, players show themselves to players and non-players (e.g. monsters),
		// and monsters show themselves to players
		// but monsters don't show themselves to each other
		// also

		if( Pawn && !Pawn->bHidden && !Pawn->bAmbientCreature )
		{
			ShowSelf();
		}
#endif
	}

	if ( Pawn != NULL )
	{
		UpdatePawnRotation();
	}
	return TRUE;
}

#if UE3_RETAIL_NATIVE_LOOKUP
void AController::TickPlayerVisibility(FLOAT DeltaSeconds)
{
	if (SightCounter < 0.f)
	{
		if (IsProbing(NAME_EnemyNotVisible))
		{
			CheckEnemyVisible();
		}
		SightCounter += 0.5f * SightCounterInterval * appSRand();
		SightCounter += 0.75f * SightCounterInterval;
	}
	SightCounter -= DeltaSeconds;
	if (Pawn != NULL && !Pawn->bHidden && !Pawn->bAmbientCreature)
	{
		ShowSelf();
	}
}
#endif

/** called on the server to force a physics update for a remotely controlled player that hasn't been sending timely updates */
void APlayerController::ForcePositionUpdate()
{
	checkSlow(Role == ROLE_Authority);
	checkSlow(RemoteRole == ROLE_AutonomousProxy);

	if (!Pawn->Velocity.IsZero())
	{
		Pawn->performPhysics(WorldInfo->TimeSeconds - ServerTimeStamp);
	}
	ServerTimeStamp = WorldInfo->TimeSeconds;
	TimeMargin = 0.f;
	MaxTimeMargin = ((AGameInfo *)(AGameInfo::StaticClass()->GetDefaultActor()))->MaxTimeMargin;
}

UBOOL APlayerController::CanIdleKick()
{
	return !( (Pawn != NULL && (!WorldInfo->Game->bKickLiveIdlers || Pawn->Physics != PHYS_Walking)) || !bShortConnectTimeOut || (PlayerReplicationInfo->bOnlySpectator && ViewTarget != this) || PlayerReplicationInfo->bOutOfLives 
			|| WorldInfo->Pauser != NULL || (WorldInfo->Game->bWaitingToStartMatch || WorldInfo->Game->bGameEnded || (WorldInfo->Game->NumPlayers < 2)) || PlayerReplicationInfo->bAdmin );
}

/*
PlayerControllers
Controllers are never animated, and do not look for an owner to be ticked before them
*/
UBOOL APlayerController::Tick( FLOAT DeltaSeconds, ELevelTick TickType )
{
	bTicked = GWorld->Ticked;

	GetViewTarget();
	if( (RemoteRole == ROLE_AutonomousProxy) && !IsLocalPlayerController() )
	{
		// kick idlers
		if (PlayerReplicationInfo != NULL && WorldInfo->Game != NULL && WorldInfo->Game->MaxIdleTime > 0.0f)
		{
			if (!CanIdleKick())
			{
				LastActiveTime = GWorld->GetTimeSeconds();
			}
			else if (WorldInfo->TimeSeconds - LastActiveTime > WorldInfo->Game->MaxIdleTime - 10.0f)
			{
				if (WorldInfo->TimeSeconds - LastActiveTime > WorldInfo->Game->MaxIdleTime)
				{
					WorldInfo->Game->eventKickIdler(this);
					LastActiveTime = WorldInfo->TimeSeconds - WorldInfo->Game->MaxIdleTime + 3.0f;
				}
				else
				{
					eventKickWarning();
				}
			}
		}

		// force physics update for clients that aren't sending movement updates in a timely manner 
		// this prevents cheats associated with artificially induced ping spikes
		if ( Pawn && !Pawn->bDeleteMe 
			&& (Pawn->Physics!=PHYS_None) && (Pawn->Physics != PHYS_RigidBody)
			&& (GWorld->GetTimeSeconds() - ServerTimeStamp > ::Max<FLOAT>(DeltaSeconds+0.06f,UCONST_MAXCLIENTUPDATEINTERVAL)) 
			&& (ServerTimeStamp != 0.f) )
		{
			ForcePositionUpdate();
		}

		// update viewtarget replicated info
		if (ViewTarget != Pawn && ViewTarget != NULL)
		{
            APawn* TargetPawn = ViewTarget->GetAPawn(); 
			if (TargetPawn != NULL)
			{
				TargetViewRotation = TargetPawn->eventGetViewRotation();
				TargetEyeHeight = TargetPawn->BaseEyeHeight;
			}
		}

		// Update the actor's script state code.
		ProcessState( DeltaSeconds );
		// Server handles timers for autonomous proxy.
		UpdateTimers( DeltaSeconds );
	}
	else if( Role>=ROLE_SimulatedProxy )
	{
		// Process PlayerTick with input.
		if ( !PlayerInput )
			eventInitInputSystem();

		for(INT InteractionIndex = 0;InteractionIndex < Interactions.Num();InteractionIndex++)
			if(Interactions(InteractionIndex))
				Interactions(InteractionIndex)->Tick(DeltaSeconds);

		if(PlayerInput)
			eventPlayerTick(DeltaSeconds);

		for(INT InteractionIndex = 0;InteractionIndex < Interactions.Num();InteractionIndex++)
			if(Interactions(InteractionIndex))
				Interactions(InteractionIndex)->Tick(-1.0f);

		// Update the actor's script state code.
		ProcessState( DeltaSeconds );

		UpdateTimers( DeltaSeconds );

		if ( bDeleteMe )
			return 1;

		// Perform physics.
		if( Physics!=PHYS_None && Role!=ROLE_AutonomousProxy )
			performPhysics( DeltaSeconds );

		// update viewtarget replicated info
		if( ViewTarget != Pawn )
		{
            APawn* TargetPawn = ViewTarget ? ViewTarget->GetAPawn() : NULL; 
			if ( TargetPawn )
			{
				SmoothTargetViewRotation(TargetPawn, DeltaSeconds);
			}
		}

		if( !bDeleteMe )
		{
			TickSpecial(DeltaSeconds);	// perform any tick functions unique to an actor subclass
		}
	}

	// Update eyeheight and send visibility updates
	// with PVS, monsters look for other monsters, rather than sending msgs
	if( Role==ROLE_Authority && TickType==LEVELTICK_All )
	{
		if( SightCounter < 0.0f )
		{
			SightCounter += SightCounterInterval;
		}
		SightCounter = SightCounter - DeltaSeconds;

		if( Pawn && !Pawn->bHidden )
		{
			ShowSelf();
		}
	}

	return 1;
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
/**
 * Tick host migration process.
 *
 * @param DeltaSeconds - The elapsed time between frames
 */
void UWorld::TickHostMigration(FLOAT DeltaSeconds)
{
	AWorldInfo* Info = GetWorldInfo();
	if (Info != NULL && 
		Info->PeerHostMigration.HostMigrationProgress != HostMigration_None &&
		Info->PeerHostMigration.HostMigrationProgress != HostMigration_Failed)
	{
		UBOOL bHostMigrationFailure = FALSE;

		Info->PeerHostMigration.HostMigrationElapsedTime += DeltaSeconds;
		if (Info->PeerHostMigration.HostMigrationElapsedTime >= Info->HostMigrationTimeout)
		{
			debugf(NAME_DevNet,TEXT("Timeout waiting for host migration. Host migration failed."));
			bHostMigrationFailure = TRUE;
		}
		else if (Info->PeerHostMigration.HostMigrationProgress == HostMigration_FindingNewHost)
		{	
			APlayerController* NetOwner = Info->GetALocalPlayerController();
			if (NetOwner != NULL && 
				NetOwner->BestNextHostPeers.Num() > 0)
			{
				// Determine if all peers have notified that their host connection was lost
				UBOOL bAllPeersLostConnectionToHost = TRUE;
				for (INT PeerIdx=0; PeerIdx < NetOwner->ConnectedPeers.Num(); PeerIdx++)
				{
					const FConnectedPeerInfo& PeerInfo = NetOwner->ConnectedPeers(PeerIdx);
					if (!PeerInfo.bLostConnectionToHost &&
						NetOwner->HasPeerConnection(PeerInfo.PlayerID))
					{
						bAllPeersLostConnectionToHost = FALSE;
						break;
					}
				}
				// Determine if the midpoint of the host migration process has been reached
				const UBOOL bIsMidpoint = Info->PeerHostMigration.HostMigrationElapsedTime > (Info->HostMigrationTimeout*0.5);
				
				// Initiate the host selection process on this client
				if (bAllPeersLostConnectionToHost || bIsMidpoint)
				{
					if (bAllPeersLostConnectionToHost)
					{
						debugf(NAME_DevNet,TEXT("Received notification from ALL peers as server disconnected. Selecting the new host."));
					}
					else
					{
						debugf(NAME_DevNet,TEXT("Reached midpoint but did not receive notification from ALL peers as server disconnected. Selecting the new host anyway."));						
					}					
					// Determine if this client should be the new host
					if (NetOwner->eventMigrateNewHost())
					{
						// Fixing bug that causes host ready to travel to be reset
						if (Info->PeerHostMigration.HostMigrationProgress != HostMigration_HostReadyToTravel)
						{
							Info->UpdateHostMigrationState(HostMigration_MigratingAsHost);
						}
						// Notify clients that we are the new host
						for (INT PeerIdx=0; PeerIdx < PeerNetDriver->ClientConnections.Num(); PeerIdx++)
						{
							UNetConnection* Connection = PeerNetDriver->ClientConnections(PeerIdx);
							FUniqueNetId PlayerId(EC_EventParm);
							FNetControlMessage<NMT_PeerNewHostFound>::Send(Connection,PlayerId);
							Connection->FlushNet(TRUE);
						}
					}
				}
			}
			else
			{
				debugf(NAME_DevNet,TEXT("No valid peers to migrate to. Host migration failed."));
				bHostMigrationFailure = TRUE;
			}
		}
		else if (Info->PeerHostMigration.HostMigrationProgress == HostMigration_HostReadyToTravel)
		{				
			Info->PeerHostMigration.HostMigrationTravelCountdown -= DeltaSeconds;
			if (Info->PeerHostMigration.HostMigrationTravelCountdown < 0)
			{
				GEngine->Exec(*FString::Printf(TEXT("start %s"),*Info->PeerHostMigration.HostMigrationTravelURL));
			}
		}

		// Send failure notification. This will fall back to normal disconnect handling.
		if (bHostMigrationFailure)
		{
			Info->PeerHostMigration.HostMigrationProgress = HostMigration_Failed;
			GEngine->SetProgress(PMT_PeerHostMigrationFailure,
					LocalizeError(TEXT("ConnectionFailed_Title"),TEXT("Engine")),
					LocalizeError(TEXT("ConnectionTimeout"),TEXT("Engine")));
		}
	}
}

#endif
/*-----------------------------------------------------------------------------
	Network server ticking individual client.
-----------------------------------------------------------------------------*/

#if !UE3_RETAIL_TD
#include "UnNetworkRelevance.inl"
#endif

/*-----------------------------------------------------------------------------
Demo Recording tick.
-----------------------------------------------------------------------------*/

#if !UE3_RETAIL_TD
static void DemoReplicateActor(AActor* Actor, UNetConnection* Connection, UBOOL IsNetClient)
{
	// All replicatable actors are assumed to be relevant for demo recording.
	if
		(	Actor
		&&	((IsNetClient && Actor->bTearOff) || Actor->RemoteRole != ROLE_None || (IsNetClient && Actor->Role != ROLE_None && Actor->Role != ROLE_Authority) || Actor->bForceDemoRelevant)
		&&  (!Actor->bNetTemporary || !Connection->SentTemporaries.ContainsItem(Actor))
		&& (Actor == Connection->Actor || Actor->GetAPlayerController() == NULL)
		)
	{
		// Create a new channel for this actor.
		UActorChannel* Channel = Connection->ActorChannels.FindRef( Actor );
		if( !Channel && Connection->PackageMap->SupportsObject(Actor->GetClass()) &&
			Connection->PackageMap->SupportsObject((Actor->IsStatic() || Actor->bNoDelete) ? Actor : Actor->GetArchetype()) &&
			((!Actor->IsStatic() && !Actor->bNoDelete) || Connection->ClientHasInitializedLevelFor(Actor)) )
		{
			// create a channel if possible
			Channel = (UActorChannel*)Connection->CreateChannel( CHTYPE_Actor, 1 );
			if (Channel != NULL)
			{
				Channel->SetChannelActor( Actor );
			}
		}
		if( Channel )
		{
			// Send it out!
			check(!Channel->Closing);
			if( Channel->IsNetReady(0) )
			{
				Actor->bDemoRecording = 1;
#if CLIENT_DEMO
				Actor->bClientDemoRecording = IsNetClient;
#endif
				UBOOL TornOff = 0;
				if(IsNetClient)
				{
					if( Actor->bTearOff && Actor->Role==ROLE_Authority && Actor->RemoteRole==ROLE_None )
					{
						TornOff = 1;
						Actor->RemoteRole = ROLE_SimulatedProxy;
					}
					else
						Exchange(Actor->RemoteRole, Actor->Role);
				}
				Channel->ReplicateActor();
				if(IsNetClient)
				{
					if( TornOff )
						Actor->RemoteRole = ROLE_None;
					else
						Exchange(Actor->RemoteRole, Actor->Role);
				}
				Actor->bDemoRecording = 0;
#if CLIENT_DEMO
				Actor->bClientDemoRecording = 0;
#endif
			}
		}
	}
}

INT UWorld::TickDemoRecord( FLOAT DeltaSeconds )
{
	UNetConnection* Connection = DemoRecDriver->ClientConnections(0);

	// if we're not also running "real" networking, we need to mark demorec channels dirty here
	if (NetDriver == NULL)
	{
		AActor* WorldInfoActor = GetWorldInfo();
		if( WorldInfoActor && WorldInfoActor->bNetDirty )
		{
			Connection->SetActorDirty(WorldInfoActor);
			WorldInfoActor->bNetDirty = 0;
		}

		for( FNetRelevantActorIterator It; It; ++It )
		{
			AActor* Actor = *It;
			if( Actor && Actor->bNetDirty )
			{
				if (Actor->RemoteRole != ROLE_None || Actor->bForceDemoRelevant)
				{
					Connection->SetActorDirty(Actor);
				}
				Actor->bNetDirty = 0;
			}
		}
	}

	UBOOL IsNetClient = (GetNetMode() == NM_Client);
	DemoReplicateActor(GetWorldInfo(), Connection, IsNetClient);
	for (FNetRelevantActorIterator It; It; ++It)
	{
		DemoReplicateActor(*It, Connection, IsNetClient);
	}
	return 1;
}

INT UWorld::TickDemoPlayback( FLOAT DeltaSeconds )
{
	if (GEngine->TransitionType==TT_Connecting && DemoRecDriver->ServerConnection->State != USOCK_Pending)
	{
		GEngine->TransitionType = TT_None;
		GEngine->SetProgress( PMT_Clear, TEXT(""),  TEXT("") );
	} 
	if( DemoRecDriver->ServerConnection->State==USOCK_Closed && DemoRecDriver->PlayCount==0 )
	{
		// Demo stopped playing
		GEngine->SetClientTravel( TEXT("?closed"), TRAVEL_Absolute );
	}

	// @todo demo: Somewhere handle playback with rendering disabled for timedemo?
	return 1;
}

#endif

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
/**
 *  Requests a one frame delay of Garbage Collection
 */
void UWorld::DelayGarbageCollection()
{
	bShouldDelayGarbageCollect = TRUE;
}

#endif
