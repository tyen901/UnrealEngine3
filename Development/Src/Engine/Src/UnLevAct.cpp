/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnNet.h"
#include "EngineAnimClasses.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineMeshClasses.h"
#include "UnPhysicalMaterial.h"
#include "DemoRecording.h"
#include "EngineAIClasses.h"
#include "UnTerrain.h"

#if WITH_NOVODEX
#include "UnNovodexSupport.h"
#if WITH_APEX
#include <NxModuleDestructible.h>
#include <NxApexDefs.h>
#endif
#endif

// LOOKING_FOR_PERF_ISSUES
#define PERF_MOVEACTOR_STATS (0)

DECLARE_CYCLE_STAT(TEXT("Farmove Actor Time"),STAT_FarMoveActorTime,STATGROUP_Game);

#if LINE_CHECK_TRACING

/** Is tracking enabled */
INT LineCheckTracker::bIsTrackingEnabled = FALSE;
/** If this count is nonzero, dump the log when we exceed this number in any given frame */
INT LineCheckTracker::TraceCountForSpikeDump = 0;
/** Number of traces recorded this frame */
INT LineCheckTracker::CurrentCountForSpike = 0;

FStackTracker* LineCheckTracker::LineCheckStackTracker = NULL;
FScriptStackTracker* LineCheckTracker::LineCheckScriptStackTracker = NULL;

/** Updates an existing call stack trace with new data for this particular call*/
static void LineCheckUpdateFn(const FStackTracker::FCallStack& CallStack, void* UserData)
{
	if (UserData)
	{
		//Callstack has been called more than once, aggregate the data
		LineCheckTracker::FLineCheckData* NewLCData = static_cast<LineCheckTracker::FLineCheckData*>(UserData);
		LineCheckTracker::FLineCheckData* OldLCData = static_cast<LineCheckTracker::FLineCheckData*>(CallStack.UserData);

		OldLCData->Flags |= NewLCData->Flags;
		OldLCData->IsNonZeroExtent |= NewLCData->IsNonZeroExtent;

		if (NewLCData->LineCheckObjsMap.Num() > 0)
		{
			for (TMap<const FName, LineCheckTracker::FLineCheckData::LineCheckObj>::TConstIterator It(NewLCData->LineCheckObjsMap); It; ++It)
			{
				const LineCheckTracker::FLineCheckData::LineCheckObj &NewObj = It.Value();

				LineCheckTracker::FLineCheckData::LineCheckObj * OldObj = OldLCData->LineCheckObjsMap.Find(NewObj.ObjectName);
				if (OldObj)
				{
					OldObj->Count += NewObj.Count;
				}
				else
				{
					OldLCData->LineCheckObjsMap.Set(NewObj.ObjectName, NewObj);
				}
			}
		}
	}
}

/** After the stack tracker reports a given stack trace, it calls this function
*  which appends data particular to line checks
*/
static void LineCheckReportFn(const FStackTracker::FCallStack& CallStack, QWORD TotalStackCount, FOutputDevice& Ar)
{
	//Output to a csv file any relevant data
	LineCheckTracker::FLineCheckData* const LCData = static_cast<LineCheckTracker::FLineCheckData*>(CallStack.UserData);
	if (LCData)
	{
		FString UserOutput = LINE_TERMINATOR TEXT(",,,");
		UserOutput += (LCData->IsNonZeroExtent ? TEXT( "NonZeroExtent") : TEXT("ZeroExtent"));

		if (LCData->Flags & TRACE_StopAtAnyHit)
		{
			UserOutput += TEXT(" TRACE_StopAtAnyHit");
		}
		else if (LCData->Flags & TRACE_SingleResult)
		{
			UserOutput += TEXT(" TRACE_SingleResult");
		}
		else if (LCData->Flags & TRACE_ComplexCollision)
		{
			UserOutput += TEXT(" TRACE_ComplexCollision");
		}   
		else if (LCData->Flags & TRACE_AllComponents)
		{
			UserOutput += TEXT(" TRACE_AllComponents");
		}

		for (TMap<const FName, LineCheckTracker::FLineCheckData::LineCheckObj>::TConstIterator It(LCData->LineCheckObjsMap); It; ++It)
		{
			UserOutput += LINE_TERMINATOR TEXT(",,,");
			const LineCheckTracker::FLineCheckData::LineCheckObj &CurObj = It.Value();
			UserOutput += FString::Printf(TEXT("%s (%d) : %s"), *CurObj.ObjectName.ToString(), CurObj.Count, *CurObj.DetailedInfo);
		}

		UserOutput += LINE_TERMINATOR TEXT(",,,");
		
		Ar.Log(*UserOutput);
	}
}

/** Called at the beginning of each frame to check/reset spike count */
void LineCheckTracker::Tick()
{
	if(bIsTrackingEnabled && LineCheckStackTracker)
	{
		//Spike logging is enabled
		if (TraceCountForSpikeDump > 0)
		{
			//Dump if we exceeded the threshold this frame
			if (CurrentCountForSpike > TraceCountForSpikeDump)
			{
				DumpLineChecks(5);
			}
			//Reset for next frame
			ResetLineChecks();
		}

		CurrentCountForSpike = 0;
	}
}

/** Set the value which, if exceeded, will cause a dump of the line checks this frame */
void LineCheckTracker::SetSpikeMinTraceCount(INT MinTraceCount)
{
	TraceCountForSpikeDump = Max(0, MinTraceCount);
	debugf(TEXT("Line trace spike count is %d."), TraceCountForSpikeDump);
}

/** Dump out the results of all line checks called in the game since the last call to ResetLineChecks() */
void LineCheckTracker::DumpLineChecks(INT Threshold)
{
	if( LineCheckStackTracker )
	{
		const FString Filename = FString::Printf(TEXT("%sLineCheckLog-%s.csv"), *appGameLogDir(), *appSystemTimeString());
		FOutputDeviceFile OutputFile(*Filename);
		LineCheckStackTracker->DumpStackTraces( Threshold, OutputFile );
		OutputFile.TearDown();
	}

	if( LineCheckScriptStackTracker )
	{
		const FString Filename = FString::Printf(TEXT("%sScriptLineCheckLog-%s.csv"), *appGameLogDir(), *appSystemTimeString());
		FOutputDeviceFile OutputFile(*Filename);
		LineCheckScriptStackTracker->DumpStackTraces( Threshold, OutputFile );
		OutputFile.TearDown();
	}
}

