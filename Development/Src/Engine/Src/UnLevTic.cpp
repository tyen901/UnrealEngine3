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

/*-----------------------------------------------------------------------------
	Helper classes.
-----------------------------------------------------------------------------*/

FNetViewer::FNetViewer(UNetConnection* InConnection, FLOAT DeltaSeconds)
	: InViewer(InConnection->Actor), Viewer(InConnection->Viewer)
{
	// Get viewer coordinates.
	ViewLocation = Viewer->Location;
	FRotator ViewRotation = InViewer->Rotation;
	InViewer->eventGetPlayerViewPoint(ViewLocation, ViewRotation);
	ViewDir = ViewRotation.Vector();

	// Compute ahead-vectors for prediction.
	FVector Ahead = FVector(0,0,0);
	if (InConnection->TickCount & 1)
	{
		FLOAT PredictSeconds = (InConnection->TickCount & 2) ? 0.4f : 0.9f;
		Ahead = PredictSeconds * Viewer->Velocity;
		if( Viewer->Base )
		{
			Ahead += PredictSeconds * Viewer->Base->Velocity;
		}
		if (!Ahead.IsZero())
		{
			FCheckResult Hit(1.0f);
			Hit.Location = ViewLocation + Ahead;
			GWorld->BSPLineCheck(Hit, NULL, Hit.Location, ViewLocation, FVector(0,0,0), TRACE_Visible);
			ViewLocation = Hit.Location;
		}
	}
}

//
// Priority sortable list.
//
struct FActorPriority
{
	INT			    Priority;	// Update priority, higher = more important.
	AActor*			Actor;		// Actor.
	UActorChannel*	Channel;	// Actor channel.
	FActorPriority()
	{}
	FActorPriority(UNetConnection* InConnection, UActorChannel* InChannel, AActor* InActor, const TArray<FNetViewer>& Viewers, UBOOL bLowBandwidth)
		: Actor(InActor), Channel(InChannel)
	{	
		FLOAT Time  = Channel ? (InConnection->Driver->Time - Channel->LastUpdateTime) : InConnection->Driver->SpawnPrioritySeconds;
		// take the highest priority of the viewers on this connection
		Priority = 0;
		for (INT i = 0; i < Viewers.Num(); i++)
		{
			Priority = Max<INT>(Priority, appRound(65536.0f * Actor->GetNetPriority(Viewers(i).ViewLocation, Viewers(i).ViewDir, Viewers(i).InViewer, InChannel, Time, bLowBandwidth)));
		}
	}
};

IMPLEMENT_COMPARE_POINTER( FActorPriority, UnLevTic, { return B->Priority - A->Priority; } )