/** Reset the line check stack tracker (calls appFree() on all user data pointers)*/
void LineCheckTracker::ResetLineChecks()
{
	if( LineCheckStackTracker )
	{
		LineCheckStackTracker->ResetTracking();
	}

	if( LineCheckScriptStackTracker )
	{
		LineCheckScriptStackTracker->ResetTracking();
	}
}

/** Turn line check stack traces on and off, does not reset the actual data */
void LineCheckTracker::ToggleLineChecks()
{
	bIsTrackingEnabled = !bIsTrackingEnabled;
	debugf(TEXT("Line tracing is now %s."), bIsTrackingEnabled ? TEXT("enabled") : TEXT("disabled"));
	
	CurrentCountForSpike = 0;
	if (LineCheckStackTracker == NULL)
	{
		appInitStackWalking();
		LineCheckStackTracker = new FStackTracker(LineCheckUpdateFn, LineCheckReportFn);
	}

	if (LineCheckScriptStackTracker == NULL)
	{
		LineCheckScriptStackTracker = new FScriptStackTracker();
	}

	LineCheckStackTracker->ToggleTracking();
	LineCheckScriptStackTracker->ToggleTracking();
}

/** Captures a single stack trace for a line check */
void LineCheckTracker::CaptureLineCheck(INT LineCheckFlags, const FVector* Extent, const FFrame* ScriptStackFrame, const UObject * Object)
{
	if (LineCheckStackTracker == NULL || LineCheckScriptStackTracker == NULL)
	{
		return;
	}

	if (ScriptStackFrame)
	{
		INT EntriesToIgnore = 0;
		LineCheckScriptStackTracker->CaptureStackTrace(ScriptStackFrame, EntriesToIgnore);
	}
	else
	{		   
		FLineCheckData* const LCData = static_cast<FLineCheckData*>(appMalloc(sizeof(FLineCheckData)));
		appMemset(LCData, 0, sizeof(FLineCheckData));
		LCData->Flags = LineCheckFlags;
		LCData->IsNonZeroExtent = (Extent && !Extent->IsZero()) ? TRUE : FALSE;
		FLineCheckData::LineCheckObj LCObj;
		if (Object)
		{
			LCObj = FLineCheckData::LineCheckObj(Object->GetFName(), 1, Object->GetDetailedInfo());
		}
		else
		{
			LCObj = FLineCheckData::LineCheckObj(NAME_None, 1, TEXT("Unknown"));
		}
		
		LCData->LineCheckObjsMap.Set(LCObj.ObjectName, LCObj);		

		INT EntriesToIgnore = 3;
		LineCheckStackTracker->CaptureStackTrace(EntriesToIgnore, static_cast<void*>(LCData));
		//Only increment here because execTrace() will lead to here also
		CurrentCountForSpike++;
	}
}
#endif //LINE_CHECK_TRACING

/*-----------------------------------------------------------------------------
	World/ Level/ Actor GC verification.
-----------------------------------------------------------------------------*/

/**
 * Verifies that there are no unreachable actor references. Registered as post GC callback.
 */
void VerifyNoUnreachableActorsReferenced()
{
#if VERIFY_NO_UNREACHABLE_OBJECTS_ARE_REFERENCED
	// Don't perform work in the Editor or during the exit purge.
	extern UBOOL GShouldVerifyGCAssumptions;
	if( !GIsEditor && !GExitPurge && GShouldVerifyGCAssumptions )
	{
		UBOOL bNoUnreachableReferences = TRUE;

		// Some operations can only be performed with a valid GWorld.
		if( GWorld )
		{
			// Iterate over all streaming levels and check them as well. This is a superset of the 
			// actor iterator used above as it contains levels that are loaded but not visible. We
			// can only do this if there actually is a world object.
			AWorldInfo* const WorldInfo = GWorld->GetWorldInfo();
			for( INT LevelIndex=0; LevelIndex<WorldInfo->StreamingLevels.Num(); LevelIndex++ )
			{
				ULevelStreaming* StreamingLevel = WorldInfo->StreamingLevels(LevelIndex);
				if( StreamingLevel && StreamingLevel->LoadedLevel )
				{
					ULevel* Level = StreamingLevel->LoadedLevel;
					// Iterate over all actors in the level and make sure neither of them references an
					// unreachable object or is unreachable itself.
					for( INT ActorIndex=0; ActorIndex<Level->Actors.Num(); ActorIndex++ )
					{
						AActor* Actor = Level->Actors(ActorIndex);
						if( Actor )
						{
							bNoUnreachableReferences = Actor->VerifyNoUnreachableReferences() && bNoUnreachableReferences;
						}
					}
				}
			}
		}
		
		// If there is no pending incremental purge it means that all ULevel objects are fair game.
		if( !UObject::IsIncrementalPurgePending() )
		{
			// Iterate over all levels in memory.
			for( TObjectIterator<ULevel> It; It; ++It )
			{
				ULevel* Level = *It;
				check( !Level->HasAnyFlags( RF_Unreachable ) );
				// Iterate over all actors in the level and make sure neither of them references an
				// unreachable object or is unreachable itself.
				for( INT ActorIndex=0; ActorIndex<Level->Actors.Num(); ActorIndex++ )
				{
					AActor* Actor = Level->Actors(ActorIndex);
					if( Actor )
					{
						bNoUnreachableReferences = Actor->VerifyNoUnreachableReferences() && bNoUnreachableReferences;
					}
				}
			}
		}
		check( bNoUnreachableReferences );
	}
#endif
}

IMPLEMENT_POST_GARBAGE_COLLECTION_CALLBACK( DUMMY_VerifyNoUnreachableActorsReferenced, VerifyNoUnreachableActorsReferenced, GCCB_POST_VerifyNoUnreachableActorsReferenced );

/*-----------------------------------------------------------------------------
	Level actor management.
-----------------------------------------------------------------------------*/


/**
 * PERF_ISSUE_FINDER
 *
 * Actors should not have more than one Collision Component. 
 *
 * Turn this on to check if actors have more than one collision component (most should not, 
 * but can easily happen accidentally)
 * Having more than one is going to cause extra collision checks.
 *
 **/
//#define PERF_DEBUG_CHECKCOLLISIONCOMPONENTS 1


/**
 * PERF_ISSUE_FINDER
 *
 * Move Actor should not take a long time to execute.  If it is then then there is probably something wrong.
 *
 * Turn this on to have the engine log out when a specific actor is taking longer than 
 * PERF_SHOW_MOVEACTOR_TAKING_LONG_TIME_AMOUNT to move.  This is a great way to catch cases where
 * collision has been enabled but it should not have been.  Or if a specific actor is doing something evil
 *
 **/
//#define PERF_SHOW_MOVEACTOR_TAKING_LONG_TIME 1
const static FLOAT PERF_SHOW_MOVEACTOR_TAKING_LONG_TIME_AMOUNT = 2.0f; // modify this value to look at larger or smaller sets of "bad" actors

// LOOKING_FOR_PERF_ISSUES
#define PERF_SHOW_MULTI_PAWN_SPAWN_FRAMES (TRUE && !FINAL_RELEASE)

#if !FINAL_RELEASE
/** Array showing names of pawns spawned this frame. */
TArray<FString>	ThisFramePawnSpawns;
#endif

//
// Create a new actor. Returns the new actor, or NULL if failure.
//
#if !UE3_RETAIL_NATIVE_LOOKUP
#include "UnWorldSpawn.inl"
#endif

/**
 * Cleans up anything that needs cleaning up before the Level Transition.
 *
 * Destroys actors marked as bKillDuringLevelTransition. 
 */
void UWorld::CleanUpBeforeLevelTransition()
{
	// Unmount the PersistentFaceFXAnimSet
	SetPersistentFaceFXAnimSet(NULL);

	// Kill actors we are supposed to remove reference to during e.g. seamless map transitions.
	for( INT ActorIndex=0; ActorIndex<PersistentLevel->Actors.Num(); ActorIndex++ )
	{
		AActor* Actor = PersistentLevel->Actors(ActorIndex);
		if( Actor && Actor->bKillDuringLevelTransition )
		{
			DestroyActor( Actor );
		}
	}
}


/*-----------------------------------------------------------------------------
	Level actor moving/placing.
-----------------------------------------------------------------------------*/

//
// Try to place an actor that has moved a long way.  This is for
// moving actors through teleporters, adding them to levels, and
// starting them out in levels.  The results of this function is independent
// of the actor's current location and rotation.
//
// If the actor doesn't fit exactly in the location specified, tries
// to slightly move it out of walls and such.
//
// Returns 1 if the actor has been successfully moved, or 0 if it couldn't fit.
//
// Updates the actor's Zone and PhysicsVolume.
//
UBOOL UWorld::FarMoveActor( AActor* Actor, const FVector& DestLocation, UBOOL test, UBOOL bNoCheck, UBOOL bAttachedMove )
{
	SCOPE_CYCLE_COUNTER(STAT_FarMoveActorTime);

	check(Actor!=NULL);
	if( (Actor->IsStatic() || !Actor->bMovable) && HasBegunPlay() )
		return FALSE;
	if ( test && (Actor->Location == DestLocation) )
		return TRUE;

#if !FINAL_RELEASE
	// Check to see if this move is illegal during this tick group
	if (InTick && TickGroup == TG_DuringAsyncWork && Actor->bBlockActors && !test)
	{
		debugf(NAME_Error,TEXT("Can't move collidable actor (%s) during async work!"),*Actor->GetName());
	}
#endif

	FVector prevLocation = Actor->Location;
	FVector newLocation = DestLocation;
	INT result = 1;

	if (!bNoCheck && (Actor->bCollideWorld || (Actor->bCollideWhenPlacing && (GetNetMode() != NM_Client))) )
		result = FindSpot(Actor->GetCylinderExtent(), newLocation, Actor->bCollideComplex
#if !UE3_RETAIL_NATIVE_LOOKUP
			, Actor
#endif
			);

	if (result && !test && !bNoCheck && !Actor->bNoEncroachCheck)
		result = !CheckEncroachment( Actor, newLocation, Actor->Rotation, 0);
	
	if( prevLocation != Actor->Location && !test && !Actor->IsEncroacher() ) // CheckEncroachment moved this actor (teleported), we're done
	{
		// todo: ensure the actor was placed back into the collision hash
		//debugf(TEXT("CheckEncroachment moved this actor, we're done!"));
		//farMoveStackCnt--;
		return result;
	}
	
	if( result )
	{
		//move based actors and remove base unles this farmove was done as a test
		if ( !test )
		{
			Actor->bJustTeleported = true;
			if ( !bAttachedMove )
				Actor->SetBase(NULL);
			for ( INT i=0; i<Actor->Attached.Num(); i++ )
			{
				if ( Actor->Attached(i) )
				{
					FarMoveActor(Actor->Attached(i), newLocation + Actor->Attached(i)->Location - prevLocation, FALSE, bNoCheck, TRUE);
				}
			}
		}
		Actor->Location = newLocation;
	}

	if (!test)
	{
		// Update any collision components.  If we are in the Tick phase, only update components with collision.
		Actor->ForceUpdateComponents( GWorld->InTick );

		// update relative location (it can change since it's a world-space offset, not local space)
		if (bAttachedMove)
		{
			if( Actor->Base && !Actor->bHardAttach && Actor->Physics != PHYS_Interpolating && !Actor->BaseSkelComponent )
			{
				Actor->RelativeLocation = Actor->Location - Actor->Base->Location;
			}
	}

		if (Actor->bCollideActors)
	{
		// touch actors
		Actor->FindTouchingActors();
	}
	}

	// Set the zone after moving, so that if a PhysicsVolumeChange or ActorEntered/ActorLeaving message
	// tries to move the actor, the hashing will be correct.
	if( result )
	{
		Actor->SetZone( test,0 );
	}

	return result;
}

//////////////////////////////////////////////////////////////////////////
// MOVEACTOR PROFILING CODE

#if !FINAL_RELEASE && PERF_MOVEACTOR_STATS
extern UBOOL GShouldLogOutAFrameOfMoveActor;