UBOOL APawn::PlayerControlled()
{
	return ( IsLocallyControlled() && Controller != NULL && Controller->GetAPlayerController() );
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

/*-----------------------------------------------------------------------------
	Network client tick.
-----------------------------------------------------------------------------*/

void UWorld::TickNetClient( FLOAT DeltaSeconds )
{
	if( NetDriver->ServerConnection->State==USOCK_Open )
	{
		// Don't replicate any properties from client to server.
	}
	else if( NetDriver->ServerConnection->State==USOCK_Closed )
	{
		// don't throw errors for this connection if we have started a new one
		UGameEngine* GameEngine = Cast<UGameEngine>(GEngine);
		if (GameEngine == NULL || GameEngine->GPendingLevel == NULL)
		{
			// ask local player to display connection lost message
			GEngine->SetProgress(PMT_ConnectionFailure, LocalizeError(TEXT("ConnectionFailed_Title"), TEXT("Engine")), LocalizeError(TEXT("ConnectionFailed"), TEXT("Engine")));
		}
	}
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

/** returns whether this Actor should be considered relevant because it is visible through
 * the other side of any the passed in list of PortalTeleporters
 */
UBOOL AActor::IsRelevantThroughPortals(APlayerController* RealViewer)
{
	if (RealViewer->bCheckRelevancyThroughPortals)
	{
		FCheckResult Hit(1.0f);
		for (INT i = 0; i < RealViewer->VisiblePortals.Num(); i++)
		{
			if ( RealViewer->VisiblePortals(i).Destination != NULL &&
				GWorld->SingleLineCheck(Hit, this, Location, RealViewer->VisiblePortals(i).Destination->Location, TRACE_World | TRACE_StopAtAnyHit | TRACE_ComplexCollision) )
			{
				return TRUE;
			}
		}
	}

	return FALSE;
}

UBOOL AActor::IsNetRelevantFor(APlayerController* RealViewer, AActor* Viewer, const FVector& SrcLocation)
{
	if( bAlwaysRelevant || IsOwnedBy(Viewer) || IsOwnedBy(RealViewer) || this==Viewer || Viewer==Instigator )
	{
		return TRUE;
	}
	else if ( Base && (BaseSkelComponent || ((Base == Owner) && !bOnlyOwnerSee)) )
	{
		return Base->IsNetRelevantFor( RealViewer, Viewer, SrcLocation );
	}
	else if( (bHidden || bOnlyOwnerSee) && !bBlockActors )
	{
		return FALSE;
	}
	else
	{
		FCheckResult Hit(1.f);

		return ( GWorld->SingleLineCheck( Hit, this, SrcLocation, Location, TRACE_World|TRACE_StopAtAnyHit|TRACE_ComplexCollision, FVector(0.f,0.f,0.f) ) || IsRelevantThroughPortals(RealViewer));
	}
}

UBOOL AProjectile::IsNetRelevantFor(APlayerController* RealViewer, AActor* Viewer, const FVector& SrcLocation)
{
	if ((SrcLocation - Location).SizeSquared() > NetCullDistanceSquared)
	{
		return FALSE;
	}

	return Super::IsNetRelevantFor(RealViewer, Viewer, SrcLocation);
}

UBOOL APlayerController::IsNetRelevantFor(APlayerController* RealViewer, AActor* Viewer, const FVector& SrcLocation)
{
	return ( this==RealViewer );
}

UBOOL APawn::CacheNetRelevancy(UBOOL bIsRelevant, APlayerController* RealViewer, AActor* Viewer)
{
	bCachedRelevant = bIsRelevant;
	NetRelevancyTime = GWorld->GetTimeSeconds();
	LastRealViewer = RealViewer;
	LastViewer = Viewer;
	return bIsRelevant;
}

UBOOL APawn::IsNetRelevantFor(APlayerController* RealViewer, AActor* Viewer, const FVector& SrcLocation)
{
	if ( bAlwaysRelevant )
		return TRUE;
	if ( (NetRelevancyTime == GWorld->GetTimeSeconds()) && (RealViewer == LastRealViewer) && (Viewer == LastViewer) )
	{
		return bCachedRelevant;
	}
	if( IsOwnedBy(Viewer) || IsOwnedBy(RealViewer) || this==Viewer || Viewer==Instigator
		|| IsBasedOn(Viewer) || (Viewer && Viewer->IsBasedOn(this)) || RealViewer->bReplicateAllPawns 
		|| (Controller && ((Location - Viewer->Location).SizeSquared() < AlwaysRelevantDistanceSquared)) || HasAudibleAmbientSound(SrcLocation) )
		return CacheNetRelevancy(TRUE,RealViewer,Viewer);
	else if( (bHidden || bOnlyOwnerSee) && !bBlockActors ) 
		return CacheNetRelevancy(FALSE,RealViewer,Viewer);
	else if ( Base && (BaseSkelComponent || ((Base == Owner) && !bOnlyOwnerSee)) )
		return Base->IsNetRelevantFor( RealViewer, Viewer, SrcLocation );
	else
	{
#ifdef USE_DISTANCE_FOG_OCCLUSION
		// check distance fog
		if ( RealViewer->BeyondFogDistance(SrcLocation, Location) )
			return CacheNetRelevancy(false,RealViewer,Viewer);
#endif
		// check against BSP - check head and center
		//debugf(TEXT("Check relevance of %s"),*(PlayerReplicationInfo->PlayerName));
		FCheckResult Hit(1.f);
		if ( !GWorld->SingleLineCheck( Hit, this, Location + FVector(0.f,0.f,BaseEyeHeight), SrcLocation, TRACE_World|TRACE_StopAtAnyHit|TRACE_ComplexCollision, FVector(0.f,0.f,0.f) )
			&& !GWorld->SingleLineCheck( Hit, this, Location, SrcLocation, TRACE_World|TRACE_StopAtAnyHit|TRACE_ComplexCollision, FVector(0.f,0.f,0.f) )
			 && !IsRelevantThroughPortals(RealViewer) )
		{
			return CacheNetRelevancy(FALSE,RealViewer,Viewer);
		}
		return CacheNetRelevancy(TRUE,RealViewer,Viewer);
	}
}

UBOOL AVehicle::IsNetRelevantFor(APlayerController* RealViewer, AActor* Viewer, const FVector& SrcLocation)
{
	if ( bAlwaysRelevant )
		return TRUE;
	if ( (NetRelevancyTime == GWorld->GetTimeSeconds()) && (RealViewer == LastRealViewer) && (Viewer == LastViewer) )
		return bCachedRelevant;
	if( IsOwnedBy(Viewer) || IsOwnedBy(RealViewer) || this==Viewer || Viewer==Instigator
		|| IsBasedOn(Viewer) || (Viewer && Viewer->IsBasedOn(this))  || RealViewer->bReplicateAllPawns 
		|| (Controller && ((Location - Viewer->Location).SizeSquared() < AlwaysRelevantDistanceSquared)) || HasAudibleAmbientSound(SrcLocation) )
		return CacheNetRelevancy(TRUE,RealViewer,Viewer);
	else if( (bHidden || bOnlyOwnerSee) && !bBlockActors )
		return CacheNetRelevancy(FALSE,RealViewer,Viewer);
	else
	{
#ifdef USE_DISTANCE_FOG_OCCLUSION
		// check distance fog
		if ( RealViewer->BeyondFogDistance(SrcLocation, Location) )
			return CacheNetRelevancy(false,RealViewer,Viewer);
#endif
		if ( !CylinderComponent )
		{
			return CacheNetRelevancy(true,RealViewer,Viewer);
		}
		// check Location and collision bounds
		FCheckResult Hit(1.f);
		if ( GWorld->SingleLineCheck( Hit, this, Location + FVector(0.f,0.f,CylinderComponent->CollisionHeight), SrcLocation, TRACE_World|TRACE_StopAtAnyHit|TRACE_ComplexCollision, FVector(0.f,0.f,0.f) )
			|| GWorld->SingleLineCheck( Hit, this, Location, SrcLocation, TRACE_World|TRACE_StopAtAnyHit|TRACE_ComplexCollision, FVector(0.f,0.f,0.f) )
			 || IsRelevantThroughPortals(RealViewer) )
		{
			return CacheNetRelevancy(TRUE,RealViewer,Viewer);
		}
		if ( bDoExtraNetRelevancyTraces )
		{
			// check at corner points as well before failing
			FVector Y = ((Location - SrcLocation) ^ FVector(0.f, 0.f, 1.f)).SafeNormal();

			// randomize point somewhat so stopped vehicle can't worst case stay not relevant
			if ( GWorld->SingleLineCheck( Hit, this, Location + Y*(0.5f + 0.5*appFrand())*CylinderComponent->CollisionRadius + FVector(0.f,0.f,CylinderComponent->CollisionHeight), SrcLocation, TRACE_World|TRACE_StopAtAnyHit|TRACE_ComplexCollision, FVector(0.f,0.f,0.f))
				|| GWorld->SingleLineCheck( Hit, this, Location - Y*(0.5f + 0.5*appFrand())*CylinderComponent->CollisionRadius + FVector(0.f,0.f,CylinderComponent->CollisionHeight), SrcLocation, TRACE_World|TRACE_StopAtAnyHit|TRACE_ComplexCollision, FVector(0.f,0.f,0.f)) )
			{
				return CacheNetRelevancy(TRUE,RealViewer,Viewer);
			}
		}				
		return CacheNetRelevancy(FALSE,RealViewer,Viewer);
	}
}

/**
 * Process as many clients as allowed given Engine.NetClientTicksPerSecond, first building a list of actors to consider for relevancy checking,
 * and then attempting to replicate each actor for each connection that it is relevant to until the connection becomes saturated.
 *
 * NetClientTicksPerSecond is used to throttle how many clients are updated each frame, hoping to avoid saturating the server's upstream bandwidth, although
 * the current solution is far from optimal.  Ideally the throttling could be based upon the server connection becoming saturated, at which point each
 * connection is reduced to priority only updates, and spread out amongst several ticks.  Also might want to investigate eliminating the redundant consider/relevancy
 * checks for Actors that were successfully replicated for some channels but not all, since that would make a decent CPU optimization.
 */
INT UWorld::ServerTickClients( FLOAT DeltaSeconds )
{

	if ( NetDriver->ClientConnections.Num() == 0 )
		return 0;

	INT Updated=0;

	INT NumClientsToTick = NetDriver->ClientConnections.Num();
	// by default only throttle update for listen servers unless specified on the commandline
	static UBOOL bForceClientTickingThrottle = ParseParam(appCmdLine(),TEXT("limitclientticks"));
	if (bForceClientTickingThrottle || GWorld->GetWorldInfo()->NetMode == NM_ListenServer)
	{
		// determine how many clients to tick this frame based on GEngine->NetTickRate (always tick at least one client), double for lan play
		static FLOAT DeltaTimeOverflow = 0.f;
		// updates are doubled for lan play
		static UBOOL LanPlay = ParseParam(appCmdLine(),TEXT("lanplay"));
		//@todo - ideally we wouldn't want to tick more clients with a higher deltatime as that's not going to be good for performance and probably saturate bandwidth in hitchy situations, maybe 
		// come up with a solution that is greedier with higher framerates, but still won't risk saturating server upstream bandwidth
		FLOAT ClientUpdatesThisFrame = GEngine->NetClientTicksPerSecond * (DeltaSeconds + DeltaTimeOverflow) * (LanPlay ? 2.f : 1.f);
		NumClientsToTick = Min<INT>(NumClientsToTick,appTrunc(ClientUpdatesThisFrame));
		//debugf(TEXT("%2.3f: Ticking %d clients this frame, %2.3f/%2.4f"),GWorld->GetTimeSeconds(),NumClientsToTick,DeltaSeconds,ClientUpdatesThisFrame);
		if (NumClientsToTick == 0)
		{
			// if no clients are ticked this frame accumulate the time elapsed for the next frame
			DeltaTimeOverflow += DeltaSeconds;
			return 0;
		}
		DeltaTimeOverflow = 0.f;
	}

	INT NetRelevantActorCount = FActorIteratorBase::GetNetRelevantActorCount() + 2;

	FMemMark Mark(GMainThreadMemStack);
	// initialize connections
	UBOOL bFoundReadyConnection = FALSE; // whether we have at least one connection ready for property replication
	for( INT ConnIdx = 0; ConnIdx < NetDriver->ClientConnections.Num(); ConnIdx++ )
	{
		UNetConnection* Connection = NetDriver->ClientConnections(ConnIdx);
		check(Connection);
		check(Connection->State == USOCK_Pending || Connection->State == USOCK_Open || Connection->State == USOCK_Closed);
		checkSlow(Connection->GetUChildConnection() == NULL);

		// Handle not ready channels.
		//@note: we cannot add Connection->IsNetReady(0) here to check for saturation, as if that's the case we still want to figure out the list of relevant actors
		//			to reset their NetUpdateTime so that they will get sent as soon as the connection is no longer saturated
		if (Connection->Actor != NULL && Connection->State == USOCK_Open && (Connection->Driver->Time - Connection->LastReceiveTime < 1.5f))
		{
			bFoundReadyConnection = TRUE;
			Connection->Viewer = Connection->Actor->GetViewTarget();
			//@todo - eliminate this mallocs if the connection isn't going to actually be updated this frame (currently needed to verify owner relevancy below)
			Connection->OwnedConsiderList = new(GMainThreadMemStack,NetRelevantActorCount)AActor*;
			Connection->OwnedConsiderListSize = 0;

			for (INT ChildIdx = 0; ChildIdx < Connection->Children.Num(); ChildIdx++)
			{
				UNetConnection *Child = Connection->Children(ChildIdx);
				if (Child->Actor != NULL)
				{
					Child->Viewer = Child->Actor->GetViewTarget();
					Child->OwnedConsiderList = new(GMainThreadMemStack, NetRelevantActorCount) AActor*;
					Child->OwnedConsiderListSize = 0;
				}
				else
				{
					Child->Viewer = NULL;
				}
			}
		}
		else
		{
			Connection->Viewer = NULL;
			for (INT ChildIdx = 0; ChildIdx < Connection->Children.Num(); ChildIdx++)
			{
				Connection->Children(ChildIdx)->Viewer = NULL;
			}
		}
	}

	// early out if no connections are ready to receive data
	if (!bFoundReadyConnection)
	{
		return 0;
	}

	// make list of actors to consider to relevancy checking and replication
	AActor **ConsiderList = new(GMainThreadMemStack,NetRelevantActorCount)AActor*;
	INT ConsiderListSize = 0;

	// Add WorldInfo to consider list
	AWorldInfo* WorldInfo = GetWorldInfo();
	if (WorldInfo->RemoteRole != ROLE_None)
	{
		ConsiderList[0] = WorldInfo;
		ConsiderListSize++;
	}

	UBOOL bCPUSaturated		= FALSE;
	FLOAT ServerTickTime	= GEngine->GetMaxTickRate( DeltaSeconds );
	if ( ServerTickTime == 0.f )
	{
		ServerTickTime = DeltaSeconds;
	}
	else
	{
		ServerTickTime	= 1.f/ServerTickTime;
		bCPUSaturated	= DeltaSeconds > 1.2f * ServerTickTime;
	}

	//debugf(NAME_DevNetTraffic, TEXT("UWorld::ServerTickClients, Building ConsiderList %4.2f"), GWorld->GetTimeSeconds());

	for( FNetRelevantActorIterator It; It; ++It )
	{
		AActor* Actor = *It;
		if( (Actor->RemoteRole!=ROLE_None) && (Actor->bPendingNetUpdate || Actor->bForceNetUpdate || WorldInfo->TimeSeconds > Actor->NetUpdateTime) ) 
		{
			// if this actor isn't being considered due to a previous ServerTickClients() call where not all clients were able to replicate the actor
			if (!Actor->bPendingNetUpdate)
			{
				//debugf(NAME_DevNetTraffic, TEXT("actor %s requesting new net update, forced? %s, time: %2.3f"),*Actor->GetName(), Actor->bForceNetUpdate?TEXT("TRUE"):TEXT("FALSE"),WorldInfo->TimeSeconds);
				// then set the next update time
				Actor->NetUpdateTime = WorldInfo->TimeSeconds + appSRand() * ServerTickTime + 1.f/Actor->NetUpdateFrequency; // FIXME - cache 1/netupdatefreq
				// and mark when the actor first requested an update
				//@note: using NetDriver->Time because it's compared against UActorChannel.LastUpdateTime which also uses that value
				Actor->LastNetUpdateTime = NetDriver->Time;
			}
			/*
			else
			{
				debugf(TEXT("actor %s still pending update, time since update request: %2.3f"),*Actor->GetName(),WorldInfo->TimeSeconds-Actor->LastNetUpdateTime);
			}
			*/
			// clear the forced update flag
			Actor->bForceNetUpdate = FALSE;
			// and clear the pending update flag assuming all clients will be able to consider it
			Actor->bPendingNetUpdate = FALSE;
		
			// if this actor is always relevant, or relevant to any client
			if ( Actor->bAlwaysRelevant || !Actor->bOnlyRelevantToOwner ) 
			{
				// add it to the list to consider below
				ConsiderList[ConsiderListSize] = Actor;
				ConsiderListSize++;
			}
			else
			{
				AActor* ActorOwner = Actor->Owner;
				if ( !ActorOwner && (Actor->GetAPlayerController() || Actor->GetAPawn()) ) 
				{
					ActorOwner = Actor;
				}
				if ( ActorOwner )
				{
					// iterate through each connection (and child connections) looking for an owner for this actor
					for ( INT ConnIdx = 0; ConnIdx < NetDriver->ClientConnections.Num(); ConnIdx++ )
					{
						UNetConnection* ClientConnection = NetDriver->ClientConnections(ConnIdx);
						UNetConnection* Connection = ClientConnection;
						INT ChildIndex = 0;
						UBOOL bCloseChannel = TRUE;
						while (Connection != NULL)
						{
							if (Connection->Viewer != NULL)
							{
								if (ActorOwner == Connection->Actor || ActorOwner == Connection->Actor->Pawn || Connection->Viewer->IsRelevancyOwnerFor(Actor, ActorOwner, Connection->Actor))
								{
									Connection->OwnedConsiderList[Connection->OwnedConsiderListSize] = Actor;
									Connection->OwnedConsiderListSize++;
									bCloseChannel = FALSE;
								}
							}
							else
							{
								// don't ever close the channel if one or more child connections don't have a Viewer to check relevancy with
								bCloseChannel = FALSE;
							}
							// iterate to the next child connection if available
							Connection = (ChildIndex < ClientConnection->Children.Num()) ? ClientConnection->Children(ChildIndex++) : NULL;
						}
						// if it's not being considered, but there is an open channel for this actor already, close it
						if (bCloseChannel)
						{
							UActorChannel* Channel = ClientConnection->ActorChannels.FindRef(Actor);
							if (Channel != NULL && NetDriver->Time - Channel->RelevantTime >= NetDriver->RelevantTimeout)
							{
								Channel->Close();
							}
						}
					}
				}
			}
		}
		/*
		else
		{
			if( Actor->GetAPawn() && (Actor->RemoteRole!=ROLE_None) && (GWorld->GetTimeSeconds() <= Actor->NetUpdateTime) ) 
			{
				debugfSuppressed(NAME_DevNetTraffic, TEXT("%s skipped in considerlist because of NetUpdateTime %f"), *Actor->GetName(), (GWorld->GetTimeSeconds() - Actor->NetUpdateTime) );
			}
		}
		*/
	}

	for( INT i=0; i < NetDriver->ClientConnections.Num(); i++ )
	{
		UNetConnection* Connection = NetDriver->ClientConnections(i);

		// if this client shouldn't be ticked this frame
		if (i >= NumClientsToTick)
		{
			//debugf(TEXT("skipping update to %s"),*Connection->GetName());
			// then mark each considered actor as bPendingNetUpdate so that they will be considered again the next frame when the connection is actually ticked
			for (INT ConsiderIdx = 0; ConsiderIdx < ConsiderListSize; ConsiderIdx++)
			{
				AActor *Actor = ConsiderList[ConsiderIdx];
				// if the actor hasn't already been flagged by another connection,
				if (Actor != NULL && !Actor->bPendingNetUpdate)
				{
					// find the channel
					UActorChannel *Channel = Connection->ActorChannels.FindRef(Actor);
					// and if the channel last update time doesn't match the last net update time for the actor
					if (Channel != NULL && Channel->LastUpdateTime < Actor->LastNetUpdateTime)
					{
						//debugf(TEXT("flagging %s for a future update"),*Actor->GetName());
						// flag it for a pending update
						Actor->bPendingNetUpdate = TRUE;
					}
				}
			}
			// clear the time sensitive flag to avoid sending an extra packet to this connection
			Connection->TimeSensitive = FALSE;
		}
		else if (Connection->Viewer)
		{
			// send ClientAdjustment if necessary
			// we do this here so that we send a maximum of one per packet to that client; there is no value in stacking additional corrections
			if (Connection->Actor->PendingAdjustment.TimeStamp > 0.0f)
			{
				Connection->Actor->eventSendClientAdjustment();
			}
			for (INT j = 0; j < Connection->Children.Num(); j++)
			{
				if (Connection->Children(j)->Actor != NULL && Connection->Children(j)->Actor->PendingAdjustment.TimeStamp > 0.0f)
				{
					Connection->Children(j)->Actor->eventSendClientAdjustment();
				}
			}

			// Get list of visible/relevant actors.
			FLOAT PruneActors = 0.f;
			CLOCK_CYCLES(PruneActors);
			FMemMark RelevantActorMark(GMainThreadMemStack);
			NetTag++;
			Connection->TickCount++;

			// Set up to skip all sent temporary actors.
			INT j;
			for( j=0; j<Connection->SentTemporaries.Num(); j++ )
			{
				Connection->SentTemporaries(j)->NetTag = NetTag;
			}

			// set the replication viewers to the current connection (and children) so that actors can determine who is currently being considered for relevancy checks
			TArray<FNetViewer>& ConnectionViewers = WorldInfo->ReplicationViewers;
			ConnectionViewers.Reset();
			new(ConnectionViewers) FNetViewer(Connection, DeltaSeconds);
			for (j = 0; j < Connection->Children.Num(); j++)
			{
				if (Connection->Children(j)->Viewer != NULL)
				{
					new(ConnectionViewers) FNetViewer(Connection->Children(j), DeltaSeconds);
				}
			}

			// Make list of all actors to consider.
			INT					ConsiderCount	= 0;
			INT					NetRelevantCount = FActorIteratorBase::GetNetRelevantActorCount();
			FActorPriority* PriorityList = new(GMainThreadMemStack,NetRelevantCount+2)FActorPriority;
			FActorPriority** PriorityActors = new(GMainThreadMemStack,NetRelevantCount+2)FActorPriority*;

			// determine whether we should priority sort the list of relevant actors based on the saturation/bandwidth of the current connection
			//@note - if the server is currently CPU saturated then do not sort until framerate improves
			UBOOL bLowNetBandwidth = !bCPUSaturated && (Connection->CurrentNetSpeed/FLOAT(WorldInfo->Game->NumPlayers + GWorld->GetGameInfo()->NumBots) < 500.f );
			for (j = 0; j < ConnectionViewers.Num(); j++)
			{
				ConnectionViewers(j).InViewer->bWasSaturated = ConnectionViewers(j).InViewer->bWasSaturated && bLowNetBandwidth;
			}

			for( j=0; j<ConsiderListSize; j++ )
			{
				AActor* Actor = ConsiderList[j];
				if( Actor->NetTag!=NetTag )
				{
					//debugf(NAME_DevNetTraffic, TEXT("Consider %s alwaysrelevant %d frequency %f "),*Actor->GetName(), Actor->bAlwaysRelevant, Actor->NetUpdateFrequency);
					UActorChannel* Channel = Connection->ActorChannels.FindRef(Actor);
					if( Actor->bOnlyDirtyReplication 
					&&	Channel 
					&&	!Channel->ActorDirty 
					&&	Channel->Recent.Num() 
					&&	Channel->Dirty.Num() == 0 
					)
					{
						Channel->RelevantTime = NetDriver->Time;
					}
					else
					{
						Actor->NetTag                 = NetTag;
						PriorityList  [ConsiderCount] = FActorPriority(Connection, Channel, Actor, ConnectionViewers, bLowNetBandwidth);
						PriorityActors[ConsiderCount] = PriorityList + ConsiderCount;
						ConsiderCount++;
					}
				}
			}

			UNetConnection* NextConnection = Connection;
			INT ChildIndex = 0;
			while (NextConnection != NULL)
			{
				for (INT j = 0; j < NextConnection->OwnedConsiderListSize; j++)
				{
					AActor* Actor = NextConnection->OwnedConsiderList[j];
					//debugf(NAME_DevNetTraffic, TEXT("Consider owned %s always relevant %d frequency %f  "),*Actor->GetName(), Actor->bAlwaysRelevant,Actor->NetUpdateFrequency);
					if (Actor->NetTag != NetTag)
					{
						UActorChannel* Channel = Connection->ActorChannels.FindRef(Actor);
						if( Actor->bOnlyDirtyReplication
						&&	Channel
						&&	!Channel->ActorDirty
						&&	Channel->Recent.Num()
						&&	Channel->Dirty.Num() == 0 )
						{
							Channel->RelevantTime = NetDriver->Time;
						}
						else
						{
							Actor->NetTag                 = NetTag;
							PriorityList  [ConsiderCount] = FActorPriority(NextConnection, Channel, Actor, ConnectionViewers, bLowNetBandwidth);
							PriorityActors[ConsiderCount] = PriorityList + ConsiderCount;
							ConsiderCount++;
						}
					}
				}
				NextConnection->OwnedConsiderList = NULL;
				NextConnection->OwnedConsiderListSize = 0;

				NextConnection = (ChildIndex < Connection->Children.Num()) ? Connection->Children(ChildIndex++) : NULL;
			}

			FLOAT RelevantTime = 0.f;

			// Sort by priority
			Sort<USE_COMPARE_POINTER(FActorPriority,UnLevTic)>( PriorityActors, ConsiderCount );

			// Update all relevant actors in sorted order.
			UBOOL bNewSaturated = !Connection->IsNetReady(0);
			if (bNewSaturated)
			{
				j = 0;
			}
			else
			{
				//debugf(TEXT("START"));
				for (j = 0; j < ConsiderCount; j++)
				{
					UActorChannel* Channel     = PriorityActors[j]->Channel;
					//debugf(NAME_DevNetTraffic, TEXT(" Maybe Replicate %s"),*PriorityActors[j]->Actor->GetName());
					if ( !Channel || Channel->Actor ) //make sure didn't just close this channel
					{
						AActor*        Actor       = PriorityActors[j]->Actor;
						UBOOL          bIsRelevant = FALSE;

						// only check visibility on already visible actors every 1.0 + 0.5R seconds
						// bTearOff actors should never be checked
						if ( !Actor->bTearOff && (!Channel || NetDriver->Time-Channel->RelevantTime>1.f) )
						{
							for (INT k = 0; k < ConnectionViewers.Num(); k++)
							{
								if (Actor->IsNetRelevantFor(ConnectionViewers(k).InViewer, ConnectionViewers(k).Viewer, ConnectionViewers(k).ViewLocation))
								{
									bIsRelevant = TRUE;
									break;
								}
							}
						}
						
						// if the actor is now relevant or was recently relevant
						if( bIsRelevant || (Channel && NetDriver->Time-Channel->RelevantTime<NetDriver->RelevantTimeout) )
						{	
							// Find or create the channel for this actor.
							// we can't create the channel if the client is in a different world than we are
							// or the package map doesn't support the actor's class/archetype (or the actor itself in the case of serializable actors)
							// or it's an editor placed actor and the client hasn't initialized the level it's in
							if ( Channel == NULL && Connection->PackageMap->SupportsObject(Actor->GetClass()) &&
									Connection->PackageMap->SupportsObject((Actor->IsStatic() || Actor->bNoDelete) ? Actor : Actor->GetArchetype()) )
							{
								if (Connection->ClientWorldPackageName == GWorld->GetOutermost()->GetFName() && Connection->ClientHasInitializedLevelFor(Actor))
								{
									// Create a new channel for this actor.
									Channel = (UActorChannel*)Connection->CreateChannel( CHTYPE_Actor, 1 );
									if( Channel )
									{
										Channel->SetChannelActor( Actor );
									}
								}
								// if we couldn't replicate it for a reason that should be temporary, and this Actor is updated very infrequently, make sure we update it again soon
								else if (Actor->NetUpdateFrequency < 1.0f)
								{
									//debugf(NAME_DevNetTraffic, TEXT("Unable to replicate %s"),*Actor->GetName());
									Actor->NetUpdateTime = WorldInfo->TimeSeconds + 0.2f * appFrand();
								}
							}

							if( Channel )
							{
								// if it is relevant then mark the channel as relevant for a short amount of time
								if( bIsRelevant )
								{
									Channel->RelevantTime = NetDriver->Time + 0.5f * appSRand();
								}
								// if the channel isn't saturated
								if( Channel->IsNetReady(0) )
								{
									// replicate the actor
									//debugf(NAME_DevNetTraffic, TEXT("- Replicate %s"),*Actor->GetName());
									Channel->ReplicateActor();
									Updated++;
								}
								else
								{							
									//debugf(NAME_DevNetTraffic, TEXT("- Channel saturated, forcing pending update for %s"),*Actor->GetName());
									// otherwise force this actor to be considered in the next tick again
									Actor->bForceNetUpdate = TRUE;
								}
								// second check for channel saturation
								if (!Connection->IsNetReady(0))
								{
									bNewSaturated = TRUE;
									break;
								}
							}
						}
						// otherwise close the actor channel if it exists for this connection
						else if ( Channel != NULL )
						{
							//debugf(TEXT("- Closing channel for no longer relevant actor %s"),*Actor->GetName());
							Channel->Close();

							// streamingServer
							///////////////////Actor->Attached can be null
							// attachments may not be relevant anymore either
							for ( INT k=0; k<Actor->Attached.Num(); k++ )
							{
								if ( Actor->Attached(k) && !Actor->Attached(k)->bAlwaysRelevant 
									&& (Actor->Attached(k)->BaseSkelComponent || ((Actor == Actor->Attached(k)->Owner) && !Actor->Attached(k)->bOnlyOwnerSee)) )
								{
									UChannel *AttachedChannel = Connection->ActorChannels.FindRef(Actor->Attached(k));
									if ( AttachedChannel )
									{
										AttachedChannel->Close();
									}
								}
							}
						}
					}
				}
			}
			for (INT k = 0; k < ConnectionViewers.Num(); k++)
			{
				ConnectionViewers(k).InViewer->bWasSaturated = bNewSaturated;
			}

			// relevant actors that could not be processed this frame are marked to be considered for next frame
			for ( INT k=j; k<ConsiderCount; k++ )
			{
				AActor* Actor = PriorityActors[k]->Actor;
				UActorChannel* Channel = PriorityActors[k]->Channel;
				
				debugfSuppressed(NAME_DevNetTraffic, TEXT("Saturated. %s"), *Actor->GetName());
				if (Channel != NULL && NetDriver->Time - Channel->RelevantTime <= 1.f)
				{
					//debugf(NAME_DevNetTraffic, TEXT(" Saturated. Mark %s NetUpdateTime to be checked for next tick"), *Actor->GetName());
					Actor->bPendingNetUpdate = TRUE;
				}
				else
				{
					for (INT h = 0; h < ConnectionViewers.Num(); h++)
					{
						if (Actor->IsNetRelevantFor(ConnectionViewers(h).InViewer, ConnectionViewers(h).Viewer, ConnectionViewers(h).ViewLocation))
						{
							//debugf(NAME_DevNetTraffic, TEXT(" Saturated. Mark %s NetUpdateTime to be checked for next tick"), *Actor->GetName());
							Actor->bPendingNetUpdate = TRUE;
							if (Channel != NULL)
							{
								Channel->RelevantTime = NetDriver->Time + 0.5f * appSRand();
							}
							break;
						}
					}
				}
			}
			RelevantActorMark.Pop();
			UNCLOCK_CYCLES(RelevantTime);
			//debugf(NAME_DevNetTraffic, TEXT("Potential %04i ConsiderList %03i ConsiderCount %03i Prune=%01.4f Relevance=%01.4f"),NetRelevantCount, 
			//			ConsiderListSize, ConsiderCount, PruneActors * GSecondsPerCycle * 1000.f,RelevantTime * GSecondsPerCycle * 1000.f);
		}
	}
	// shuffle the list of connections if not all connections were ticked
	if (NumClientsToTick < NetDriver->ClientConnections.Num())
	{
		INT NumConnectionsToMove = NumClientsToTick;
		while (NumConnectionsToMove > 0)
		{
			// move all the ticked connections to the end of the list so that the other connections are considered first for the next frame
			UNetConnection *Connection = NetDriver->ClientConnections(0);
			NetDriver->ClientConnections.Remove(0,1);
			NetDriver->ClientConnections.AddItem(Connection);
			NumConnectionsToMove--;
		}
	}
	Mark.Pop();
	return Updated;
}

/*-----------------------------------------------------------------------------
	Network server tick.
-----------------------------------------------------------------------------*/

void UNetConnection::SetActorDirty(AActor* DirtyActor )
{
	if( Actor && State==USOCK_Open )
	{
		UActorChannel* Channel = ActorChannels.FindRef(DirtyActor);
		if ( Channel )
			Channel->ActorDirty = true;
	}
}

void UWorld::TickNetServer( FLOAT DeltaSeconds )
{
	// Update all clients.
	INT Updated=0;

	// first, set which channels have dirty actors (need replication)
	AActor* WorldInfoActor = GetWorldInfo();
	if( WorldInfoActor && WorldInfoActor->bNetDirty )
	{
		for( INT j=NetDriver->ClientConnections.Num()-1; j>=0; j-- )
			NetDriver->ClientConnections(j)->SetActorDirty(WorldInfoActor);
		if (DemoRecDriver != NULL && DemoRecDriver->ClientConnections.Num() > 0)
		{
			DemoRecDriver->ClientConnections(0)->SetActorDirty(WorldInfoActor);
		}
		WorldInfoActor->bNetDirty = 0;
	}

	for( FNetRelevantActorIterator It; It; ++It )
	{
		AActor* Actor = *It;
		if( Actor && Actor->bNetDirty )
		{
			if (Actor->RemoteRole != ROLE_None)
			{
				for( INT j=NetDriver->ClientConnections.Num()-1; j>=0; j-- )
				{
					NetDriver->ClientConnections(j)->SetActorDirty(Actor);
				}
			}
			if (DemoRecDriver != NULL && (Actor->RemoteRole != ROLE_None || Actor->bForceDemoRelevant) && DemoRecDriver->ClientConnections.Num() > 0)
			{
				DemoRecDriver->ClientConnections(0)->SetActorDirty(Actor);
			}
			Actor->bNetDirty = 0;
		}
	}
	Updated = ServerTickClients( DeltaSeconds );

	// Log message.
	if( appTrunc(GWorld->GetTimeSeconds()-DeltaSeconds)!=appTrunc(GWorld->GetTimeSeconds()) )
	{
		debugf( NAME_Title, LocalizeSecure(LocalizeProgress(TEXT("RunningNet"),TEXT("Engine")), *GetWorldInfo()->Title, *URL.Map, NetDriver->ClientConnections.Num()) );
	}
}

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