/** 
 *	Class to start/stop timer when it goes outside MoveActor scope.
 *	We keep all results from different MoveActor calls until we reach the top level, and then print them all out.
 *	That way we can show totals before breakdown, and not pollute timings with log time.
 */
class FScopedMoveActorTimer
{
	/** Struct to contain one temporary MoveActor timing, until we finish entire move and can print it out. */
	struct FMoveTimer
	{
		AActor* Actor;
		FVector Delta;
		DOUBLE Time;
		INT Depth;
		UBOOL bDidLineCheck;
		UBOOL bDidEncroachCheck;
	};

	/** Array of all moves within one 'outer' move. */
	static TArray<FMoveTimer> Moves;
	/** Current depth in movement hierarchy */
	static INT Depth;

	/** Time that this scoped move started. */
	DOUBLE	StartTime;
	/** Index into Moves array to put results of this MoveActor timing. */
	INT		MoveIndex;
public:

	/** If we did a line check during this MoveActor. */
	UBOOL	bDidLineCheck;
	/** If we did an encroach check during this MoveActor. */
	UBOOL	bDidEncroachCheck;

	FScopedMoveActorTimer(AActor* Actor, const FVector& Delta)
		: StartTime(0.0)
	    , MoveIndex(-1)
	    , bDidLineCheck(FALSE)
		, bDidEncroachCheck(FALSE)
	{
		if(GShouldLogOutAFrameOfMoveActor)
		{
			// Add new entry to temp results array, and save actor and current stack depth
			MoveIndex = Moves.AddZeroed(1);
			Moves(MoveIndex).Actor = Actor;
			Moves(MoveIndex).Depth = Depth;
			Moves(MoveIndex).Delta = Delta;
			Depth++;

			StartTime = appSeconds(); // Start timer.
		}
	}

	~FScopedMoveActorTimer()
	{
		if(GShouldLogOutAFrameOfMoveActor)
		{
			// Record total time MoveActor took
			const DOUBLE TakeTime = appSeconds() - StartTime;

			check(Depth > 0);
			check(MoveIndex < Moves.Num());

			// Update entry with timing results
			Moves(MoveIndex).Time = TakeTime;
			Moves(MoveIndex).bDidLineCheck = bDidLineCheck;
			Moves(MoveIndex).bDidEncroachCheck = bDidEncroachCheck;

			Depth--;

			// Reached the top of the move stack again - output what we accumulated!
			if(Depth == 0)
			{
				for(INT MoveIdx=0; MoveIdx<Moves.Num(); MoveIdx++)
				{
					const FMoveTimer& Move = Moves(MoveIdx);

					// Build indentation
					FString Indent;
					for(INT i=0; i<Move.Depth; i++)
					{
						Indent += TEXT("  ");
					}

					debugf(TEXT("MOVE%s - %s %5.2fms (%f %f %f) %d %d %s"), *Indent, *Move.Actor->GetName(), Move.Time * 1000.f, Move.Delta.X, Move.Delta.Y, Move.Delta.Z, Move.bDidLineCheck, Move.bDidEncroachCheck, *Move.Actor->GetDetailedInfo());
				}

				// Clear moves array
				Moves.Reset();
			}
		}
	}

};

// Init statics
TArray<FScopedMoveActorTimer::FMoveTimer>	FScopedMoveActorTimer::Moves;
INT											FScopedMoveActorTimer::Depth = 0;

#endif //  !FINAL_RELEASE && PERF_MOVEACTOR_STATS

#include "UnWorldMoveActor.inl"

/**
  * Only call bump event if other is a pawn
  */
void AKActorFromStatic::NotifyBump(AActor *Other, UPrimitiveComponent* OtherComp, const FVector &HitNormal)
{
	if ( Other && Other->GetAPawn() )
	{
		eventBump(Other, OtherComp, HitNormal);
	}
}

/** 
 *	Calculates the relative transform between the actor and its base if it has one.
 *	This transform will then be enforced in the game.
 */
/**
 * Creates offsets for locations based on the editor grid size and active viewport.
 */
FVector AActor::CreateLocationOffset(UBOOL bDuplicate, UBOOL bOffsetLocations, INT ViewportType, FLOAT GridSize) const
{
	const FLOAT Offset = static_cast<FLOAT>( bOffsetLocations ? GridSize : 0 );
	FVector LocationOffset(Offset,Offset,Offset);
	if ( bDuplicate && ((ELevelViewportType)ViewportType != LVT_None) )
	{
		switch( (ELevelViewportType)ViewportType )
		{
		case LVT_OrthoXZ:
			LocationOffset = FVector(Offset,0.f,Offset);
			break;
		case LVT_OrthoYZ:
			LocationOffset = FVector(0.f,Offset,Offset);
			break;
		default:
			LocationOffset = FVector(Offset,Offset,0.f);
			break;
		}
	}
	return LocationOffset;
}

/** NavMesh PathConstraint and PathGoalEvaluator pools */
/**
 * Will retrieve a constraint of the given class from the cache, or create a new one and add it to the cache if none exists
 * @param ConstraintClass - class of constraint to retrieve
 * @param Requestor		  - the hanlde that needs the class
 * @return - the retrieved constraint
 */
UNavMeshPathConstraint* AWorldInfo::GetNavMeshPathConstraintFromCache(class UClass* ConstraintClass,class UNavigationHandle* Requestor)
{
	FNavMeshPathConstraintCacheDatum* Datum = NavMeshPathConstraintCache.Find(ConstraintClass);
	// if we found an existing datum, find a free instance
	if(Datum != NULL)
	{
	}
	else
	{
		FNavMeshPathConstraintCacheDatum TmpDatum(EC_EventParm);
		Datum = &NavMeshPathConstraintCache.Set(ConstraintClass,TmpDatum);

	}
	checkSlowish(Datum != NULL);

	if(Datum->ListIdx >= UCONST_MAX_INSTANCES_PER_CLASS)
	{
		checkSlowish(0 && "(CONSTRAINT) Hit path constraint constraint cache instance cap!");
		Datum->ListIdx=0;
	}

	if(Datum->List[Datum->ListIdx] == NULL)
	{
		Datum->List[Datum->ListIdx] = Cast<UNavMeshPathConstraint>(StaticConstructObject( ConstraintClass ));
	}

	UNavMeshPathConstraint* ChosenConstraint = Datum->List[Datum->ListIdx];
	Datum->ListIdx++;

	ChosenConstraint->eventRecycle();
	return ChosenConstraint;
}

/**
 * Will retrieve a path goal evaluator from the cache or create a new one if none yet exists
 * @param GoalEvalClass - class of goal to retrieve 
 * @param Requestor - handle requesting the goal evaluator
 * @return - the goal evaluator found in the cache
 */
UNavMeshPathGoalEvaluator* AWorldInfo::GetNavMeshPathGoalEvaluatorFromCache(class UClass* GoalEvalClass,class UNavigationHandle* Requestor)
{
	FNavMeshPathGoalEvaluatorCacheDatum* Datum = NavMeshPathGoalEvaluatorCache.Find(GoalEvalClass);

	// if we found an existing datum, find a free instance
	if(Datum != NULL)
	{
	}
	else
	{
		FNavMeshPathGoalEvaluatorCacheDatum TmpDatum(EC_EventParm);
		Datum = &NavMeshPathGoalEvaluatorCache.Set(GoalEvalClass,TmpDatum);
	}
	checkSlowish(Datum != NULL);

	if(Datum->ListIdx >= UCONST_MAX_INSTANCES_PER_CLASS)
	{
		checkSlowish(0 && "(GOAL) Hit path goal evaluator cache instance cap!");
		Datum->ListIdx=0;
	}

	if(Datum->List[Datum->ListIdx] == NULL)
	{
		Datum->List[Datum->ListIdx] = Cast<UNavMeshPathGoalEvaluator>(StaticConstructObject( GoalEvalClass ));
	}

	UNavMeshPathGoalEvaluator* ChosenConstraint = Datum->List[Datum->ListIdx];

	Datum->ListIdx++;

	ChosenConstraint->eventRecycle();
	return ChosenConstraint;
}

/**
 * This will release constraints/goal evals allocated to any handles back into the pool
 */
void AWorldInfo::ReleaseCachedConstraintsAndEvaluators()
{
	for(TMap< UClass*, FNavMeshPathConstraintCacheDatum >::TIterator It(NavMeshPathConstraintCache);It;++It)
	{
		FNavMeshPathConstraintCacheDatum& Datum = It.Value();
		Datum.ListIdx=0;
	}

	for(TMap< UClass*, FNavMeshPathGoalEvaluatorCacheDatum >::TIterator It(NavMeshPathGoalEvaluatorCache);It;++It)
	{
		FNavMeshPathGoalEvaluatorCacheDatum& Datum = It.Value();
		Datum.ListIdx=0;
	}
}


/**
 * Overidden to Track path constraint/goal evaluator references 
 */
void AWorldInfo::AddReferencedObjects( TArray<UObject*>& ObjectArray )
{
	Super::AddReferencedObjects(ObjectArray);

	for(TMap< UClass*, FNavMeshPathConstraintCacheDatum >::TIterator It(NavMeshPathConstraintCache);It;++It)
	{
		FNavMeshPathConstraintCacheDatum& Datum = It.Value();
		for(INT Idx=0;Idx<UCONST_MAX_INSTANCES_PER_CLASS;++Idx)
		{
			if(Datum.List[Idx] != NULL)
			{
				AddReferencedObject(ObjectArray,Datum.List[Idx]);
			}
		}
	}

	for(TMap< UClass*, FNavMeshPathGoalEvaluatorCacheDatum >::TIterator It(NavMeshPathGoalEvaluatorCache);It;++It)
	{
		FNavMeshPathGoalEvaluatorCacheDatum& Datum = It.Value();
		for(INT Idx=0;Idx<UCONST_MAX_INSTANCES_PER_CLASS;++Idx)
		{
			if(Datum.List[Idx] != NULL)
			{
				AddReferencedObject(ObjectArray,Datum.List[Idx]);
			}
		}
	}
}

void AWorldInfo::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	if (Ar.Ver() < VER_INTEGRATED_LIGHTMASS)
	{
		bUseGlobalIllumination = FALSE;
	}

#if WITH_EDITORONLY_DATA
	if (Ar.Ver() < VER_INTEGRATED_LIGHTMASS)
	{
		// Copy the deprecated LightmassLevelSettings if they are present.
		if (LMLevelSettings_DEPRECATED != NULL)
		{
			LightmassSettings.NumIndirectLightingBounces = LMLevelSettings_DEPRECATED->NumIndirectLightingBounces;
			LightmassSettings.EnvironmentColor = LMLevelSettings_DEPRECATED->EnvironmentColor;
			LightmassSettings.EnvironmentIntensity = LMLevelSettings_DEPRECATED->EnvironmentIntensity;
			LightmassSettings.EmissiveBoost = LMLevelSettings_DEPRECATED->EmissiveBoost;
			LightmassSettings.DiffuseBoost = LMLevelSettings_DEPRECATED->DiffuseBoost;
			LightmassSettings.SpecularBoost = LMLevelSettings_DEPRECATED->SpecularBoost;
			LightmassSettings.bUseAmbientOcclusion = LMLevelSettings_DEPRECATED->bUseAmbientOcclusion;
			LightmassSettings.bVisualizeAmbientOcclusion = LMLevelSettings_DEPRECATED->bVisualizeAmbientOcclusion;
			LightmassSettings.DirectIlluminationOcclusionFraction = LMLevelSettings_DEPRECATED->DirectIlluminationOcclusionFraction;
			LightmassSettings.IndirectIlluminationOcclusionFraction = LMLevelSettings_DEPRECATED->IndirectIlluminationOcclusionFraction;
			LightmassSettings.OcclusionExponent = LMLevelSettings_DEPRECATED->OcclusionExponent;
			LightmassSettings.FullyOccludedSamplesFraction = LMLevelSettings_DEPRECATED->FullyOccludedSamplesFraction;
			LightmassSettings.MaxOcclusionDistance = LMLevelSettings_DEPRECATED->MaxOcclusionDistance;
		}
	}
#endif // WITH_EDITORONLY_DATA

	// add references to path constraints/goal evals in the pool
	if( Ar.IsObjectReferenceCollector() )
	{
		for(TMap< UClass*, FNavMeshPathConstraintCacheDatum >::TIterator It(NavMeshPathConstraintCache);It;++It)
		{
			FNavMeshPathConstraintCacheDatum& Datum = It.Value();
			for(INT Idx=0;Idx<UCONST_MAX_INSTANCES_PER_CLASS;++Idx)
			{
				if(Datum.List[Idx] != NULL)
				{
					Ar << Datum.List[Idx];
				}
			}
		}

		for(TMap< UClass*, FNavMeshPathGoalEvaluatorCacheDatum >::TIterator It(NavMeshPathGoalEvaluatorCache);It;++It)
		{
			FNavMeshPathGoalEvaluatorCacheDatum& Datum = It.Value();
			for(INT Idx=0;Idx<UCONST_MAX_INSTANCES_PER_CLASS;++Idx)
			{
				if(Datum.List[Idx] != NULL)
				{
					Ar << Datum.List[Idx];
				}
			}
		};
	}

#if WITH_EDITORONLY_DATA
	if (!Ar.IsLoading() && !Ar.IsSaving())
	{
		// To reference LandscapeInfo
		Ar << LandscapeInfoMap;
	}
#endif
}
// -- end Pathconstraint /Goaleval pooling

/**
* Called after this instance has been serialized.
*/
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void AWorldInfo::PostLoad()
{
	Super::PostLoad();

	// Force to be blocking, needed for BSP.
	bBlockActors = TRUE;

	// clamp desaturation to 0..1 (fixup for old data)
	DefaultPostProcessSettings.Scene_Desaturation = Clamp(DefaultPostProcessSettings.Scene_Desaturation, 0.f, 1.f);
	ULinkerLoad* LODLinkerLoad = GetLinker();
	
	if (LODLinkerLoad && (LODLinkerLoad->Ver() < VER_COLORGRADING2))
	{
		// Before the override flag was introduced the override state was derived if the texture was actually defined.
		DefaultPostProcessSettings.bOverride_Scene_ColorGradingLUT = DefaultPostProcessSettings.ColorGrading_LookupTable != 0;
	}

	// Make sure that 'always loaded' maps are first in the array

	TArray<ULevelStreaming*> AlwaysLoadedLevels;
	// Iterate over each LevelStreaming object
	for( INT LevelIndex=StreamingLevels.Num()-1; LevelIndex>=0; LevelIndex-- )
	{
		// See if its an 'always loaded' one
		ULevelStreamingAlwaysLoaded* AlwaysLoadedLevel = Cast<ULevelStreamingAlwaysLoaded>( StreamingLevels(LevelIndex) );
		if(AlwaysLoadedLevel)
		{
			// If it is, add to out list (preserving order), and remove from main list
			AlwaysLoadedLevels.InsertItem(AlwaysLoadedLevel, 0);
			StreamingLevels.Remove(LevelIndex);
		}
	}

	// Now make new array that starts with 'always loaded' levels, followed by the rest
	TArray<ULevelStreaming*> NewStreamingLevels = AlwaysLoadedLevels;
	NewStreamingLevels.Append( StreamingLevels );
	// And use that for the new StreamingLevels array
	StreamingLevels = NewStreamingLevels;

#if WITH_APEX
	if ( GApexManager )
	{
		// NOTE: One WorldInfo will override another. Whichever WorldInfo gets loaded last, wins.
		physx::apex::NxModuleDestructible *DestructibleModule = GApexManager->GetModuleDestructible();
		if ( DestructibleModule  )
		{
			if ( DestructibleSettings.MaxChunkIslandCount >= 0 )
			{
				DestructibleModule->setMaxDynamicChunkIslandCount( DestructibleSettings.MaxChunkIslandCount );
			}
			else
			{
				DestructibleModule->setMaxDynamicChunkIslandCount( GSystemSettings.ApexDestructionMaxChunkIslandCount );
			}
			if ( DestructibleSettings.MaxShapeCount >= 0 )
			{
				DestructibleModule->setMaxChunkCount( DestructibleSettings.MaxShapeCount );
			}
			else
			{
				DestructibleModule->setMaxChunkCount( GSystemSettings.ApexDestructionMaxShapeCount );
			}

			if ( DestructibleSettings.bOverrideMaxChunkSeparationLOD )
			{
				DestructibleModule->setMaxChunkSeparationLOD( DestructibleSettings.MaxChunkSeparationLOD );
			}
			else
			{
				DestructibleModule->setMaxChunkSeparationLOD( GSystemSettings.ApexDestructionMaxChunkSeparationLOD );
			}
		}
	}
#endif

#if WITH_NOVODEX
	if( GNovodexSDK != NULL )
	{
		GNovodexSDK->setParameter(NX_SKIN_WIDTH, DefaultSkinWidth);
	}
#endif

#if WITH_EDITORONLY_DATA
	if (GetLinker() && (GetLinker()->Ver() < VER_RENAMED_GROUPS_TO_LAYERS))
	{
		VisibleLayers = VisibleGroups_DEPRECATED;
	}
#endif // WITH_EDITORONLY_DATA
}
#endif

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
/** Utility for returning the ULevelStreaming object for a particular sub-level, specified by package name */
ULevelStreaming* AWorldInfo::GetLevelStreamingForPackageName(FName InPackageName)
{
	// iterate over each level streaming object
	for( INT LevelIndex=0; LevelIndex<StreamingLevels.Num(); LevelIndex++ )
	{
		ULevelStreaming* LevelStreaming = WorldInfo->StreamingLevels(LevelIndex);
		// see if name matches
		if(LevelStreaming && LevelStreaming->PackageName == InPackageName)
		{
			// it doesn, return this one
			return LevelStreaming;
		}
	}

	// failed to find one
	return NULL;
}
#endif

/**
 * Called when a property on this object has been modified externally
 *
 * @param PropertyThatChanged the property that was modified
 */
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void AWorldInfo::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;
	if (PropertyThatChanged)
	{
		if (PropertyThatChanged->GetName()==TEXT("bForceNoPrecomputedLighting") && bForceNoPrecomputedLighting)
		{
			appMsgf(AMT_OK, TEXT("bForceNoPrecomputedLighting is now enabled, build lighting once to propagate the change (will remove existing precomputed lighting data)."));
		}
		else if (PropertyThatChanged->GetName()==TEXT("CharacterLitIndirectBrightness")
			|| PropertyThatChanged->GetName()==TEXT("CharacterLitIndirectContrastFactor")
			|| PropertyThatChanged->GetName()==TEXT("CharacterShadowedIndirectBrightness")
			|| PropertyThatChanged->GetName()==TEXT("CharacterShadowedIndirectContrastFactor")
			|| PropertyThatChanged->GetName()==TEXT("CharacterLightingContrastFactor"))
		{
			// Reattach all light environments to propagate the change
			TComponentReattachContext<UDynamicLightEnvironmentComponent> LightEnvReattach;
		}
#if WITH_NOVODEX
		else if (PropertyThatChanged->GetName()==TEXT("DefaultSkinWidth"))
		{
			DefaultSkinWidth = Max( DefaultSkinWidth, 0.0f );
			if( GNovodexSDK != NULL )
			{
				GNovodexSDK->setParameter(NX_SKIN_WIDTH, DefaultSkinWidth);
			}
		}
#endif	// WITH_NOVODEX
	}

	// Reassociate levels in case we changed streaming behavior. Editor-only!
	if( GIsEditor )
	{
		// Load and associate levels if necessary.
		GWorld->FlushLevelStreaming();

		// Remove all currently visible levels.
		for( INT LevelIndex=0; LevelIndex<StreamingLevels.Num(); LevelIndex++ )
		{
			ULevelStreaming* StreamingLevel = StreamingLevels(LevelIndex);
			if( StreamingLevel 
			&&	StreamingLevel->LoadedLevel 
			&&	StreamingLevel->bIsVisible )
			{
				GWorld->RemoveFromWorld( StreamingLevel );
			}
		}

		// Load and associate levels if necessary.
		GWorld->FlushLevelStreaming();

		// Update the level browser so it always contains valid data
		if( GCallbackEvent )
		{
			GCallbackEvent->Send( CALLBACK_WorldChange );
		}
	}

	// clamp desaturation to 0..1
	DefaultPostProcessSettings.Scene_Desaturation = Clamp(DefaultPostProcessSettings.Scene_Desaturation, 0.f, 1.f);

	LightmassSettings.NumIndirectLightingBounces = Clamp(LightmassSettings.NumIndirectLightingBounces, 0, 100);
	LightmassSettings.StaticLightingLevelScale = Clamp(LightmassSettings.StaticLightingLevelScale, .001f, 1000.0f);
	LightmassSettings.EmissiveBoost = Max(LightmassSettings.EmissiveBoost, 0.0f);
	LightmassSettings.DiffuseBoost = Max(LightmassSettings.DiffuseBoost, 0.0f);
	LightmassSettings.SpecularBoost = Max(LightmassSettings.SpecularBoost, 0.0f);
	LightmassSettings.IndirectNormalInfluenceBoost = Clamp(LightmassSettings.IndirectNormalInfluenceBoost, 0.0f, 0.8f);
	LightmassSettings.DirectIlluminationOcclusionFraction = Clamp(LightmassSettings.DirectIlluminationOcclusionFraction, 0.0f, 1.0f);
	LightmassSettings.IndirectIlluminationOcclusionFraction = Clamp(LightmassSettings.IndirectIlluminationOcclusionFraction, 0.0f, 1.0f);
	LightmassSettings.OcclusionExponent = Max(LightmassSettings.OcclusionExponent, 0.0f);
	LightmassSettings.FullyOccludedSamplesFraction = Clamp(LightmassSettings.FullyOccludedSamplesFraction, 0.0f, 1.0f);
	LightmassSettings.MaxOcclusionDistance = Max(LightmassSettings.MaxOcclusionDistance, 0.0f);

	// Ensure texture size is power of two between 512 and 4096.
	PackedLightAndShadowMapTextureSize = Clamp<UINT>( appRoundUpToPowerOfTwo( PackedLightAndShadowMapTextureSize ), 512, 4096 );

	if (PropertyThatChanged)
	{
		UBOOL bRedraw = FALSE;
		if (PropertyThatChanged->GetName()==TEXT("bUseGlobalIllumination"))
		{
			FGlobalComponentReattachContext ReattachAll;
			bRedraw = TRUE;
		}
		if (bRedraw)
		{
			GCallbackEvent->Send(CALLBACK_RedrawAllViewports);
		}
	}

	if (GWorld->PersistentLevel->GetWorldInfo() == this)
	{
		const FLinearColor PreviewColor = bUseGlobalIllumination ? LightmassSettings.EnvironmentIntensity * FLinearColor(LightmassSettings.EnvironmentColor) : FLinearColor::Black;
		GWorld->Scene->UpdatePreviewSkyLightColor(PreviewColor);
		GWorld->Scene->SetImageReflectionEnvironmentTexture(ImageReflectionEnvironmentTexture, ImageReflectionEnvironmentColor, ImageReflectionEnvironmentRotation);

		if (GIsEditor)
		{
			GEngine->DeferredCommands.AddUniqueItem(TEXT("UpdateLandscapeSetup"));
		}
	}
	
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

#if !UE3_RETAIL_NATIVE_LOOKUP
/**
 * Finds the post process settings to use for a given view location, taking into account the world's default
 * settings and the post process volumes in the world.
 * @param	ViewLocation			Current view location.
 * @param	bUseVolumes				Whether to use the world's post process volumes
 * @param	OutPostProcessSettings	Upon return, the post process settings for a camera at ViewLocation.
 * @return	If the settings came from a post process volume, the post process volume is returned.
 */
APostProcessVolume* AWorldInfo::GetPostProcessSettings(const FVector& ViewLocation,UBOOL bUseVolumes,FPostProcessSettings& OutPostProcessSettings)
{
	APostProcessVolume* Volume = NULL;
	if( bUseVolumes )
	{
		// Find the highest priority volume encompassing the current view location. This is made easier by the linked
		// list being sorted by priority. @todo: it remains to be seen whether we should trade off sorting for constant
		// time insertion/ removal time via e.g. TLinkedList.
		Volume = HighestPriorityPostProcessVolume;
		while( Volume )
		{
			// Volume encompasses, break out of loop.
			if( Volume->bEnabled && Volume->Encompasses( ViewLocation ) )
			{
				break;
			}
			// Volume doesn't encompass location, further traverse linked list.
			else
			{
				Volume = Volume->NextLowerPriorityVolume;
			}
		}
	}

	{
		// If first level is a FakePersistentLevel (see CommitMapChange for more info)
		// then use its world info for post process settings
		AWorldInfo* CurrentWorldInfo = this;
		if( StreamingLevels.Num() > 0 &&
			StreamingLevels(0) &&
			StreamingLevels(0)->LoadedLevel && 
			StreamingLevels(0)->IsA(ULevelStreamingPersistent::StaticClass()) )
		{
			CurrentWorldInfo = StreamingLevels(0)->LoadedLevel->GetWorldInfo();
		}

		OutPostProcessSettings = CurrentWorldInfo->DefaultPostProcessSettings;
	}

	if(Volume)
	{
		Volume->Settings.OverrideSettingsFor(OutPostProcessSettings);
	}

	return Volume;
}
#endif

/** Checks whether modulate-better shadows are allowed in this world. */
UBOOL AWorldInfo::GetAllowTemporalAA() const
{
	const AWorldInfo* CurrentWorldInfo = this;
	if( StreamingLevels.Num() > 0 &&
		StreamingLevels(0) &&
		StreamingLevels(0)->LoadedLevel && 
		StreamingLevels(0)->IsA(ULevelStreamingPersistent::StaticClass()) )
	{
		CurrentWorldInfo = StreamingLevels(0)->LoadedLevel->GetWorldInfo();
	}

	return CurrentWorldInfo->bAllowTemporalAA;
}

FLinearColor AWorldInfo::GetEnvironmentColor() const
{
	const AWorldInfo* CurrentWorldInfo = this;
	if( StreamingLevels.Num() > 0 &&
		StreamingLevels(0) &&
		StreamingLevels(0)->LoadedLevel && 
		StreamingLevels(0)->IsA(ULevelStreamingPersistent::StaticClass()) )
	{
		CurrentWorldInfo = StreamingLevels(0)->LoadedLevel->GetWorldInfo();
	}

	return FLinearColor(CurrentWorldInfo->LightmassSettings.EnvironmentColor) * CurrentWorldInfo->LightmassSettings.EnvironmentIntensity;
}

/**
 * Finds the reverb settings to use for a given view location, taking into account the world's default
 * settings and the reverb volumes in the world.
 *
 * @param	ViewLocation			Current view location.
 * @param	OutReverbSettings		[out] Upon return, the reverb settings for a camera at ViewLocation.
 * @param	OutInteriorSettings		[out] Upon return, the interior settings for a camera at ViewLocation.
 * @return							If the settings came from a reverb volume, the reverb volume's object index is returned.
 */
INT AWorldInfo::GetAudioSettings( const FVector& ViewLocation, FReverbSettings* OutReverbSettings, FInteriorSettings* OutInteriorSettings )
{
	INT Index = -1;
	// Find the highest priority volume encompassing the current view location. This is made easier by the linked
	// list being sorted by priority. @todo: it remains to be seen whether we should trade off sorting for constant
	// time insertion/ removal time via e.g. TLinkedList.
	AReverbVolume* Volume = HighestPriorityReverbVolume;
	while( Volume )
	{
		// Volume encompasses, break out of loop.
		if (Volume->bEnabled && Volume->Encompasses(ViewLocation))
		{
			break;
		}
		// Volume doesn't encompass location, further traverse linked list.
		else
		{
			Volume = Volume->NextLowerPriorityVolume;
		}
	}

	if( Volume )
	{
		if( OutReverbSettings )
		{
			*OutReverbSettings = Volume->Settings;
		}

		if( OutInteriorSettings )
		{
			*OutInteriorSettings = Volume->AmbientZoneSettings;
		}

		Index = Volume->GetIndex();
	}
	else
	{
		// If first level is a FakePersistentLevel (see CommitMapChange for more info)
		// then use its world info for reverb settings
		AWorldInfo* CurrentWorldInfo = this;
		if( StreamingLevels.Num() > 0 &&
			StreamingLevels( 0 ) &&
			StreamingLevels( 0 )->LoadedLevel && 
			StreamingLevels( 0 )->IsA( ULevelStreamingPersistent::StaticClass() ) )
		{
			CurrentWorldInfo = StreamingLevels( 0 )->LoadedLevel->GetWorldInfo();
		}

		if( OutReverbSettings )
		{
			*OutReverbSettings = CurrentWorldInfo->DefaultReverbSettings;
		}

		if( OutInteriorSettings )
		{
			*OutInteriorSettings = CurrentWorldInfo->DefaultAmbientZoneSettings;
		}
	}

	return( Index );
}

/** Returns TRUE if the given position is inside any AMassiveLODOverrideVolume in the world. */
UBOOL AWorldInfo::IsInsideMassiveLODVolume(const FVector& Location) const
{
	for (INT VolumeIndex = 0; VolumeIndex < MassiveLODOverrideVolumes.Num(); VolumeIndex++)
	{
		if (MassiveLODOverrideVolumes(VolumeIndex) && MassiveLODOverrideVolumes(VolumeIndex)->Encompasses(Location))
		{
			return TRUE;
		}
	}
	return FALSE;
}

/**
 * Sets bMapNeedsLightingFullyRebuild to the specified value.  Marks the worldinfo package dirty if the value changed.
 *
 * @param	bInMapNeedsLightingFullyRebuild			The new value.
 */
void AWorldInfo::SetMapNeedsLightingFullyRebuilt(UBOOL bInMapNeedsLightingFullyRebuild)
{
	check(IsInGameThread());
	if ( bMapNeedsLightingFullyRebuilt != bInMapNeedsLightingFullyRebuild )
	{
		// Save the lighting invalidation for transactions.
		Modify();

		bMapNeedsLightingFullyRebuilt = bInMapNeedsLightingFullyRebuild;
	}
	// Update last time unbuilt lighting was encountered.
	if ( bMapNeedsLightingFullyRebuilt )
	{
		LastTimeUnbuiltLightingWasEncountered = GCurrentTime;
	}
}
