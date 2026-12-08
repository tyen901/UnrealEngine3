/*=============================================================================
	UnParticleComponent.cpp: Particle component implementation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineParticleClasses.h"
#include "EngineMaterialClasses.h"
#include "LevelUtils.h"

#include "EngineSequenceClassesProfile.h"
#include "EngineAnimClasses.h"
#include "DynamicLightEnvironmentComponent.h"

IMPLEMENT_CLASS(AEmitter);
#if !UE3_RETAIL_TD
IMPLEMENT_CLASS(AEmitterCameraLensEffectBase);
#endif

IMPLEMENT_CLASS(UParticleSystem);
IMPLEMENT_CLASS(UParticleSystemComponent);
#if !UE3_RETAIL_TD
IMPLEMENT_CLASS(UParticleSystemReplay);
#endif

#if UE3_RETAIL_TD && defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "UnCoreNative.h"

static_assert(sizeof(AActor) == 0x1c0, "Retail actor base");
static_assert(sizeof(AEmitter) == 0x1c8, "Retail emitter actor");
static_assert(offsetof(AEmitter, ParticleSystemComponent) == 0x1c0, "Retail emitter owner");
static_assert(sizeof(UParticleSystem) == 0xe4, "Retail particle system");

namespace
{
	struct FParticleNative
	{
		const TCHAR* Name;
		Native Callback;
	};

	template <INT N>
	const Native* FindParticleNative(const TCHAR* Name, const FParticleNative (&Table)[N])
	{
		for (INT Index = 0; Index < N; ++Index)
		{
			if (appStrcmp(Name, Table[Index].Name) == 0)
			{
				return &Table[Index].Callback;
			}
		}
		return NULL;
	}

#define PARTICLE_NATIVE(Owner, Method) { TEXT("int" #Owner "exec" #Method), static_cast<Native>(&Owner::exec##Method) }
	const Native* FindEmitterNative(const TCHAR* Name)
	{
		static const FParticleNative Table[] = {
			PARTICLE_NATIVE(AEmitter, SetTemplate),
		};
		return FindParticleNative(Name, Table);
	}

	const Native* FindParticleSystemNative(const TCHAR* Name)
	{
		static const FParticleNative Table[] = {
			PARTICLE_NATIVE(UParticleSystem, SetLODDistance),
			PARTICLE_NATIVE(UParticleSystem, SetCurrentLODMethod),
			PARTICLE_NATIVE(UParticleSystem, GetLODDistance),
			PARTICLE_NATIVE(UParticleSystem, GetLODLevelCount),
			PARTICLE_NATIVE(UParticleSystem, GetCurrentLODMethod),
		};
		return FindParticleNative(Name, Table);
	}

	const Native* FindParticleSystemComponentNative(const TCHAR* Name)
	{
		static const FParticleNative Table[] = {
			PARTICLE_NATIVE(UParticleSystemComponent, ResetToDefaults),
			PARTICLE_NATIVE(UParticleSystemComponent, SetActive),
			PARTICLE_NATIVE(UParticleSystemComponent, ClearParameter),
			PARTICLE_NATIVE(UParticleSystemComponent, GetMaterialParameter),
			PARTICLE_NATIVE(UParticleSystemComponent, GetActorParameter),
			PARTICLE_NATIVE(UParticleSystemComponent, GetColorParameter),
			PARTICLE_NATIVE(UParticleSystemComponent, GetVectorParameter),
			PARTICLE_NATIVE(UParticleSystemComponent, GetFloatParameter),
			PARTICLE_NATIVE(UParticleSystemComponent, SetMaterialParameter),
			PARTICLE_NATIVE(UParticleSystemComponent, SetActorParameter),
			PARTICLE_NATIVE(UParticleSystemComponent, SetColorParameter),
			PARTICLE_NATIVE(UParticleSystemComponent, SetVectorParameter),
			PARTICLE_NATIVE(UParticleSystemComponent, SetFloatParameter),
			PARTICLE_NATIVE(UParticleSystemComponent, GetEditorLODLevel),
			PARTICLE_NATIVE(UParticleSystemComponent, GetLODLevel),
			PARTICLE_NATIVE(UParticleSystemComponent, SetEditorLODLevel),
			PARTICLE_NATIVE(UParticleSystemComponent, SetLODLevel),
			PARTICLE_NATIVE(UParticleSystemComponent, SetBeamTargetStrength),
			PARTICLE_NATIVE(UParticleSystemComponent, SetBeamTargetTangent),
			PARTICLE_NATIVE(UParticleSystemComponent, SetBeamTargetPoint),
			PARTICLE_NATIVE(UParticleSystemComponent, SetBeamSourceStrength),
			PARTICLE_NATIVE(UParticleSystemComponent, SetBeamSourceTangent),
			PARTICLE_NATIVE(UParticleSystemComponent, SetBeamSourcePoint),
			PARTICLE_NATIVE(UParticleSystemComponent, SetBeamDistance),
			PARTICLE_NATIVE(UParticleSystemComponent, SetBeamEndPoint),
			PARTICLE_NATIVE(UParticleSystemComponent, SetBeamTessellationFactor),
			PARTICLE_NATIVE(UParticleSystemComponent, SetBeamType),
			PARTICLE_NATIVE(UParticleSystemComponent, RewindEmitterInstances),
			PARTICLE_NATIVE(UParticleSystemComponent, RewindEmitterInstance),
			PARTICLE_NATIVE(UParticleSystemComponent, SetKillOnCompleted),
			PARTICLE_NATIVE(UParticleSystemComponent, SetKillOnDeactivate),
			PARTICLE_NATIVE(UParticleSystemComponent, GetSkipUpdateDynamicDataDuringTick),
			PARTICLE_NATIVE(UParticleSystemComponent, SetSkipUpdateDynamicDataDuringTick),
			PARTICLE_NATIVE(UParticleSystemComponent, KillParticlesForced),
			PARTICLE_NATIVE(UParticleSystemComponent, DeactivateSystem),
			PARTICLE_NATIVE(UParticleSystemComponent, ActivateSystem),
			PARTICLE_NATIVE(UParticleSystemComponent, SetTemplate),
		};
		return FindParticleNative(Name, Table);
	}

#undef PARTICLE_NATIVE
}

void InitializeRetailEmitterRegistrant(INT& Lookup)
{
	AEmitter::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindEmitterNative);
}

void InitializeRetailParticleSystemRegistrant(INT& Lookup)
{
	UParticleSystem::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindParticleSystemNative);
}

void InitializeRetailParticleSystemComponentRegistrant(INT& Lookup)
{
	UParticleSystemComponent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindParticleSystemComponentNative);
}
#endif

/** Whether to allow particle systems to perform work. */
UBOOL GIsAllowingParticles = TRUE;

/** Whether to use realtime LOD in the editor. */
UBOOL GbEnableEditorPSysRealtimeLOD = FALSE;

/** Whether to calculate LOD on the GameThread in-game. */
UBOOL GbEnableGameThreadLODCalculation = TRUE;

// Comment this in to debug empty emitter instance templates...
//#define _PSYSCOMP_DEBUG_INVALID_EMITTER_INSTANCE_TEMPLATES_

/*-----------------------------------------------------------------------------
	Particle scene view
-----------------------------------------------------------------------------*/
FSceneView*			GParticleView = NULL;

/*-----------------------------------------------------------------------------
	Particle data manager
-----------------------------------------------------------------------------*/
FParticleDataManager	GParticleDataManager;


/*-----------------------------------------------------------------------------
	Detailed particle tick stats.
-----------------------------------------------------------------------------*/

// LOOKING_FOR_PERF_ISSUES
#define PERF_TRACK_DETAILED_PARTICLE_TICK_STATS		ALLOW_DEBUG_FILES

#if PERF_TRACK_DETAILED_PARTICLE_TICK_STATS
#include "DiagnosticTable.h"
#include "ProfilingHelpers.h"

/**
 * Tick time stats for a particle system.
 */
struct FParticleTickStats
{
	/** Total accumulative tick time in seconds. */
	FLOAT	AccumTickTime;
	/** Max tick time in seconds. */
	FLOAT	MaxTickTime;
	/** Total accumulative active particles. */
	INT		AccumActiveParticles;
	/** Max active particle count. */
	INT		MaxActiveParticleCount;
	/** Total tick count. */
	INT		TickCount;

	/** Constructor, initializing all member variables. */
	FParticleTickStats()
	:	AccumTickTime(0)
	,	MaxTickTime(0)
	,	AccumActiveParticles(0)
	,	MaxActiveParticleCount(0)
	,	TickCount(0)
	{
	}
};

/** Sorts FParticleTickStats from largest AccumTickTime to smallest. */
IMPLEMENT_COMPARE_CONSTREF(FParticleTickStats,UnParticleComponents,{ return A.AccumTickTime < B.AccumTickTime ? 1 : -1; });

/**
 * Per particle system (template) tick time stats tracking.
 */
class FParticleTickStatManager : FSelfRegisteringExec, FTickableObject
{
public:
	/** Constructor, initializing all member variables. */
	FParticleTickStatManager()
	:	bIsEnabled(FALSE)
	{}

	/**
	 * Pure virtual that must be overloaded by the inheriting class. It will
	 * be called from within UnLevTic.cpp after ticking all actors or from
	 * the rendering thread (depending on bIsRenderingThreadObject)
	 *
	 * @param DeltaTime	Game time passed since the last call.
	 */
	virtual void Tick(FLOAT DeltaTime)
	{
		if (bIsEnabled == TRUE)
		{
			if (bIsCapturingSingleFrame == TRUE)
			{
				// This will defer the MemFragCheck to the end of the frame so we can force a GC and get a real frag with no gc'able objects
				new(GEngine->DeferredCommands) FString(TEXT("PARTICLETICKSTATS SINGLECOMPLETE"));
			}
		}
	}

	/**
	 * Pure virtual that must be overloaded by the inheriting class. It is
	 * used to determine whether an object is ready to be ticked. This is 
	 * required for example for all UObject derived classes as they might be
	 * loaded async and therefore won't be ready immediately.
	 *
	 * @return	TRUE if class is ready to be ticked, FALSE otherwise.
	 */
	virtual UBOOL IsTickable() const
	{
		return bIsEnabled;
	}

	/**
	 *	Dump the contents to the given archive. If no archive given, dump to perf file.
	 */
	virtual void DumpStats() const
	{
		const FString TemplateFileName = FString::Printf(TEXT("%sPSTick-%s.csv"),*appProfilingDir(),*appSystemTimeString());
		FDiagnosticTableWriterCSV ParticleTableWriter(GFileManager->CreateDebugFileWriter(*TemplateFileName));

		ParticleTableWriter.AddColumn(TEXT("Total Tick ms"));
		ParticleTableWriter.AddColumn(TEXT("Avg Tick ms"));
		ParticleTableWriter.AddColumn(TEXT("Max Tick ms"));
		ParticleTableWriter.AddColumn(TEXT("Ticks"));
		ParticleTableWriter.AddColumn(TEXT("Avg Active/Tick"));
		ParticleTableWriter.AddColumn(TEXT("Max Active/Tick"));
		ParticleTableWriter.AddColumn(TEXT("ParticleSystem"));
		ParticleTableWriter.CycleRow();

		// Sort the stats
		TMap<FString,FParticleTickStats> TempParticleSystemToTickStatsMap = ParticleSystemToTickStatsMap;
		TempParticleSystemToTickStatsMap.ValueSort<COMPARE_CONSTREF_CLASS(FParticleTickStats,UnParticleComponents)>();
		// Iterate over all gathered stats and dump them in CSV file format, pasteable into Excel.
		for (TMap<FString,FParticleTickStats>::TConstIterator It(TempParticleSystemToTickStatsMap); It; ++It)
		{
			const FString& ParticleSystemName = It.Key();
			const FParticleTickStats& TickStats = It.Value();
			ParticleTableWriter.AddColumn(TEXT("%.2f"), TickStats.AccumTickTime * 1000.f);
			ParticleTableWriter.AddColumn(TEXT("%.2f"), TickStats.AccumTickTime / TickStats.TickCount * 1000.f);
			ParticleTableWriter.AddColumn(TEXT("%.2f"), TickStats.MaxTickTime * 1000.f);
			ParticleTableWriter.AddColumn(TEXT("%d"), TickStats.TickCount);
			ParticleTableWriter.AddColumn(TEXT("%d"), TickStats.AccumActiveParticles / TickStats.TickCount);
			ParticleTableWriter.AddColumn(TEXT("%d"), TickStats.MaxActiveParticleCount);
			ParticleTableWriter.AddColumn(TEXT("%s"), *ParticleSystemName);
			ParticleTableWriter.CycleRow();
		}

		ParticleTableWriter.CycleRow();
		ParticleTableWriter.CycleRow();

		// get our location in the level via the BugIt method
		{
			ParticleTableWriter.AddColumn(TEXT("BugItGo"));
			ParticleTableWriter.AddColumn(TEXT("Location.X"));
			ParticleTableWriter.AddColumn(TEXT("Location.Y"));
			ParticleTableWriter.AddColumn(TEXT("Location.Z"));
			ParticleTableWriter.AddColumn(TEXT("Rotation.X"));
			ParticleTableWriter.AddColumn(TEXT("Rotation.Y"));
			ParticleTableWriter.AddColumn(TEXT("Rotation.Z"));
			ParticleTableWriter.CycleRow();
			for (FLocalPlayerIterator It(GEngine); It; ++It)
			{
				FVector ViewLocation(0.0f);
				FRotator ViewRotation(0, 0, 0);
				APlayerController* PC = It->Actor;
				if (PC != NULL)
				{
					PC->eventGetPlayerViewPoint(ViewLocation, ViewRotation);
					ParticleTableWriter.AddColumn(TEXT(""));
					ParticleTableWriter.AddColumn(TEXT("%.2f"), ViewLocation.X);
					ParticleTableWriter.AddColumn(TEXT("%.2f"), ViewLocation.Y);
					ParticleTableWriter.AddColumn(TEXT("%.2f"), ViewLocation.Z);
					ParticleTableWriter.AddColumn(TEXT("%d"), ViewRotation.Pitch);
					ParticleTableWriter.AddColumn(TEXT("%d"), ViewRotation.Yaw);
					ParticleTableWriter.AddColumn(TEXT("%d"), ViewRotation.Roll);
					ParticleTableWriter.CycleRow();
				}
			}

			ParticleTableWriter.CycleRow();

			if (GEngine->GameViewport != NULL)
			{
				TMap<FName,INT> StreamingLevels;	
				FString LevelPlayerIsInName;
				GetLevelStremingStatus( StreamingLevels, LevelPlayerIsInName );

				ParticleTableWriter.AddColumn(TEXT("Level Streaming:"));
				ParticleTableWriter.CycleRow();

				ParticleTableWriter.AddColumn(TEXT(""));
				ParticleTableWriter.AddColumn(TEXT("Level"));
				ParticleTableWriter.AddColumn(TEXT("Status"));
				ParticleTableWriter.CycleRow();

				// now draw the "map" name
				FString MapName	= GWorld->CurrentLevel->GetOutermost()->GetName();

				if( LevelPlayerIsInName == MapName )
				{
					ParticleTableWriter.AddColumn(TEXT("*"));
				}
				else
				{
					ParticleTableWriter.AddColumn(TEXT(""));
				}
				ParticleTableWriter.AddColumn(TEXT("%s"), *MapName);
				ParticleTableWriter.CycleRow();

				// now log the levels
				for( TMap<FName,INT>::TIterator It(StreamingLevels); It; ++It )
				{
					FString LevelName = It.Key().ToString();
					const INT Status = It.Value();
					FString StatusName;

					switch( Status )
					{
					case LEVEL_Visible:
						StatusName = TEXT( "red loaded and visible" );
						break;
					case LEVEL_MakingVisible:
						StatusName = TEXT( "orange, in process of being made visible" );
						break;
					case LEVEL_Loaded:
						StatusName = TEXT( "yellow loaded but not visible" );
						break;
					case LEVEL_UnloadedButStillAround:
						StatusName = TEXT( "blue  (GC needs to occur to remove this)" );
						break;
					case LEVEL_Unloaded:
						StatusName = TEXT( "green Unloaded" );
						break;
					case LEVEL_Preloading:
						StatusName = TEXT( "purple (preloading)" );
						break;
					default:
						break;
					};

					ParticleTableWriter.AddColumn(TEXT(""));
					ParticleTableWriter.AddColumn(TEXT("%s"), *LevelName);
					ParticleTableWriter.AddColumn(TEXT("%s"), *StatusName);
					ParticleTableWriter.CycleRow();
				}
			}
		}
	
		ParticleTableWriter.Close();
	}

	/**
	 * Exec handler routed via UObject::StaticExec
	 *
	 * @param	Cmd		Command to parse
	 * @param	Ar		Output device to log to
	 *
	 * @return	TRUE if command was handled, FALSE otherwise
	 */
	virtual UBOOL Exec( const TCHAR* Cmd, FOutputDevice& Ar )
	{
		const TCHAR *Str = Cmd;
		if( ParseCommand(&Str,TEXT("PARTICLETICKSTATS")) )
		{
			// Empty out stats.
			if( ParseCommand(&Str,TEXT("RESET")) )
			{
				ParticleSystemToTickStatsMap.Empty();
				return TRUE;
			}
			// Start tracking.
			else if( ParseCommand(&Str,TEXT("START")) )
			{
				bIsEnabled = TRUE;
				return TRUE;
			}
			// Stop tracking
			else if( ParseCommand(&Str,TEXT("STOP")) )
			{
				bIsEnabled = FALSE;
				return TRUE;
			}
			// Single frame capture
			else if (ParseCommand(&Str, TEXT("SINGLE")))
			{
				warnf(NAME_Log, TEXT("Capturing single frame of particle tick stats..."));
				ParticleSystemToTickStatsMap.Empty();
				bIsCapturingSingleFrame = TRUE;
				bIsEnabled = TRUE;
				return TRUE;
			}
			else if(ParseCommand(&Str,TEXT("SINGLECOMPLETE")))
			{
				if(bIsCapturingSingleFrame == TRUE)
				{
					warnf(NAME_Log, TEXT("Capturing single frame of particle tick stats COMPELTED..."));
					bIsCapturingSingleFrame = FALSE;
					bIsEnabled = FALSE;
					DumpStats();
				}
				return TRUE;
			}
			// Dump stats in CSV file format to log.
			else if( ParseCommand(&Str,TEXT("DUMP")) )
			{
				DumpStats();
				return TRUE;
			}
			return FALSE;
		}
		return FALSE;
	}

	/**
	 * Updates stats with passed in information.
	 *
	 * @param	Component			Particle system component to update associated template's stat for
	 * @param	TickTime			Time it took to tick this component
	 * @param	ActiveParticles		Number of currently active particles
	 */
	void UpdateStats( UParticleSystem* Template, FLOAT TickTime, INT ActiveParticles )
	{
		check(Template);

		// Find existing entry and update it if found.
		FParticleTickStats* ParticleTickStats = ParticleSystemToTickStatsMap.Find( Template->GetPathName() );
		if( ParticleTickStats )
		{
			ParticleTickStats->AccumTickTime += TickTime;
			ParticleTickStats->MaxTickTime = Max( ParticleTickStats->MaxTickTime, TickTime );
			ParticleTickStats->AccumActiveParticles += ActiveParticles;
			ParticleTickStats->MaxActiveParticleCount = Max( ParticleTickStats->MaxActiveParticleCount, ActiveParticles );
			ParticleTickStats->TickCount++;
		}
		// Create new entry.
		else
		{
			// Create new entry...
			FParticleTickStats NewParticleTickStats;
			NewParticleTickStats.AccumTickTime = TickTime;
			NewParticleTickStats.MaxTickTime = TickTime;
			NewParticleTickStats.AccumActiveParticles = ActiveParticles;
			NewParticleTickStats.MaxActiveParticleCount = ActiveParticles;
			NewParticleTickStats.TickCount = 1;
			// ... and set it for subsequent retrieval.
			ParticleSystemToTickStatsMap.Set( *Template->GetPathName(), NewParticleTickStats );
		}
	}

	/** Mapping from particle system to tick stats. */
	TMap<FString,FParticleTickStats> ParticleSystemToTickStatsMap;

	/** Whether tracking is currently enabled. */
	UBOOL bIsEnabled;
	/** Whether we are in a single frame capture state */
	UBOOL bIsCapturingSingleFrame;
};

/** Global tick stat manager object. */
FParticleTickStatManager* GParticleTickStatManager = NULL;

#endif

/*-----------------------------------------------------------------------------
	Conversion functions
-----------------------------------------------------------------------------*/
void Particle_ModifyFloatDistribution(UDistributionFloat* pkDistribution, FLOAT fScale)
{
	if (pkDistribution->IsA(UDistributionFloatConstant::StaticClass()))
	{
		UDistributionFloatConstant* pkDistConstant = Cast<UDistributionFloatConstant>(pkDistribution);
		pkDistConstant->Constant *= fScale;
	}
	else
	if (pkDistribution->IsA(UDistributionFloatUniform::StaticClass()))
	{
		UDistributionFloatUniform* pkDistUniform = Cast<UDistributionFloatUniform>(pkDistribution);
		pkDistUniform->Min *= fScale;
		pkDistUniform->Max *= fScale;
	}
	else
	if (pkDistribution->IsA(UDistributionFloatConstantCurve::StaticClass()))
	{
		UDistributionFloatConstantCurve* pkDistCurve = Cast<UDistributionFloatConstantCurve>(pkDistribution);

		INT iKeys = pkDistCurve->GetNumKeys();
		INT iCurves = pkDistCurve->GetNumSubCurves();

		for (INT KeyIndex = 0; KeyIndex < iKeys; KeyIndex++)
		{
			FLOAT fKeyIn = pkDistCurve->GetKeyIn(KeyIndex);
			for (INT SubIndex = 0; SubIndex < iCurves; SubIndex++)
			{
				FLOAT fKeyOut = pkDistCurve->GetKeyOut(SubIndex, KeyIndex);
				FLOAT ArriveTangent;
				FLOAT LeaveTangent;
                pkDistCurve->GetTangents(SubIndex, KeyIndex, ArriveTangent, LeaveTangent);

				pkDistCurve->SetKeyOut(SubIndex, KeyIndex, fKeyOut * fScale);
				pkDistCurve->SetTangents(SubIndex, KeyIndex, ArriveTangent * fScale, LeaveTangent * fScale);
			}
		}
	}
}

void Particle_ModifyVectorDistribution(UDistributionVector* pkDistribution, FVector& vScale)
{
	if (pkDistribution->IsA(UDistributionVectorConstant::StaticClass()))
	{
		UDistributionVectorConstant* pkDistConstant = Cast<UDistributionVectorConstant>(pkDistribution);
		pkDistConstant->Constant *= vScale;
	}
	else
	if (pkDistribution->IsA(UDistributionVectorUniform::StaticClass()))
	{
		UDistributionVectorUniform* pkDistUniform = Cast<UDistributionVectorUniform>(pkDistribution);
		pkDistUniform->Min *= vScale;
		pkDistUniform->Max *= vScale;
	}
	else
	if (pkDistribution->IsA(UDistributionVectorConstantCurve::StaticClass()))
	{
		UDistributionVectorConstantCurve* pkDistCurve = Cast<UDistributionVectorConstantCurve>(pkDistribution);

		INT iKeys = pkDistCurve->GetNumKeys();
		INT iCurves = pkDistCurve->GetNumSubCurves();

		for (INT KeyIndex = 0; KeyIndex < iKeys; KeyIndex++)
		{
			FLOAT fKeyIn = pkDistCurve->GetKeyIn(KeyIndex);
			for (INT SubIndex = 0; SubIndex < iCurves; SubIndex++)
			{
				FLOAT fKeyOut = pkDistCurve->GetKeyOut(SubIndex, KeyIndex);
				FLOAT ArriveTangent;
				FLOAT LeaveTangent;
                pkDistCurve->GetTangents(SubIndex, KeyIndex, ArriveTangent, LeaveTangent);

				switch (SubIndex)
				{
				case 1:
					pkDistCurve->SetKeyOut(SubIndex, KeyIndex, fKeyOut * vScale.Y);
					pkDistCurve->SetTangents(SubIndex, KeyIndex, ArriveTangent * vScale.Y, LeaveTangent * vScale.Y);
					break;
				case 2:
					pkDistCurve->SetKeyOut(SubIndex, KeyIndex, fKeyOut * vScale.Z);
					pkDistCurve->SetTangents(SubIndex, KeyIndex, ArriveTangent * vScale.Z, LeaveTangent * vScale.Z);
					break;
				case 0:
				default:
					pkDistCurve->SetKeyOut(SubIndex, KeyIndex, fKeyOut * vScale.X);
					pkDistCurve->SetTangents(SubIndex, KeyIndex, ArriveTangent * vScale.X, LeaveTangent * vScale.X);
					break;
				}
			}
		}
	}
}

/*-----------------------------------------------------------------------------
	AEmitter implementation.
-----------------------------------------------------------------------------*/
#if !UE3_RETAIL_TD
void AEmitter::Spawned()
{
	Super::Spawned();

	if (ParticleSystemComponent && bPostUpdateTickGroup)
	{
		ParticleSystemComponent->SetTickGroup(TG_PostUpdateWork);
	}
}

void AEmitter::PostBeginPlay()
{
	Super::PostBeginPlay();

	if (ParticleSystemComponent && bPostUpdateTickGroup)
	{
		ParticleSystemComponent->SetTickGroup(TG_PostUpdateWork);
	}

	if (ParticleSystemComponent 
		&& LightEnvironment 
		&& GetClass() == AEmitter::StaticClass()
		&& Physics == PHYS_None)
	{
		// Assuming level placed emitter actors are only moved by matinee
		LightEnvironment->bDynamic = FALSE;
	}
}

/** 
 *	ticks the actor
 *	@param	DeltaTime	The time slice of this tick
 *	@param	TickType	The type of tick that is happening
 *
 *	@return	TRUE if the actor was ticked, FALSE if it was aborted (e.g. because it's in stasis)
 */
UBOOL AEmitter::Tick( FLOAT DeltaTime, enum ELevelTick TickType )
{
	UBOOL bResult = Super::Tick(DeltaTime, TickType);
#if !UE3_RETAIL_TD
	if (bResult)
	{
		// Process events here...
		if ((GeneratedEvents.Num() > 0) && (ParticleSystemComponent != NULL))
		{
			TArray<INT> ActivatedIndices;
			ActivatedIndices.Empty();
			ActivatedIndices.AddZeroed(1);
			for (INT GenEventIndex = 0; GenEventIndex < GeneratedEvents.Num(); GenEventIndex++)
			{
				USeqEvent_ParticleEvent* ParticleEvent = Cast<USeqEvent_ParticleEvent>(GeneratedEvents(GenEventIndex));
				if (ParticleEvent != NULL)
				{
					for (INT OutputIndex = 0; OutputIndex < ParticleEvent->OutputLinks.Num(); OutputIndex++)
					{
						FSeqOpOutputLink& SOOL = ParticleEvent->OutputLinks(OutputIndex);
						for (INT SpawnIndex = 0; SpawnIndex < ParticleSystemComponent->SpawnEvents.Num(); SpawnIndex++)
						{
							FParticleEventSpawnData& SpawnEvent = ParticleSystemComponent->SpawnEvents(SpawnIndex);
							if (SOOL.LinkDesc == SpawnEvent.EventName.ToString())
							{
								ActivatedIndices(0) = OutputIndex;
								// Set the data and activate the event...
								ParticleEvent->EventType = ePARTICLEOUT_Spawn;
								ParticleEvent->EventPosition = SpawnEvent.Location;
								ParticleEvent->EventVelocity = SpawnEvent.Velocity;
								ParticleEvent->EventEmitterTime = SpawnEvent.EmitterTime;
								ParticleEvent->CheckActivate(this, NULL, FALSE, &ActivatedIndices);
							}
						}
						for (INT DeathIndex = 0; DeathIndex < ParticleSystemComponent->DeathEvents.Num(); DeathIndex++)
						{
							FParticleEventDeathData& DeathEvent = ParticleSystemComponent->DeathEvents(DeathIndex);
							if (SOOL.LinkDesc == DeathEvent.EventName.ToString())
							{
								ActivatedIndices(0) = OutputIndex;
								// Set the data and activate the event...
								ParticleEvent->EventType = ePARTICLEOUT_Death;
								ParticleEvent->EventPosition = DeathEvent.Location;
								ParticleEvent->EventVelocity = DeathEvent.Velocity;
								ParticleEvent->EventEmitterTime = DeathEvent.EmitterTime;
								ParticleEvent->EventParticleTime = DeathEvent.ParticleTime;
								ParticleEvent->CheckActivate(this, NULL, FALSE, &ActivatedIndices);
							}
						}
						for (INT CollisionIndex = 0; CollisionIndex < ParticleSystemComponent->CollisionEvents.Num(); CollisionIndex++)
						{
							FParticleEventCollideData& CollisionEvent = ParticleSystemComponent->CollisionEvents(CollisionIndex);
							if (SOOL.LinkDesc == CollisionEvent.EventName.ToString())
							{
								ActivatedIndices(0) = OutputIndex;
								// Set the data and activate the event...
								ParticleEvent->EventType = ePARTICLEOUT_Collision;
								ParticleEvent->EventPosition = CollisionEvent.Location;
								ParticleEvent->EventVelocity = CollisionEvent.Velocity;
								ParticleEvent->EventEmitterTime = CollisionEvent.EmitterTime;
								ParticleEvent->EventParticleTime = CollisionEvent.ParticleTime;
								if (ParticleEvent->UseRelfectedImpactVector == TRUE)
								{
									ParticleEvent->EventNormal = CollisionEvent.Direction.MirrorByVector(CollisionEvent.Normal);
								}
								else
								{
									ParticleEvent->EventNormal = CollisionEvent.Normal;
								}
								ParticleEvent->CheckActivate(this, NULL, FALSE, &ActivatedIndices);
							}
						}
						for (INT AttractorCollisionIndex = 0; AttractorCollisionIndex < ParticleSystemComponent->AttractorCollisionEvents.Num(); AttractorCollisionIndex++)
						{
							FParticleEventAttractorCollideData& AttractorCollisionEvent = ParticleSystemComponent->AttractorCollisionEvents(AttractorCollisionIndex);
							if (SOOL.LinkDesc == AttractorCollisionEvent.EventName.ToString())
							{
								ActivatedIndices(0) = OutputIndex;
								// Set the data and activate the event...
								ParticleEvent->EventType = ePARTICLEOUT_AttractorCollision;
								ParticleEvent->EventPosition = AttractorCollisionEvent.Location;
								ParticleEvent->EventVelocity = AttractorCollisionEvent.Velocity;
								ParticleEvent->EventEmitterTime = AttractorCollisionEvent.EmitterTime;
								ParticleEvent->EventParticleTime = AttractorCollisionEvent.ParticleTime;
								if (ParticleEvent->UseRelfectedImpactVector == TRUE)
								{
									ParticleEvent->EventNormal = AttractorCollisionEvent.Direction.MirrorByVector(AttractorCollisionEvent.Normal);
								}
								else
								{
									ParticleEvent->EventNormal = AttractorCollisionEvent.Normal;
								}
								ParticleEvent->CheckActivate(this, NULL, FALSE, &ActivatedIndices);
							}
						}

						// NOTE: We do NOT process kismet-generated events the same way...
						// I.e., there is no support for Kismet-->Emitter-->Kismet event passing.
					}
				}
			}
		}
	}

#endif
	return bResult;
}

#endif

void AEmitter::SetTemplate(UParticleSystem* NewTemplate, UBOOL bDestroyOnFinish)
{
	if (ParticleSystemComponent)
	{
		FComponentReattachContext ReattachContext(ParticleSystemComponent);
		ParticleSystemComponent->SetTemplate(NewTemplate);
#if !UE3_RETAIL_TD
		if (bPostUpdateTickGroup)
		{
			ParticleSystemComponent->SetTickGroup(TG_PostUpdateWork);
		}
#endif
	}
	bDestroyOnSystemFinish = bDestroyOnFinish;
}

void AEmitter::AutoPopulateInstanceProperties()
{
	if (ParticleSystemComponent)
	{
		ParticleSystemComponent->AutoPopulateInstanceProperties();
	}
}

#if WITH_EDITOR || UE3_RETAIL_TD
void AEmitter::CheckForErrors()
{
	Super::CheckForErrors();

	// Emitters placed in a level should have a non-NULL ParticleSystemComponent.
	UObject* Outer = GetOuter();
	if( Cast<ULevel>( Outer ) )
	{
		if ( ParticleSystemComponent == NULL )
		{
#if UE3_RETAIL_TD
			GWarn->MapCheck_Add(MCTYPE_WARNING, this, *FString::Printf(
				TEXT("%s : Emitter actor has NULL ParticleSystemComponent property - please delete!"), *GetName()),
				TEXT("ParticleSystemComponentNull"));
#else
			GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_ParticleSystemComponentNull" ), *GetName() ) ), TEXT( "ParticleSystemComponentNull" ) );
#endif
		}
	}
}
#endif

#if USE_GAMEPLAY_PROFILER
/** 
 * This function actually does the work for the GetProfilerAssetObject and is virtual.  
 * It should only be called from GetProfilerAssetObject as GetProfilerAssetObject is safe to call on NULL object pointers
 **/
UObject* AEmitter::GetProfilerAssetObjectInternal() const
{
	if (ParticleSystemComponent != NULL)
	{
		return ParticleSystemComponent->GetProfilerAssetObjectInternal();
	}

	return NULL;
}
#endif

/**
 * This will return detail info about this specific object. (e.g. AudioComponent will return the name of the cue,
 * ParticleSystemComponent will return the name of the ParticleSystem)  The idea here is that in many places
 * you have a component of interest but what you really want is some characteristic that you can use to track
 * down where it came from.  
 *
 */
FString AEmitter::GetDetailedInfoInternal() const
{
	FString Result;  

	if( ParticleSystemComponent != NULL )
	{
		Result = ParticleSystemComponent->GetDetailedInfoInternal();
	}
	else
	{
		Result = TEXT("No_ParticleSystemComponent");
	}

	return Result;  
}

/**
 *	Called to reset the emitter actor in the level.
 *	Intended for use in editor only
 */
void AEmitter::ResetInLevel()
{
	if (ParticleSystemComponent)
	{
		// Force a recache of the view relevance
		ParticleSystemComponent->ResetParticles();
		ParticleSystemComponent->ActivateSystem(TRUE);
		ParticleSystemComponent->bIsViewRelevanceDirty = TRUE;
		ParticleSystemComponent->CachedViewRelevanceFlags.Empty();
		ParticleSystemComponent->CacheViewRelevanceFlags();
		ParticleSystemComponent->BeginDeferredReattach();
	}
}

void AEmitter::execSetTemplate(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UParticleSystem,NewTemplate);
	P_GET_UBOOL_OPTX(bDestroyOnFinish, FALSE);
	P_FINISH;

	SetTemplate(NewTemplate, bDestroyOnFinish);
}

//----------------------------------------------------------------------------

/**
 * Try to find a level color for the specified particle system component.
 */
static FColor* GetLevelColor(UParticleSystemComponent* Component)
{
	FColor* LevelColor = NULL;

	AActor* Owner = Component->GetOwner();
	if ( Owner )
	{
		ULevel* Level = Owner->GetLevel();
		ULevelStreaming* LevelStreaming = FLevelUtils::FindStreamingLevel( Level );
		if ( LevelStreaming )
		{
			LevelColor = &LevelStreaming->DrawColor;
		}
	}

	return LevelColor;
}

/*-----------------------------------------------------------------------------
	UParticleSystem implementation.
-----------------------------------------------------------------------------*/
/** 
 *	Return the currently set LOD method
 */
BYTE UParticleSystem::GetCurrentLODMethod()
{
	return LODMethod;
}

/**
 *	Return the number of LOD levels for this particle system
 *
 *	@return	The number of LOD levels in the particle system
 */
INT UParticleSystem::GetLODLevelCount()
{
	return LODDistances.Num();
}

/**
 *	Return the distance for the given LOD level
 *
 *	@param	LODLevelIndex	The LOD level that the distance is being retrieved for
 *
 *	@return	-1.0f			If the index is invalid
 *			Distance		The distance set for the LOD level
 */
FLOAT UParticleSystem::GetLODDistance(INT LODLevelIndex)
{
	if (LODLevelIndex >= LODDistances.Num())
	{
		return -1.0f;
	}

	return LODDistances(LODLevelIndex);
}

/**
 *	Set the LOD method
 *
 *	@param	InMethod		The desired method
 */
void UParticleSystem::SetCurrentLODMethod(BYTE InMethod)
{
	LODMethod = (ParticleSystemLODMethod)InMethod;
}

/**
 *	Set the distance for the given LOD index
 *
 *	@param	LODLevelIndex	The LOD level to set the distance ofr
 *	@param	InDistance		The distance to set
 *
 *	@return	TRUE			If successful
 *			FALSE			Invalid LODLevelIndex
 */
UBOOL UParticleSystem::SetLODDistance(INT LODLevelIndex, FLOAT InDistance)
{
	if (LODLevelIndex >= LODDistances.Num())
	{
		return FALSE;
	}

	LODDistances(LODLevelIndex) = InDistance;

	return TRUE;
}

/** 
 *	Get the longest possible lifespan for this particle system.
 *	
 *	@return	FLOAT	The longest lifespan this PSys could have; 0.0f if infinite.
 */
FLOAT UParticleSystem::GetMaxLifespan(FLOAT InComponentDelay)
{
	FLOAT MaxLifespan = 0.0f;
	for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
	{
		UParticleEmitter* Emitter = Emitters(EmitterIdx);
		if (Emitter != NULL)
		{
			FLOAT EmitterMaxLifespan = Emitter->GetMaxLifespan(InComponentDelay);
			if (EmitterMaxLifespan > 0.0f)
			{
				MaxLifespan = Max<FLOAT>(MaxLifespan, EmitterMaxLifespan);
			}
			else
			{
				// If one emitter has an infinite lifespan, then the system does as a whole...
				return 0.0f;
			}
		}
	}
	return MaxLifespan;
}

/**
 *	Handle edited properties
 *
 *	@param	PropertyThatChanged		The property that was changed
 */
void UParticleSystem::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	UpdateTime_Delta = 1.0f / UpdateTime_FPS;

	for (TObjectIterator<UParticleSystemComponent> It;It;++It)
	{
		if (It->Template == this)
		{
			It->UpdateInstances();
		}
	}

#if !UE3_RETAIL_TD
	//cap the WarmupTickRate to realistic values
	if (WarmupTickRate <= 0)
	{
		WarmupTickRate = 0;
	}
	else if (WarmupTickRate > WarmupTime)
	{
		WarmupTickRate = WarmupTime;
	}

#endif
	ThumbnailImageOutOfDate = TRUE;

	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UParticleSystem::PreSave()
{
	Super::PreSave();
#if WITH_EDITORONLY_DATA && !UE3_RETAIL_TD
	// Ensure that soloing is undone...
	for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
	{
		UParticleEmitter* Emitter = Emitters(EmitterIdx);
		Emitter->bIsSoloing = FALSE;
		FLODSoloTrack& SoloTrack = SoloTracking(EmitterIdx);
		for (INT LODIdx = 0; LODIdx < Emitter->LODLevels.Num(); LODIdx++)
		{
			UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIdx);
			{
				// Restore the enabled settings - ie turn off soloing...
				LODLevel->bEnabled = SoloTrack.SoloEnableSetting(LODIdx);
			}
		}
	}
#endif // WITH_EDITORONLY_DATA
}

void UParticleSystem::PostLoad()
{
	Super::PostLoad();

	//@todo. Put this in a better place??
	bool bHadDeprecatedEmitters = FALSE;

	// Remove any old emitters
	bHasPhysics = FALSE;
	for (INT i = Emitters.Num() - 1; i >= 0; i--)
	{
		UParticleEmitter* Emitter = Emitters(i);
		if (Emitter == NULL)
		{
			// Empty emitter slots are ok with cooked content.
			if( !GUseSeekFreeLoading )
			{
				warnf(TEXT("ParticleSystem contains empty emitter slots - %s"), *GetFullName());
			}
			continue;
		}

		Emitter->ConditionalPostLoad();

		if (Emitter->IsA(UParticleSpriteEmitter::StaticClass()))
		{
			UBOOL bIsMeshEmitter = FALSE;
			UMaterial* UMat = NULL;
			UParticleSpriteEmitter* SpriteEmitter = Cast<UParticleSpriteEmitter>(Emitter);

#if !UE3_RETAIL_TD
			if (SpriteEmitter->bCookedOut == FALSE)
#endif
			{
				UParticleLODLevel* LODLevel = SpriteEmitter->LODLevels(0);
				check(LODLevel);

				LODLevel->ConditionalPostLoad();
				if (LODLevel->TypeDataModule)
				{
					//@todo. Check for lighting on mesh elements!
					UParticleModuleTypeDataMesh* MeshTD = Cast<UParticleModuleTypeDataMesh>(LODLevel->TypeDataModule);
					if (MeshTD)
					{
						bIsMeshEmitter = TRUE;

						UBOOL bQuickOut = FALSE;
						UStaticMesh* Mesh = MeshTD->Mesh;
						if (Mesh)
						{
							Mesh->ConditionalPostLoad();
							for (INT LODIndex = 0; (LODIndex < Mesh->LODModels.Num()) && (bQuickOut == FALSE); LODIndex++)
							{
								FStaticMeshRenderData* LOD = &(Mesh->LODModels(LODIndex));
								for (INT MatIndex = 0; (MatIndex < LOD->Elements.Num()) && (bQuickOut == FALSE); MatIndex++)
								{
									UMaterialInterface* MatInst = LOD->Elements(MatIndex).Material;
									if (MatInst)
									{
										MatInst->ConditionalPostLoad();
										UMat = MatInst->GetMaterial();
									}
								}
							}
						}
					}
				}

#if !FINAL_RELEASE
#if CONSOLE
				// Do not cook out disabled emitter...
				UBOOL bDisabledEmitter = TRUE;
				for (INT LODLevelIndex = 0; (LODLevelIndex < SpriteEmitter->LODLevels.Num()) && (bDisabledEmitter == TRUE); LODLevelIndex++)
				{
					UParticleLODLevel* DisabledLODLevel = SpriteEmitter->LODLevels(LODLevelIndex);
					if (DisabledLODLevel)
					{
						if (DisabledLODLevel->bEnabled == TRUE)
						{
							bDisabledEmitter = FALSE;
						}
					}
				}

				if (bDisabledEmitter)
				{
					// We don't actually delete it, we just clear it's spot in the emitter array
					//warnf(NAME_ParticleWarn,  TEXT("Emitter %2d disabled in PSys   %s"), i, *(GetPathName()));
				}
#endif	//#if CONSOLE
#endif	//#if !FINAL_RELEASE

				//@todo. Move this into the editor and serialize?
				for (INT LODIndex = 0; (LODIndex < Emitter->LODLevels.Num()) && (bHasPhysics == FALSE); LODIndex++)
				{
					//@todo. This is a temporary fix for emitters that apply physics.
					// Check for collision modules with bApplyPhysics set to TRUE
					UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIndex);
					if (LODLevel)
					{
						for (INT ModuleIndex = 0; ModuleIndex < LODLevel->Modules.Num(); ModuleIndex++)
						{
							UParticleModuleCollision* CollisionModule = Cast<UParticleModuleCollision>(LODLevel->Modules(ModuleIndex));
							if (CollisionModule)
							{
								if (CollisionModule->bApplyPhysics == TRUE)
								{
									bHasPhysics = TRUE;
									break;
								}
							}
						}
					}
				}
			}
		}
	}

	if ((bHadDeprecatedEmitters || (GetLinker() && (GetLinker()->Ver() < 204))) && CurveEdSetup)
	{
		CurveEdSetup->ResetTabs();
	}

#if !UE3_RETAIL_TD
	if (LODSettings.Num() == 0)
	{
		if (Emitters.Num() > 0)
		{
			UParticleEmitter* Emitter = Emitters(0);
			if (Emitter)
			{
				LODSettings.Add(Emitter->LODLevels.Num());
				for (INT LODIndex = 0; LODIndex < LODSettings.Num(); LODIndex++)
				{
					LODSettings(LODIndex) = FParticleSystemLOD::CreateParticleSystemLOD();
				}
			}
		}
		else
		{
			LODSettings.Add();
			LODSettings(0) = FParticleSystemLOD::CreateParticleSystemLOD();
		}
	}

	if (GetLinker() && GetLinker()->Ver() < VER_PARTICLE_LIT_PERLOD)
	{
		for (INT i = 0; i < LODSettings.Num(); i++)
		{
			LODSettings(i).bLit = bLit_DEPRECATED;
		}
	}

#endif
	// Add default LOD Distances
	if( LODDistances.Num() == 0 && Emitters.Num() > 0 )
	{
		UParticleEmitter* Emitter = Emitters(0);
		if (Emitter)
		{
			LODDistances.Add(Emitter->LODLevels.Num());
			for (INT LODIndex = 0; LODIndex < LODDistances.Num(); LODIndex++)
			{
				LODDistances(LODIndex) = LODIndex * 2500.0f;
			}
		}
	}

	if (GetLinker() && GetLinker()->Ver() < VER_PARTICLE_EMPTY_EMITTERS_FIXUP)
	{
		if (Emitters.Num() == 0)
		{
			LODDistances.Empty();
#if !UE3_RETAIL_TD
			LODSettings.Empty();
#endif
		}
	}

#if WITH_EDITOR
//	if (GetLinker() && (GetLinker()->Ver() < VER_PARTICLE_LOD_DISTANCE_FIXUP))
	// Due to there still being some ways that LODLevel counts get mismatched,
	// when loading in the editor LOD levels will always be checked and fixed
	// up... This can be removed once all the edge cases that lead to the
	// problem are found and fixed.
	if (GIsEditor && !GIsCooking && !GIsUCCMake)
	{
		// Fix the LOD distance array and mismatched lod levels
		INT LODCount_0 = -1;
		for (INT EmitterIndex = 0; EmitterIndex < Emitters.Num(); EmitterIndex++)
		{
			UParticleEmitter* Emitter  = Emitters(EmitterIndex);
			if (Emitter)
			{
				if (LODCount_0 == -1)
				{
					LODCount_0 = Emitter->LODLevels.Num();
				}
				else
				{
					INT EmitterLODCount = Emitter->LODLevels.Num();
					if (EmitterLODCount != LODCount_0)
					{
						warnf(TEXT("Emitter %d has mismatched LOD level count - expected %d, found %d. PS = %s"),
							EmitterIndex, LODCount_0, EmitterLODCount, *GetPathName());
						warnf(TEXT("Fixing up now... Package = %s"), *(GetOutermost()->GetPathName()));

						if (EmitterLODCount > LODCount_0)
						{
							Emitter->LODLevels.Remove(LODCount_0, EmitterLODCount - LODCount_0);
						}
						else
						{
							for (INT NewLODIndex = EmitterLODCount; NewLODIndex < LODCount_0; NewLODIndex++)
							{
								if (Emitter->CreateLODLevel(NewLODIndex) != NewLODIndex)
								{
									warnf(TEXT("Failed to add LOD level %s"), NewLODIndex);
								}
							}
						}
					}
				}
			}
		}

		if (LODCount_0 > 0)
		{
			if (LODDistances.Num() < LODCount_0)
			{
				for (INT DistIndex = LODDistances.Num(); DistIndex < LODCount_0; DistIndex++)
				{
					FLOAT Distance = DistIndex * 2500.0f;
					LODDistances.AddItem(Distance);
				}
			}
			else
			if (LODDistances.Num() > LODCount_0)
			{
				LODDistances.Remove(LODCount_0, LODDistances.Num() - LODCount_0);
			}
		}
		else
		{
			LODDistances.Empty();
		}

		if (LODCount_0 > 0)
		{
			if (LODSettings.Num() < LODCount_0)
			{
				for (INT DistIndex = LODSettings.Num(); DistIndex < LODCount_0; DistIndex++)
				{
					LODSettings.AddItem(FParticleSystemLOD::CreateParticleSystemLOD());
				}
			}
			else
				if (LODSettings.Num() > LODCount_0)
				{
					LODSettings.Remove(LODCount_0, LODSettings.Num() - LODCount_0);
				}
		}
		else
		{
			LODSettings.Empty();
		}
	}
#endif

#if WITH_EDITOR
	// Need to fix-up any issues w/ mismatched interpolation methods on the LODs in emitters
	if (GIsEditor && !GIsCooking && !GIsUCCMake)
	{
		if (GetLinker() && (GetLinker()->Ver() < VER_EMITTER_INTERPOLATIONMETHOD_FIXUP))
		{
			for (INT EmitterIndex = 0; EmitterIndex < Emitters.Num(); EmitterIndex++)
			{
				UParticleEmitter* Emitter  = Emitters(EmitterIndex);
				if (Emitter)
				{
					UParticleLODLevel* LODLevel0 = Emitter->LODLevels(0);
					if (LODLevel0 && LODLevel0->RequiredModule)
					{
						for (INT LODIndex = 1; LODIndex < Emitter->LODLevels.Num(); LODIndex++)
						{
							UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIndex);
							if (LODLevel && LODLevel->RequiredModule)
							{
								if (LODLevel0->RequiredModule->InterpolationMethod == PSUVIM_None)
								{
									if (LODLevel->RequiredModule->InterpolationMethod != PSUVIM_None)
									{
										warnf(TEXT("Fixing up mismatched InterpolationMethod in ParticleSystem %s"), *GetPathName());
										LODLevel->RequiredModule->InterpolationMethod = PSUVIM_None;
									}
								}
								else
								{
									if (LODLevel->RequiredModule->InterpolationMethod == PSUVIM_None)
									{
										warnf(TEXT("Fixing up mismatched InterpolationMethod in ParticleSystem %s"), *GetPathName());
										LODLevel->RequiredModule->InterpolationMethod = LODLevel0->RequiredModule->InterpolationMethod;
									}
								}
							}
						}
					}
				}
			}
		}
	}
#endif

	// Since LOD checks have been performed EVERY frame for a while now, 
	// all LODDistance check times are being reset to 0.0f to contiue doing so.
	if (GetLinker() && (GetLinker()->Ver() < VER_PARTICLE_LOD_CHECK_DISTANCE_TIME_FIX))
	{
		LODDistanceCheckTime = 0.0f;
	}

#if WITH_EDITOR
	// Clear the curve ed tabs to remove references to removed ParticleEmitter.SpawnRate
	if (GIsEditor && GetLinker() && (GetLinker()->Ver() < VER_REMOVED_EMITTER_SPAWNRATE))
	{
		if (CurveEdSetup != NULL)
		{
			UBOOL bResetCurves = FALSE;
			// Check the curve ed for references to SpawnRate
			for (INT TabIdx = 0; !bResetCurves && (TabIdx < CurveEdSetup->Tabs.Num()); TabIdx++)
			{
				for (INT CurveIdx = 0; CurveIdx < CurveEdSetup->Tabs(TabIdx).Curves.Num(); CurveIdx++)
				{
					FCurveEdEntry& CurveEntry = CurveEdSetup->Tabs(TabIdx).Curves(CurveIdx);
					if (CurveEntry.CurveObject && (CurveEntry.CurveObject->GetPathName().InStr(TEXT("SpawnRate"), FALSE, TRUE) != INDEX_NONE))
					{
						CurveEdSetup->ResetTabs();
						bResetCurves = TRUE;
						break;
					}
				}
			}
		}
	}
#endif

	FixedRelativeBoundingBox.IsValid = TRUE;

#if WITH_EDITOR
 	if (GIsEditor && !GIsUCCMake && GetLinker() && (GetLinker()->Ver() < VER_RECALCULATE_MAXACTIVEPARTICLE))
	{
		CalculateMaxActiveParticleCounts();
	}
#endif

	// Set up the SoloTracking...
#if !UE3_RETAIL_TD
	SetupSoloing();
#endif
}

/**
 * Returns the size of the object/ resource for display to artists/ LDs in the Editor.
 *
 * @return size of resource as to be displayed to artists/ LDs in the Editor.
 */
INT UParticleSystem::GetResourceSize()
{
	if (GExclusiveResourceSizeMode)
	{
		return 0;
	}
	else
	{
		FArchiveCountMem CountBytesSize( this );
		INT ResourceSize = CountBytesSize.GetNum();
		return ResourceSize;
	}
}

void UParticleSystem::UpdateColorModuleClampAlpha(UParticleModuleColorBase* ColorModule)
{
	if (ColorModule)
	{
		ColorModule->RemoveModuleCurvesFromEditor(CurveEdSetup);
		ColorModule->AddModuleCurvesToEditor(CurveEdSetup);
	}
}

/**
 *	CalculateMaxActiveParticleCounts
 *	Determine the maximum active particles that could occur with each emitter.
 *	This is to avoid reallocation during the life of the emitter.
 *
 *	@return	TRUE	if the numbers were determined for each emitter
 *			FALSE	if not be determined
 */
UBOOL UParticleSystem::CalculateMaxActiveParticleCounts()
{
	UBOOL bSuccess = TRUE;

	for (INT EmitterIndex = 0; EmitterIndex < Emitters.Num(); EmitterIndex++)
	{
		UParticleEmitter* Emitter = Emitters(EmitterIndex);
		if (Emitter)
		{
			if (Emitter->CalculateMaxActiveParticleCount() == FALSE)
			{
				bSuccess = FALSE;
			}
		}
	}

	return bSuccess;
}

/**
 *	Retrieve the parameters associated with this particle system.
 *
 *	@param	ParticleSysParamList	The list of FParticleSysParams used in the system
 *	@param	ParticleParameterList	The list of ParticleParameter distributions used in the system
 */
void UParticleSystem::GetParametersUtilized(TArray<TArray<FString> >& ParticleSysParamList,
											TArray<TArray<FString> >& ParticleParameterList)
{
	ParticleSysParamList.Empty();
	ParticleParameterList.Empty();

	for (INT EmitterIndex = 0; EmitterIndex < Emitters.Num(); EmitterIndex++)
	{
		INT CheckIndex;
		CheckIndex = ParticleSysParamList.AddZeroed();
		check(CheckIndex == EmitterIndex);
		CheckIndex = ParticleParameterList.AddZeroed();
		check(CheckIndex == EmitterIndex);

		UParticleEmitter* Emitter = Emitters(EmitterIndex);
		if (Emitter)
		{
			Emitter->GetParametersUtilized(
				ParticleSysParamList(EmitterIndex),
				ParticleParameterList(EmitterIndex));
		}
	}
}

/**
 *	Setup the soloing information... Obliterates all current soloing.
 */
#if !UE3_RETAIL_TD
void UParticleSystem::SetupSoloing()
{
#if WITH_EDITOR
	if (GIsEditor)
	{
//		if (SoloTracking.Num() != Emitters.Num())
		{
			// Store the settings of bEnabled for each LODLevel in each emitter
			UParticleEmitter* ZeroEmitter = NULL;
			for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
			{
				UParticleEmitter* Emitter = Emitters(EmitterIdx);
				if ((Emitter != NULL) && (ZeroEmitter == NULL))
				{
					ZeroEmitter = Emitter;
					break;
				}
			}

			SoloTracking.Empty(Emitters.Num());
			SoloTracking.AddZeroed(Emitters.Num());
			for (INT SoloIdx = 0; SoloIdx < SoloTracking.Num(); SoloIdx++)
			{
				FLODSoloTrack& SoloTrack = SoloTracking(SoloIdx);
				SoloTrack.SoloEnableSetting.Empty(ZeroEmitter->LODLevels.Num());
				SoloTrack.SoloEnableSetting.AddZeroed(ZeroEmitter->LODLevels.Num());
			}

			for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
			{
				UParticleEmitter* Emitter = Emitters(EmitterIdx);
				if (Emitter != NULL)
				{
					FLODSoloTrack& SoloTrack = SoloTracking(EmitterIdx);
					for (INT LODIdx = 0; LODIdx < Emitter->LODLevels.Num(); LODIdx++)
					{
						UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIdx);
						check(LODLevel);
						SoloTrack.SoloEnableSetting(LODIdx) = LODLevel->bEnabled;
					}
				}
			}
		}
	}
#endif
}

/**
 *	Toggle the bIsSoloing flag on the given emitter.
 *
 *	@param	InEmitter		The emitter to toggle.
 *
 *	@return	UBOOL			TRUE if ANY emitters are set to soloing, FALSE if none are.
 */
UBOOL UParticleSystem::ToggleSoloing(class UParticleEmitter* InEmitter)
{
	UBOOL bSoloingReturn = FALSE;
	if (InEmitter != NULL)
	{
		UBOOL bOtherEmitterIsSoloing = FALSE;
		// Set the given one
		INT SelectedIndex = -1;
		for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
		{
			UParticleEmitter* Emitter = Emitters(EmitterIdx);
			if (Emitter == InEmitter)
			{
				SelectedIndex = EmitterIdx;
			}
			else
			{
				if (Emitter->bIsSoloing == TRUE)
				{
					bOtherEmitterIsSoloing = TRUE;
					bSoloingReturn = TRUE;
				}
			}
		}

		if (SelectedIndex != -1)
		{
			InEmitter->bIsSoloing = !InEmitter->bIsSoloing;
			for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
			{
				UParticleEmitter* Emitter = Emitters(EmitterIdx);
				FLODSoloTrack& SoloTrack = SoloTracking(EmitterIdx);
				if (EmitterIdx == SelectedIndex)
				{
					for (INT LODIdx = 0; LODIdx < InEmitter->LODLevels.Num(); LODIdx++)
					{
						UParticleLODLevel* LODLevel = InEmitter->LODLevels(LODIdx);
						if (InEmitter->bIsSoloing == FALSE)
						{
							if (bOtherEmitterIsSoloing == FALSE)
							{
								// Restore the enabled settings - ie turn off soloing...
								LODLevel->bEnabled = SoloTrack.SoloEnableSetting(LODIdx);
							}
							else
							{
								// Disable the emitter
								LODLevel->bEnabled = FALSE;
							}
						}
						else 
						if (bOtherEmitterIsSoloing == TRUE)
						{
							// Need to restore old settings of this emitter as it is now soloing
							LODLevel->bEnabled = SoloTrack.SoloEnableSetting(LODIdx);
						}
					}
				}
				else
				{
					// Restore all other emitters if this disables soloing...
					if ((InEmitter->bIsSoloing == FALSE) && (bOtherEmitterIsSoloing == FALSE))
					{
						for (INT LODIdx = 0; LODIdx < Emitter->LODLevels.Num(); LODIdx++)
						{
							UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIdx);
							// Restore the enabled settings - ie turn off soloing...
							LODLevel->bEnabled = SoloTrack.SoloEnableSetting(LODIdx);
						}
					}
					else
					{
						if (Emitter->bIsSoloing == FALSE)
						{
							for (INT LODIdx = 0; LODIdx < Emitter->LODLevels.Num(); LODIdx++)
							{
								UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIdx);
								// Disable the emitter
								LODLevel->bEnabled = FALSE;
							}
						}
					}
				}
			}
		}

		// We checked the other emitters above...
		// Make sure we catch the case of the first one toggled to TRUE!
		if (InEmitter->bIsSoloing == TRUE)
		{
			bSoloingReturn = TRUE;
		}
	}

	return bSoloingReturn;
}

/**
 *	Turn soloing off completely - on every emitter
 *
 *	@return	UBOOL			TRUE if successful, FALSE if not.
 */
UBOOL UParticleSystem::TurnOffSoloing()
{
	for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
	{
		UParticleEmitter* Emitter = Emitters(EmitterIdx);
		if (Emitter != NULL)
		{
			FLODSoloTrack& SoloTrack = SoloTracking(EmitterIdx);
			for (INT LODIdx = 0; LODIdx < Emitter->LODLevels.Num(); LODIdx++)
			{
				UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIdx);
				if (LODLevel != NULL)
				{
					// Restore the enabled settings - ie turn off soloing...
					LODLevel->bEnabled = SoloTrack.SoloEnableSetting(LODIdx);
				}
			}
			Emitter->bIsSoloing = FALSE;
		}
	}

	return TRUE;
}

/**
 *	Editor helper function for setting the LOD validity flags used in Cascade.
 */
#endif
void UParticleSystem::SetupLODValidity()
{
	for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
	{
		UParticleEmitter* Emitter = Emitters(EmitterIdx);
		if (Emitter != NULL)
		{
			for (INT Pass = 0; Pass < 2; Pass++)
			{
				for (INT LODIdx = 0; LODIdx < Emitter->LODLevels.Num(); LODIdx++)
				{
					UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIdx);
					if (LODLevel != NULL)
					{
						for (INT ModuleIdx = -3; ModuleIdx < LODLevel->Modules.Num(); ModuleIdx++)
						{
							INT ModuleFetchIdx;
							switch (ModuleIdx)
							{
							case -3:	ModuleFetchIdx = INDEX_REQUIREDMODULE;	break;
							case -2:	ModuleFetchIdx = INDEX_SPAWNMODULE;		break;
							case -1:	ModuleFetchIdx = INDEX_TYPEDATAMODULE;	break;
							default:	ModuleFetchIdx = ModuleIdx;				break;
							}

							UParticleModule* Module = LODLevel->GetModuleAtIndex(ModuleFetchIdx);
							if (Module != NULL)
							{
								// On pass 1, clear the LODValidity flags
								// On pass 2, set it
								if (Pass == 0)
								{
									Module->LODValidity = 0;
								}
								else
								{
									Module->LODValidity |= (1 << LODIdx);
								}
							}
						}
					}
				}
			}
		}
	}
}

#if WITH_EDITOR
void ParticleSystem_DumpInfo(UParticleSystem* InParticleSystem)
{
#if _DEBUG
	if (InParticleSystem != NULL)
	{
		debugf(TEXT("Dumping info for %s"), *(InParticleSystem->GetPathName()));
		debugf(TEXT("\tEmitterCount = %d"), InParticleSystem->Emitters.Num());
		for (INT EmitterIdx = 0; EmitterIdx < InParticleSystem->Emitters.Num(); EmitterIdx++)
		{
			debugf(TEXT("\t\tEmitter %d"), EmitterIdx);
			UParticleEmitter* Emitter = InParticleSystem->Emitters(EmitterIdx);
			if (Emitter != NULL)
			{
				debugf(TEXT("\t\t\tLODLevels %d"), Emitter->LODLevels.Num());
				for (INT LODIdx = 0; LODIdx < Emitter->LODLevels.Num(); LODIdx++)
				{
					UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIdx);
					if (LODLevel != NULL)
					{
						debugf(TEXT("\t\t\t\tLODLevel %d"), LODIdx);
						FString ModuleDump = TEXT("\t\t\t\t");

						for (INT ModuleIdx = 0; ModuleIdx < LODLevel->Modules.Num(); ModuleIdx++)
						{
							UParticleModule* Module = LODLevel->Modules(ModuleIdx);
							ModuleDump += FString::Printf(TEXT("0x%08x,"), PTRINT(Module));
						}
						debugf(*ModuleDump);
					}
					else
					{
						debugf(TEXT("\t\t\t\t*** NULL"));
					}
				}
			}
			else
			{
				debugf(TEXT("\t\t\t*** NULL"));
			}
		}
	}
#endif
}

/**
 *	Convert the given module to its randon seed variant.
 *
 *	@param	InEmitter		The emitter to convert
 *	@param	InModuleIdx		The index of the module to convert
 *	@param	InSeededClass	The seeded variant class
 *	@param	bInUpdateModuleLists	If TRUE, update the module lists after the conversion
 *
 *	@return	UBOOL			TRUE if successful, FALSE if not
 */
UBOOL UParticleSystem::ConvertModuleToSeeded(UParticleEmitter* InEmitter, INT InModuleIdx, UClass* InSeededClass, UBOOL bInUpdateModuleLists)
{
	ParticleSystem_DumpInfo(this);
	// 
	for (INT LODIdx = 0; LODIdx < InEmitter->LODLevels.Num(); LODIdx++)
	{
		UParticleLODLevel* LODLevel = InEmitter->LODLevels(LODIdx);
		UParticleModule* ConvertModule = LODLevel->Modules(InModuleIdx);
		check(ConvertModule != NULL);

		UParticleModule* NewModule = ConvertModule;
		if ((LODIdx == 0) || ((ConvertModule->LODValidity & (1 << (LODIdx - 1))) == 0))
		{
			NewModule = ConstructObject<UParticleModule>(InSeededClass, this, NAME_None, RF_Transactional, ConvertModule);
			// Restore the archetype of the new object to the default object of its class.
			NewModule->SetArchetype(InSeededClass->GetDefaultObject());

			// Get all the curve objects and fixup their archetypes
			// Otherwise they will be pointing to the original distribution
			TArray<FParticleCurvePair> Curves;
			NewModule->GetCurveObjects(Curves);
			for (INT CurveIdx = 0; CurveIdx < Curves.Num(); CurveIdx++)
			{
				FParticleCurvePair& Pair = Curves(CurveIdx);
				Pair.CurveObject->SetArchetype(Pair.CurveObject->GetClass()->GetDefaultObject());
			}

			// Since we used the non-randomseed module to create, this flag won't be set during construction...
			NewModule->bSupportsRandomSeed = TRUE;

			FParticleRandomSeedInfo* RandSeedInfo = NewModule->GetRandomSeedInfo();
			if (RandSeedInfo != NULL)
			{
				RandSeedInfo->bResetSeedOnEmitterLooping = TRUE;
				RandSeedInfo->RandomSeeds.AddItem(appTrunc(appRand() * UINT_MAX));
			}
		}

		// Now we have to replace all instances of the module
		LODLevel->Modules(InModuleIdx) = NewModule;
		for (INT SubLODIdx = LODIdx + 1; SubLODIdx < InEmitter->LODLevels.Num(); SubLODIdx++)
		{
			// If the module is shared, replace it
			UParticleLODLevel* SubLODLevel = InEmitter->LODLevels(SubLODIdx);
			if (SubLODLevel != NULL)
			{
				if (SubLODLevel->Modules(InModuleIdx) == ConvertModule)
				{
					SubLODLevel->Modules(InModuleIdx) = NewModule;
				}
			}
		}

		// Find the module in the array
		for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
		{
			UParticleEmitter* OtherEmitter = Emitters(EmitterIdx);
			if (OtherEmitter != InEmitter)
			{
				UParticleLODLevel* OtherLODLevel = OtherEmitter->LODLevels(LODIdx);
				if (OtherLODLevel != NULL)
				{
					for (INT OtherModuleIdx = 0; OtherModuleIdx < OtherLODLevel->Modules.Num(); OtherModuleIdx++)
					{
						UParticleModule* OtherModule = OtherLODLevel->Modules(OtherModuleIdx);
						if (OtherModule == ConvertModule)
						{
							OtherLODLevel->Modules(OtherModuleIdx) = NewModule;
							for (INT OtherSubLODIdx = LODIdx + 1; OtherSubLODIdx < OtherEmitter->LODLevels.Num(); OtherSubLODIdx++)
							{
								// If the module is shared, replace it
								UParticleLODLevel* OtherSubLODLevel = OtherEmitter->LODLevels(OtherSubLODIdx);
								if (OtherSubLODLevel != NULL)
								{
									if (OtherSubLODLevel->Modules(InModuleIdx) == ConvertModule)
									{
										OtherSubLODLevel->Modules(InModuleIdx) = NewModule;
									}
								}
							}
						}
					}
				}
			}
		}
	}

	if (bInUpdateModuleLists == TRUE)
	{
		UpdateAllModuleLists();
	}

	ParticleSystem_DumpInfo(this);

	return TRUE;
}

/**
 *	Convert all the modules in this particle system to their random seed variant if available
 *
 *	@return	UBOOL			TRUE if successful, FALSE if not
 */
UBOOL UParticleSystem::ConvertAllModulesToSeeded()
{
	UBOOL bResult = TRUE;
	for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
	{
		UParticleEmitter* Emitter = Emitters(EmitterIdx);
		if (Emitter != NULL)
		{
			UParticleLODLevel* LODLevel = Emitter->LODLevels(0);
			if (LODLevel != NULL)
			{
				for (INT ModuleIdx = 0; ModuleIdx < LODLevel->Modules.Num(); ModuleIdx++)
				{
					UParticleModule* Module = LODLevel->Modules(ModuleIdx);
					if ((Module != NULL) && (Module->SupportsRandomSeed() == FALSE))
					{
						// See if there is a seeded version of this module...
						UClass* CurrentClass = Module->GetClass();
						check(CurrentClass);
						FString ClassName = CurrentClass->GetName();
						debugf(TEXT("Non-seeded module %s"), *ClassName);
						// This only works if the seeded version is names <ClassName>_Seeded!!!!
						FString SeededClassName = ClassName + TEXT("_Seeded");
						UClass* SeededClass = FindObject<UClass>(ANY_PACKAGE, *SeededClassName);
						if (SeededClass != NULL)
						{
							TArray<FParticleCurvePair> DistCurves;
							Module->GetCurveObjects(DistCurves);
							UBOOL bHasUniformDistributions = FALSE;
							for (INT DistCurveIdx = 0; DistCurveIdx < DistCurves.Num(); DistCurveIdx++)
							{
								FParticleCurvePair& Pair = DistCurves(DistCurveIdx);
								UDistributionFloatUniform* FloatUniform = Cast<UDistributionFloatUniform>(Pair.CurveObject);
								UDistributionFloatUniformCurve* FloatUniformCurve = Cast<UDistributionFloatUniformCurve>(Pair.CurveObject);
								UDistributionVectorUniform* VectorUniform = Cast<UDistributionVectorUniform>(Pair.CurveObject);
								UDistributionVectorUniformCurve* VectorUniformCurve = Cast<UDistributionVectorUniformCurve>(Pair.CurveObject);
								if (FloatUniform || FloatUniformCurve || VectorUniform || VectorUniformCurve)
								{
									bHasUniformDistributions = TRUE;
									break;
								}
							}

							if (bHasUniformDistributions == TRUE)
							{
								if (ConvertModuleToSeeded(Emitter, ModuleIdx, SeededClass, FALSE) == FALSE)
								{
									bResult = FALSE;
								}
							}
						}
					}
				}
			}
		}
	}

	UpdateAllModuleLists();

	return bResult;
}

/**
 *	Remove all duplicate modules.
 *
 *	@param	bInMarkForCooker	If TRUE, mark removed objects to not cook out.
 *	@param	OutRemovedModules	Optional map to fill in w/ removed modules...
 *
 *	@return	UBOOL				TRUE if successful, FALSE if not
 */
UBOOL UParticleSystem::RemoveAllDuplicateModules(UBOOL bInMarkForCooker, TMap<UObject*,UBOOL>* OutRemovedModules)
{
	// Generate a map of module classes used to instances of those modules 
	TMap<UClass*,TMap<UParticleModule*,INT> > ClassToModulesMap;
	for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
	{
		UParticleEmitter* Emitter = Emitters(EmitterIdx);
		if (Emitter != NULL)
		{
			if (Emitter->bCookedOut == FALSE)
			{
				for (INT LODIdx = 0; LODIdx < Emitter->LODLevels.Num(); LODIdx++)
				{
					UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIdx);
					if (LODLevel != NULL)
					{
						for (INT ModuleIdx = -1; ModuleIdx < LODLevel->Modules.Num(); ModuleIdx++)
						{
							UParticleModule* Module = NULL;
							if (ModuleIdx == -1)
							{
								Module = LODLevel->SpawnModule;
							}
							else
							{
								Module = LODLevel->Modules(ModuleIdx);
							}
							if (Module != NULL)
							{
								// Ignore any modules that have been tagged by the cooker (if we are cooking)
								if (!GIsCooking || (Module->HasAnyFlags(RF_MarkedByCooker) == FALSE))
								{
									TMap<UParticleModule*,INT>* ModuleList = ClassToModulesMap.Find(Module->GetClass());
									if (ModuleList == NULL)
									{
										TMap<UParticleModule*,INT> TempModuleList;
										ClassToModulesMap.Set(Module->GetClass(), TempModuleList);
										ModuleList = ClassToModulesMap.Find(Module->GetClass());
									}
									check(ModuleList);
									INT* ModuleCount = ModuleList->Find(Module);
									if (ModuleCount == NULL)
									{
										INT TempModuleCount = 0;
										ModuleList->Set(Module, TempModuleCount);
										ModuleCount = ModuleList->Find(Module);
									}
									check(ModuleCount);
									*ModuleCount++;
								}
							}
						}
					}
				}
			}
		}
	}

	// Now we have a list of module classes and the modules they contain...
	// Find modules of the same class that have the exact same settings.
	TMap<UParticleModule*, TArray<UParticleModule*> > DuplicateModules;
	TMap<UParticleModule*,UBOOL> FoundAsADupeModules;
	TMap<UParticleModule*, UParticleModule*> ReplaceModuleMap;
	UBOOL bRemoveDuplicates = TRUE;
	for (TMap<UClass*,TMap<UParticleModule*,INT> >::TIterator ModClassIt(ClassToModulesMap); ModClassIt; ++ModClassIt)
	{
		UClass* ModuleClass = ModClassIt.Key();
		TMap<UParticleModule*,INT>& ModuleMap = ModClassIt.Value();
		if (ModuleMap.Num() > 1)
		{
			// There is more than one of this module, so see if there are dupes...
			TArray<UParticleModule*> ModuleArray;
			for (TMap<UParticleModule*,INT>::TIterator ModuleIt(ModuleMap); ModuleIt; ++ModuleIt)
			{
				ModuleArray.AddItem(ModuleIt.Key());
			}

			// For each module, see if it it a duplicate of another
			for (INT ModuleIdx = 0; ModuleIdx < ModuleArray.Num(); ModuleIdx++)
			{
				UParticleModule* SourceModule = ModuleArray(ModuleIdx);
				if (FoundAsADupeModules.Find(SourceModule) == NULL)
				{
					for (INT InnerModuleIdx = ModuleIdx + 1; InnerModuleIdx < ModuleArray.Num(); InnerModuleIdx++)
					{
						UParticleModule* CheckModule = ModuleArray(InnerModuleIdx);
						// Ignore any modules that have been tagged by the cooker (if we are cooking)
						check(GIsCooking ? (CheckModule->HasAnyFlags(RF_MarkedByCooker) == FALSE) : 1);
						if (FoundAsADupeModules.Find(CheckModule) == NULL)
						{
							UBOOL bIsDifferent = FALSE;
							FName CascadeCategory(TEXT("Cascade"));
							// Copy non component properties from the old actor to the new actor
							for (UProperty* Property = ModuleClass->PropertyLink; Property != NULL; Property = Property->PropertyLinkNext)
							{
								UBOOL bIsNative = (Property->PropertyFlags & CPF_Native) != 0;
								UBOOL bIsTransient = (Property->PropertyFlags & CPF_Transient) != 0;
								UBOOL bIsComponentProp = (Property->PropertyFlags & CPF_Component) != 0;
								UBOOL bIsEditorOnly = (Property->PropertyFlags & CPF_EditorOnly) != 0;
								UBOOL bIsCascade = (Property->Category == CascadeCategory);
								// Ignore 'Cascade' category, transient, native and EditorOnly properties...
								if (!bIsTransient && !bIsNative && !bIsEditorOnly && !bIsCascade)
								{
									UBOOL bIsIdentical = Property->Identical((BYTE*)SourceModule + Property->Offset, (BYTE*)CheckModule + Property->Offset, PPF_DeepComparison);
									if (bIsIdentical == FALSE)
									{
										bIsDifferent = TRUE;
									}
								}
							}

							if (bIsDifferent == FALSE)
							{
								TArray<UParticleModule*>* DupedModules = DuplicateModules.Find(SourceModule);
								if (DupedModules == NULL)
								{
									TArray<UParticleModule*> TempDupedModules;
									DuplicateModules.Set(SourceModule, TempDupedModules);
									DupedModules = DuplicateModules.Find(SourceModule);
								}
								check(DupedModules);
								if (ReplaceModuleMap.Find(CheckModule) == NULL)
								{
									ReplaceModuleMap.Set(CheckModule, SourceModule);
								}
								else
								{
									warnf(NAME_Error, TEXT("Module already in replacement map - ABORTING CONVERSION!!!!"));
									bRemoveDuplicates = FALSE;
								}
								DupedModules->AddUniqueItem(CheckModule);
								FoundAsADupeModules.Set(CheckModule, TRUE);
							}
						}
					}
				}
			}
		}
	}

	// If not errors were found, and there are duplicates, remove them...
	if (bRemoveDuplicates && (ReplaceModuleMap.Num() > 0))
	{
		TArray<UParticleModule*> RemovedModules;
		for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
		{
			UParticleEmitter* Emitter = Emitters(EmitterIdx);
			if (Emitter != NULL)
			{
				if (Emitter->bCookedOut == FALSE)
				{
					for (INT LODIdx = 0; LODIdx < Emitter->LODLevels.Num(); LODIdx++)
					{
						UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIdx);
						if (LODLevel != NULL)
						{
							for (INT ModuleIdx = -1; ModuleIdx < LODLevel->Modules.Num(); ModuleIdx++)
							{
								UParticleModule* Module = NULL;
								if (ModuleIdx == -1)
								{
									Module = LODLevel->SpawnModule;
								}
								else
								{
									Module = LODLevel->Modules(ModuleIdx);
								}
								if (Module != NULL)
								{
									UParticleModule** ReplacementModule = ReplaceModuleMap.Find(Module);
									if (ReplacementModule != NULL)
									{
										UParticleModule* ReplaceMod = *ReplacementModule;
										if (ModuleIdx == -1)
										{
											LODLevel->SpawnModule = CastChecked<UParticleModuleSpawn>(ReplaceMod);
										}
										else
										{
											LODLevel->Modules(ModuleIdx) = ReplaceMod;
										}

										if (bInMarkForCooker == TRUE)
										{
											RemovedModules.AddUniqueItem(Module);
										}
									}
								}
							}
						}
					}
				}
			}
		}

		if (bInMarkForCooker == TRUE)
		{
			for (INT MarkIdx = 0; MarkIdx < RemovedModules.Num(); MarkIdx++)
			{
				UParticleModule* RemovedModule = RemovedModules(MarkIdx);
				RemovedModule->ClearFlags(RF_ForceTagExp);
				RemovedModule->SetFlags(RF_MarkedByCooker|RF_Transient);
				if (OutRemovedModules != NULL)
				{
					OutRemovedModules->Set(RemovedModule, TRUE);
				}
			}
		}

		// Update the list of modules in each emitter
		UpdateAllModuleLists();
	}

	return TRUE;
}

/**
 *	Update all emitter module lists
 */
void UParticleSystem::UpdateAllModuleLists()
{
	for (INT EmitterIdx = 0; EmitterIdx < Emitters.Num(); EmitterIdx++)
	{
		UParticleEmitter* Emitter = Emitters(EmitterIdx);
		if (Emitter != NULL)
		{
			for (INT LODIdx = 0; LODIdx < Emitter->LODLevels.Num(); LODIdx++)
			{
				UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIdx);
				if (LODLevel != NULL)
				{
					LODLevel->UpdateModuleLists();
				}
			}
		}
	}
}
#endif

/*-----------------------------------------------------------------------------
	UParticleSystemComponent implementation.
-----------------------------------------------------------------------------*/
#if WITH_EDITOR
void UParticleSystemComponent::CheckForErrors()
{
	for (INT IPIndex = 0; IPIndex < InstanceParameters.Num(); IPIndex++)
	{
		FParticleSysParam& Param = InstanceParameters(IPIndex);
		if (Param.ParamType == PSPT_Actor)
		{
			if (Param.Actor != NULL)
			{
				if ((Param.Actor->bNoDelete == FALSE) && (Param.Actor->IsStatic() == FALSE))

				{
					GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_PSysCompErrorBadActorRef" ), IPIndex, *GetPathName() ) ), TEXT( "PSysCompErrorBadActorRef" ) );
				}
			}
			else
			{
				GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_PSysCompErrorEmptyActorRef" ), IPIndex, *GetPathName() ) ), TEXT( "PSysCompErrorEmptyActorRef" ) );
			}
		}
		else
		if (Param.ParamType == PSPT_Material)
		{
			if (Param.Material == NULL)
			{
				GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_PSysCompErrorEmptyMaterialRef" ), IPIndex, *GetPathName() ) ), TEXT( "PSysCompErrorEmptyMaterialRef" ) );
			}
		}
	}
}
#endif

void UParticleSystemComponent::PostLoad()
{
	Super::PostLoad();

#if MOBILE
	// If we're never going to be visible, drop our mesh reference so it gets garbage collected
	// (on mobile where we can't change DetailMode at runtime [note that consoles do change for splitscreen])
	if (DetailMode > GSystemSettings.DetailMode)
	{
		Template = NULL;
	}
#endif

	if (Template)
	{
		Template->ConditionalPostLoad();
	}
	bIsViewRelevanceDirty = TRUE;

#if !UE3_RETAIL_TD
	// If the net index is not NONE (it was loaded from a level), the Ref Count needs to be incremented because it is transient
	if (GetNetIndex() != INDEX_NONE)
	{
		UParticleLightEnvironmentComponent* DLE = Cast<UParticleLightEnvironmentComponent>(LightEnvironment);
		if (DLE != NULL)
		{
			DLE->AddRef();
		}
	}

#endif
	// Initialize the system to avoid hitching
	//@todo.SAS. Do we want to make this a flag on the PSys?
	InitializeSystem();
}

void UParticleSystemComponent::Serialize( FArchive& Ar )
{
	Super::Serialize( Ar );
	
	// Take instance particle count/ size into account.
	for (INT InstanceIndex = 0; InstanceIndex < EmitterInstances.Num(); InstanceIndex++)
	{
		FParticleEmitterInstance* EmitterInstance = EmitterInstances(InstanceIndex);
		if( EmitterInstance != NULL )
		{
			INT Num, Max;
			EmitterInstance->GetAllocatedSize(Num, Max);
			Ar.CountBytes(Num, Max);
		}
	}
}

void UParticleSystemComponent::BeginDestroy()
{
	Super::BeginDestroy();
	ResetParticles(TRUE);
}

void UParticleSystemComponent::FinishDestroy()
{
	GParticleDataManager.RemoveParticleSystemComponent(this);
	for (INT EmitterIndex = 0; EmitterIndex < EmitterInstances.Num(); EmitterIndex++)
	{
		FParticleEmitterInstance* EmitInst = EmitterInstances(EmitterIndex);
		if (EmitInst)
		{
#if STATS
			EmitInst->PreDestructorCall();
#endif
			delete EmitInst;
			EmitterInstances(EmitterIndex) = NULL;
		}
	}
	Super::FinishDestroy();
}

/**
 * Returns the size of the object/ resource for display to artists/ LDs in the Editor.
 *
 * @return size of resource as to be displayed to artists/ LDs in the Editor.
 */
INT UParticleSystemComponent::GetResourceSize()
{
	UBOOL bInDataManager = GParticleDataManager.HasParticleSystemComponent(this);
	INT ResSize = 0;
	for (INT EmitterIdx = 0; EmitterIdx < EmitterInstances.Num(); EmitterIdx++)
	{
		FParticleEmitterInstance* EmitterInstance = EmitterInstances(EmitterIdx);
		if (EmitterInstance != NULL)
		{
			// If the data manager has the PSys, force it to report, regardless of a PSysComp scene info being present...
			ResSize += EmitterInstance->GetResourceSize(GExclusiveResourceSizeMode && !bInDataManager);
		}
	}
	return ResSize;
}

// Collision Handling...
UBOOL UParticleSystemComponent::SingleLineCheck(FCheckResult& Hit, AActor* SourceActor, const FVector& End, const FVector& Start, DWORD TraceFlags, const FVector& Extent)
{
	check(GWorld);

	return GWorld->SingleLineCheck(Hit, SourceActor, End, Start, TraceFlags, Extent);
}

void UParticleSystemComponent::Attach()
{
	// NULL out template if we're not allowing particles. This is not done in the Editor to avoid clobbering content via PIE.
	if( !GIsAllowingParticles && !GIsEditor )
	{
		Template = NULL;
	}

#if UE3_RETAIL_TD
	if (Template)
	{
		bAcceptsLights = Template->bLit;
#else
	UBOOL bAttachLightEnvToOwner = FALSE;
	if (Template)
	{
		const UBOOL bLit = (LODLevel >= 0 && Template->LODSettings.Num() > 0 && LODLevel < Template->LODSettings.Num()) ? 
			Template->LODSettings(LODLevel).bLit : FALSE;

		bAcceptsLights = bLit;

		if (Owner)
		{
			// If the particle system is lit, automatically setup a light environment for it
			if (bLit)
			{
				// Try to find and reuse a particle light environment on the particle system component's Owner first
				// Since there may be multiple lit particle system components on the same actor
				if (!LightEnvironment || !LightEnvironment->IsA(UParticleLightEnvironmentComponent::StaticClass()))
				{
					const UBOOL bIsInEmitterPool = Owner->IsA(AEmitterPool::StaticClass());

					for (INT ComponentIndex = 0; ComponentIndex < Owner->Components.Num(); ComponentIndex++)
					{
						UParticleLightEnvironmentComponent* PotentialDLE = Cast<UParticleLightEnvironmentComponent>(Owner->Components(ComponentIndex));

						if (PotentialDLE 
							&& PotentialDLE->bAllowDLESharing
							// Reuse this particle DLE if we're not from the emitter pool,
							&& (!bIsInEmitterPool 
								// Or if we are from the emitter pool and from the same template and instigator
								|| (PotentialDLE->SharedParticleSystem == Template &&
									PotentialDLE->SharedInstigator == LightEnvironmentSharedInstigator &&
									// And if the particle DLE has not be reused by too many particle components
									// This limit allows us to control particle lighting rate for things like lit footstep effects, and lit smoke hit effects
									PotentialDLE->NumPooledReuses <= MaxLightEnvironmentPooledReuses
									)
								)
							)
						{
							SetLightEnvironment(PotentialDLE);
							// Add a reference to the shared particle light environment
							PotentialDLE->AddRef();
							break;
						}
					}
				}

				// If we weren't able to find and share a DLE, create a new one
				if (!LightEnvironment || !LightEnvironment->IsA(UParticleLightEnvironmentComponent::StaticClass()))
				{
					INC_DWORD_STAT(STAT_NumParticleDLEs);
					// Create a particle light environment using LightEnvironmentClass to allow base classes to easily override the type
					UParticleLightEnvironmentComponent* DLE = ConstructObject<UParticleLightEnvironmentComponent>(LightEnvironmentClass, Owner);
					DLE->SharedParticleSystem = Template;
					DLE->SharedInstigator = LightEnvironmentSharedInstigator;
					SetLightEnvironment(DLE);
					// Mark the light environment as needing attached
					bAttachLightEnvToOwner = TRUE;
					if (Owner->IsA(AEmitter::StaticClass()))
					{
						// If the owner is an AEmitter, set it's LightEnvironment reference so that artists can modify the DLE properties
						Cast<AEmitter>(Owner)->LightEnvironment = DLE;
					}
				}
				// If the LightEnvironment component is already in the owner's Components array, don't attach it here. The component will 
				// likely get attached later. If attached here as well, there will be duplicate entries in the owner's Component's array. 
				else if (!LightEnvironment->IsAttached() && !Owner->Components.ContainsItem(LightEnvironment))
				{
					// Mark the light environment as needing attached
					bAttachLightEnvToOwner = TRUE;
				}

				INC_DWORD_STAT(STAT_NumLitParticleComponents);
			}
			else
			{
				// Remove the DLE if the particle system is not lit but a DLE is present,
				// Which can happen if bLit was just changed on the UParticleSystem and it was reset in levels.
				if (LightEnvironment && LightEnvironment->IsAttached())
				{
					UParticleLightEnvironmentComponent* DLE = CastChecked<UParticleLightEnvironmentComponent>(LightEnvironment);
					DLE->RemoveRef();
					checkSlow(DLE->bAllowDLESharing || DLE->GetRefCount() == 0);
					if (DLE->GetRefCount() == 0)
					{
						DEC_DWORD_STAT(STAT_NumParticleDLEs);
					}
				}
				SetLightEnvironment(NULL);
				if (Owner->IsA(AEmitter::StaticClass()))
				{
					Cast<AEmitter>(Owner)->LightEnvironment = NULL;
				}
			}
		}

#endif
		if (Template->bHasPhysics)
		{
			TickGroup = TG_PreAsyncWork;
			
			AEmitter* EmitterOwner = Cast<AEmitter>(GetOwner());
			if (EmitterOwner)
			{
				EmitterOwner->TickGroup = TG_PreAsyncWork;
			}
		}

		if (LODLevel == -1)
		{
			// Force it to LODLevel 0
			LODLevel = 0;
		}
	}

	Super::Attach();

	if (Template && bAutoActivate && (EmitterInstances.Num() == 0 || bResetOnDetach))
	{
		InitializeSystem();
	}

	if (Template && (bIsActive == FALSE) && (bAutoActivate == TRUE)&& (EmitterInstances.Num() > 0) && (bWasDeactivated == FALSE))
	{
		SetActive(TRUE);
	}

	if (Template)
	{
//		if (SceneInfo != NULL)
		{
			GParticleDataManager.AddParticleSystemComponent(this);
		}
	}

	bJustAttached = TRUE;

#if !UE3_RETAIL_TD
	if (bAttachLightEnvToOwner)
	{
		// Attach the light environment component to Owner
		// Attaching a DLE may attach components using it, so we do this after the call to Super::Attach() above to avoid re-entry.
		Owner->AttachComponent(LightEnvironment);
	}
#endif

}

void UParticleSystemComponent::UpdateTransform()
{
	if (bIsActive)
	{
		if (bSkipUpdateDynamicDataDuringTick == FALSE)
		{
			Super::UpdateTransform();
			// This may be set by code that is ticking the system itself...
			// Don't bother updating the data manager during this time.
			GParticleDataManager.AddParticleSystemComponent(this);
		}
		else
		{
			// skip the Primitive component update to avoid updating the render thread
			UActorComponent::UpdateTransform();
			SetTransformedToWorld();
			UpdateBounds();
			UpdateRBKinematicData();
		}
	}
}

void UParticleSystemComponent::Detach( UBOOL bWillReattach )
{
	if (bResetOnDetach)
	{
		// Empty the EmitterInstance array.
		ResetParticles();
	}
	else
	{
		// tell emitter instances that we were detached, but don't clear them
		for (INT InstanceIndex = 0; InstanceIndex < EmitterInstances.Num(); InstanceIndex++)
		{
			FParticleEmitterInstance* EmitterInstance = EmitterInstances(InstanceIndex);
			if (EmitterInstance != NULL && !bWillReattach)
			{
				EmitterInstance->RemovedFromScene();
			}
		}
	}

	if (GIsGame == TRUE)
	{
		GParticleDataManager.RemoveParticleSystemComponent(this);
	}

	if (LightEnvironment)
	{
		DEC_DWORD_STAT(STAT_NumLitParticleComponents);
	}

	Super::Detach( bWillReattach );
}

void UParticleSystemComponent::UpdateDynamicData()
{
	if (SceneInfo)
	{
		FParticleSystemSceneProxy* SceneProxy = (FParticleSystemSceneProxy*)Scene_GetProxyFromInfo(SceneInfo);
		UpdateDynamicData(SceneProxy);
	}
}


/**
 * Static: Supplied with a chunk of replay data, this method will create dynamic emitter data that can
 * be used to render the particle system
 *
 * @param	EmitterInstance		Emitter instance this replay is playing on
 * @param	EmitterReplayData	Incoming replay data of any time, cannot be NULL
 * @param	bSelected			TRUE if the particle system is currently selected
 *
 * @return	The newly created dynamic data, or NULL on failure
 */
#if !UE3_RETAIL_TD
FDynamicEmitterDataBase* UParticleSystemComponent::CreateDynamicDataFromReplay( FParticleEmitterInstance* EmitterInstance, 
	const FDynamicEmitterReplayDataBase* EmitterReplayData, UBOOL bSelected )
{
	checkSlow(EmitterInstance && EmitterInstance->CurrentLODLevel);
	check( EmitterReplayData != NULL );

	// Allocate the appropriate type of emitter data
	FDynamicEmitterDataBase* EmitterData = NULL;

	switch( EmitterReplayData->eEmitterType )
	{
#if WITH_APEX_PARTICLES
		case DET_Apex:
			{
				FDynamicApexEmitterData* NewEmitterData = ::new FDynamicApexEmitterData(EmitterInstance->CurrentLODLevel->RequiredModule,NULL,NULL);
				// Setup dynamic render data.  Only call this AFTER filling in source data for the emitter.
				NewEmitterData->Init( bSelected );
				EmitterData = NewEmitterData;
			}
			break;
#endif
		case DET_Sprite:
			{
				// Allocate the dynamic data
				FDynamicSpriteEmitterData* NewEmitterData = ::new FDynamicSpriteEmitterData(EmitterInstance->CurrentLODLevel->RequiredModule);

				// Fill in the source data
				const FDynamicSpriteEmitterReplayData* SpriteEmitterReplayData =
					static_cast< const FDynamicSpriteEmitterReplayData* >( EmitterReplayData );
				NewEmitterData->Source = *SpriteEmitterReplayData;

				// Setup dynamic render data.  Only call this AFTER filling in source data for the emitter.
				NewEmitterData->Init( bSelected );

				EmitterData = NewEmitterData;
			}
			break;

		case DET_SubUV:
			{
				// Allocate the dynamic data
				FDynamicSubUVEmitterData* NewEmitterData = ::new FDynamicSubUVEmitterData(EmitterInstance->CurrentLODLevel->RequiredModule);

				// Fill in the source data
				const FDynamicSubUVEmitterReplayData* SubUVEmitterReplayData =
					static_cast< const FDynamicSubUVEmitterReplayData* >( EmitterReplayData );
				NewEmitterData->Source = *SubUVEmitterReplayData;

				// Setup dynamic render data.  Only call this AFTER filling in source data for the emitter.
				NewEmitterData->Init( bSelected );

				EmitterData = NewEmitterData;
			}
			break;

		case DET_Mesh:
			{
				// Allocate the dynamic data
				FDynamicMeshEmitterData* NewEmitterData = ::new FDynamicMeshEmitterData(EmitterInstance->CurrentLODLevel->RequiredModule);

				// Fill in the source data
				const FDynamicMeshEmitterReplayData* MeshEmitterReplayData =
					static_cast< const FDynamicMeshEmitterReplayData* >( EmitterReplayData );
				NewEmitterData->Source = *MeshEmitterReplayData;

				// Setup dynamic render data.  Only call this AFTER filling in source data for the emitter.

				// @todo: Currently we're assuming the original emitter instance is bound to the same mesh as
				//        when the replay was generated (safe), and various mesh/material indices are intact.  If
				//        we ever support swapping meshes/material on the fly, we'll need cache the mesh
				//        reference and mesh component/material indices in the actual replay data.

				if( EmitterInstance != NULL )
				{
					FParticleMeshEmitterInstance* MeshEmitterInstance =
						static_cast< FParticleMeshEmitterInstance* >( EmitterInstance );

					if( MeshEmitterInstance->MeshComponentIndex != -1 &&
						MeshEmitterInstance->MeshComponentIndex < MeshEmitterInstance->Component->SMComponents.Num() )
					{
						UStaticMeshComponent* MeshComponent =
							MeshEmitterInstance->Component->SMComponents( MeshEmitterInstance->MeshComponentIndex );
						if( MeshComponent != NULL )
						{
							NewEmitterData->Init(
								bSelected,
								MeshEmitterInstance,
								MeshEmitterInstance->MeshTypeData->Mesh,
								MeshComponent,
								FALSE );	// Use NxFluid?
						}
					}

					EmitterData = NewEmitterData;
				}
			}
			break;

		case DET_Beam2:
			{
				// Allocate the dynamic data
				FDynamicBeam2EmitterData* NewEmitterData = ::new FDynamicBeam2EmitterData(EmitterInstance->CurrentLODLevel->RequiredModule);

				// Fill in the source data
				const FDynamicBeam2EmitterReplayData* Beam2EmitterReplayData =
					static_cast< const FDynamicBeam2EmitterReplayData* >( EmitterReplayData );
				NewEmitterData->Source = *Beam2EmitterReplayData;

				// Setup dynamic render data.  Only call this AFTER filling in source data for the emitter.
				NewEmitterData->Init( bSelected );

				EmitterData = NewEmitterData;
			}
			break;

		case DET_Trail2:
			{
				// Allocate the dynamic data
				FDynamicTrail2EmitterData* NewEmitterData = ::new FDynamicTrail2EmitterData(EmitterInstance->CurrentLODLevel->RequiredModule);

				// Fill in the source data
				const FDynamicTrail2EmitterReplayData* Trail2EmitterReplayData =
					static_cast< const FDynamicTrail2EmitterReplayData* >( EmitterReplayData );
				NewEmitterData->Source = *Trail2EmitterReplayData;

				// Setup dynamic render data.  Only call this AFTER filling in source data for the emitter.
				NewEmitterData->Init( bSelected );

				EmitterData = NewEmitterData;
			}
			break;

		case DET_Ribbon:
			{
				// Allocate the dynamic data
				FDynamicRibbonEmitterData* NewEmitterData = ::new FDynamicRibbonEmitterData(EmitterInstance->CurrentLODLevel->RequiredModule);

				// Fill in the source data
				const FDynamicRibbonEmitterReplayData* Trail2EmitterReplayData = static_cast<const FDynamicRibbonEmitterReplayData*>(EmitterReplayData);
				NewEmitterData->Source = *Trail2EmitterReplayData;
				// Setup dynamic render data.  Only call this AFTER filling in source data for the emitter.
				NewEmitterData->Init(bSelected);
				EmitterData = NewEmitterData;
			}
			break;

		case DET_AnimTrail:
			{
				// Allocate the dynamic data
				FDynamicAnimTrailEmitterData* NewEmitterData = ::new FDynamicAnimTrailEmitterData(EmitterInstance->CurrentLODLevel->RequiredModule);
				// Fill in the source data
				const FDynamicTrailsEmitterReplayData* AnimTrailEmitterReplayData = static_cast<const FDynamicTrailsEmitterReplayData*>(EmitterReplayData);
				NewEmitterData->Source = *AnimTrailEmitterReplayData;
				// Setup dynamic render data.  Only call this AFTER filling in source data for the emitter.
				NewEmitterData->Init(bSelected);
				EmitterData = NewEmitterData;
			}
			break;

		default:
			{
				// @todo: Support capture of other particle system types
			}
			break;
	}

	return EmitterData;
}



/**
 * Creates dynamic particle data for rendering the particle system this frame.  This function
 * handle creation of dynamic data for regularly simulated particles, but also handles capture
 * and playback of particle replay data.
 *
 * @return	Returns the dynamic data to render this frame
 */
#endif
FParticleDynamicData* UParticleSystemComponent::CreateDynamicData()
{
	FParticleDynamicData* ParticleDynamicData = new FParticleDynamicData();
	{
		SCOPE_CYCLE_COUNTER(STAT_ParticleMemTime);
		INC_DWORD_STAT(STAT_DynamicPSysCompCount);
		INC_DWORD_STAT_BY(STAT_DynamicPSysCompMem, sizeof(FParticleDynamicData));
	}
#if UE3_RETAIL_TD
	if (!bForcedInActive)
	{
		const UBOOL bSelected = IsOwnerSelected();
		ParticleDynamicData->DynamicEmitterDataArray.Empty(EmitterInstances.Num());
		for (INT Index = 0; Index < EmitterInstances.Num(); ++Index)
		{
			FParticleEmitterInstance* Instance = EmitterInstances(Index);
			if (Instance)
			{
				FDynamicEmitterDataBase* Packet = Instance->GetDynamicData(bSelected);
				if (Packet)
				{
					ParticleDynamicData->DynamicEmitterDataArray.AddItem(Packet);
				}
			}
		}
	}
#else
	if (Template)
	{
		ParticleDynamicData->SystemPositionForMacroUVs = LocalToWorld.TransformFVector(Template->MacroUVPosition);
		ParticleDynamicData->SystemRadiusForMacroUVs = Template->MacroUVRadius;
	}

	if( ReplayState == PRS_Replaying )
	{
		// Do we have any replay data to play back?
		UParticleSystemReplay* ReplayData = FindReplayClipForIDNumber( ReplayClipIDNumber );
		if( ReplayData != NULL )
		{
			// Make sure the current frame index is in a valid range
			if( ReplayData->Frames.IsValidIndex( ReplayFrameIndex ) )
			{
				// Grab the current particle system replay frame
				const FParticleSystemReplayFrame& CurReplayFrame = ReplayData->Frames( ReplayFrameIndex );


				// Fill the emitter dynamic buffers with data from our replay
				ParticleDynamicData->DynamicEmitterDataArray.Empty( CurReplayFrame.Emitters.Num() );
				for( INT CurEmitterIndex = 0; CurEmitterIndex < CurReplayFrame.Emitters.Num(); ++CurEmitterIndex )
				{
					const FParticleEmitterReplayFrame& CurEmitter = CurReplayFrame.Emitters( CurEmitterIndex );

					const FDynamicEmitterReplayDataBase* CurEmitterReplay = CurEmitter.FrameState;
					check( CurEmitterReplay != NULL );

					FParticleEmitterInstance* EmitterInst = NULL;
					if( EmitterInstances.IsValidIndex( CurEmitter.OriginalEmitterIndex ) )
					{
						// Fill dynamic data from the replay frame data for this emitter so we can render it
						// Grab the original emitter instance for that this replay was generated from
						FDynamicEmitterDataBase* NewDynamicEmitterData =
							CreateDynamicDataFromReplay( EmitterInstances( CurEmitter.OriginalEmitterIndex ), CurEmitterReplay, IsOwnerSelected() );

						if( NewDynamicEmitterData != NULL )
						{
							ParticleDynamicData->DynamicEmitterDataArray.AddItem( NewDynamicEmitterData );
						}
					}
				}
			}
		}
	}
	else
	{
		FParticleSystemReplayFrame* NewReplayFrame = NULL;
		if( ReplayState == PRS_Capturing )
		{
			// If we don't have any replay data for this component yet, create some now
			UParticleSystemReplay* ReplayData = FindReplayClipForIDNumber( ReplayClipIDNumber );
			if( ReplayData == NULL )
			{
				// Create a new replay clip!
				ReplayData = ConstructObject< UParticleSystemReplay >( UParticleSystemReplay::StaticClass(), this );

				// Set the clip ID number
				ReplayData->ClipIDNumber = ReplayClipIDNumber;

				// Add this to the component's list of clips
				ReplayClips.AddItem( ReplayData );

				// We're modifying the component by adding a new replay clip
				MarkPackageDirty();
			}


			// Add a new frame!
			{
				const INT NewFrameIndex = ReplayData->Frames.Num();
				new( ReplayData->Frames ) FParticleSystemReplayFrame( EC_EventParm );
				NewReplayFrame = &ReplayData->Frames( NewFrameIndex );

				// We're modifying the component by adding a new frame
				MarkPackageDirty();
			}
		}

		// Is the particle system allowed to run?
		if( bForcedInActive == FALSE )
		{
			ParticleDynamicData->DynamicEmitterDataArray.Empty(EmitterInstances.Num());

			for (INT EmitterIndex = 0; EmitterIndex < EmitterInstances.Num(); EmitterIndex++)
			{
				FDynamicEmitterDataBase* NewDynamicEmitterData = NULL;
				FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
				if (EmitterInst)
				{
					// Generate the dynamic data for this emitter
					NewDynamicEmitterData = EmitterInst->GetDynamicData( IsOwnerSelected() );
					if( NewDynamicEmitterData != NULL )
					{
						NewDynamicEmitterData->bValid = TRUE;
						ParticleDynamicData->DynamicEmitterDataArray.AddItem( NewDynamicEmitterData );
						// Are we current capturing particle state?
						if( ReplayState == PRS_Capturing )
						{
							// Capture replay data for this particle system
							// NOTE: This call should always succeed if GetDynamicData succeeded earlier
							FDynamicEmitterReplayDataBase* NewEmitterReplayData = EmitterInst->GetReplayData();
							check( NewEmitterReplayData != NULL );


							// @todo: We could drastically reduce the size of replays in memory and
							//		on disk by implementing delta compression here.

							// Allocate a new emitter frame
							const INT NewFrameEmitterIndex = NewReplayFrame->Emitters.Num();
							new( NewReplayFrame->Emitters ) FParticleEmitterReplayFrame( EC_EventParm );
							FParticleEmitterReplayFrame* NewEmitterReplayFrame = &NewReplayFrame->Emitters( NewFrameEmitterIndex );

							// Store the replay state for this emitter frame.  Note that this will be
							// deleted when the parent object is garbage collected.
							NewEmitterReplayFrame->EmitterType = NewEmitterReplayData->eEmitterType;
							NewEmitterReplayFrame->OriginalEmitterIndex = EmitterIndex;
							NewEmitterReplayFrame->FrameState = NewEmitterReplayData;
						}
					}
				}
			}
		}
	}

#endif
	return ParticleDynamicData;
}



void UParticleSystemComponent::UpdateDynamicData(FParticleSystemSceneProxy* Proxy)
{
#if UE3_RETAIL_TD
	if (Proxy)
	{
		if (Template && EmitterInstances.Num() &&
			(bOverrideLODMethod ? LODMethod : Template->LODMethod) == PARTICLESYSTEMLODMETHOD_Automatic)
		{
			const FLOAT PendingDistance = Proxy->GetPendingLODDistance();
			INT BestLOD = 0;
			while (BestLOD + 1 < Template->LODDistances.Num() &&
				PendingDistance >= Template->LODDistances(BestLOD + 1))
			{
				++BestLOD;
			}
			if (LODLevel != BestLOD)
			{
				SetLODLevel(BestLOD);
			}
		}
		for (INT Index = 0; Index < EmitterInstances.Num(); ++Index)
		{
			const FParticleEmitterInstance* Instance = EmitterInstances(Index);
			if (Instance && Instance->ActiveParticles > 0)
			{
				Proxy->UpdateData(CreateDynamicData());
				return;
			}
		}
		Proxy->UpdateData(NULL);
	}
#else
	if (Proxy)
	{
		if (EmitterInstances.Num() > 0)
		{
			INT LiveCount = 0;
			for (INT EmitterIndex = 0; EmitterIndex < EmitterInstances.Num(); EmitterIndex++)
			{
				FParticleEmitterInstance* EmitInst = EmitterInstances(EmitterIndex);
				if (EmitInst)
				{
					if (EmitInst->ActiveParticles > 0)
					{
						LiveCount++;
					}
				}
			}

			// Only proceed if we have any live particles or if we're actively replaying/capturing
			if ((GIsEditor == TRUE) || (GbEnableGameThreadLODCalculation == FALSE))
			{
				if (AccumLODDistanceCheckTime > Template->LODDistanceCheckTime)
				{
					AccumLODDistanceCheckTime	= 0.0f;
					bLODUpdatePending = TRUE;
				}
			}

			if ((bLODUpdatePending == TRUE) || (LiveCount > 0) || (ReplayState != PRS_Disabled))
			{
				// Create the dynamic data for rendering this particle system
				FParticleDynamicData* ParticleDynamicData = CreateDynamicData();
				ParticleDynamicData->bNeedsLODDistanceUpdate = bLODUpdatePending;

				// Render the particles
				Proxy->UpdateData( ParticleDynamicData );
			}
			else
			{
				Proxy->UpdateData(NULL);
			}
		}
		else
		{
			Proxy->UpdateData(NULL);
		}
	}
#endif
}

void UParticleSystemComponent::UpdateViewRelevance(FParticleSystemSceneProxy* Proxy)
{
	if ((LODLevel >= 0) && (LODLevel < CachedViewRelevanceFlags.Num()))
	{
		Proxy->UpdateViewRelevance(CachedViewRelevanceFlags(LODLevel));
	}
	else
	if ((LODLevel == -1) && (CachedViewRelevanceFlags.Num() >= 1))
	{
		Proxy->UpdateViewRelevance(CachedViewRelevanceFlags(0));
	}
	else
	{
		FMaterialViewRelevance TempViewRel;
		Proxy->UpdateViewRelevance(TempViewRel);
	}

#if !UE3_RETAIL_TD
	bRecacheViewRelevance = FALSE;
#endif
}

void UParticleSystemComponent::UpdateLODInformation()
{
	if (GIsGame || (GIsEditor && GbEnableEditorPSysRealtimeLOD))
	{
		FParticleSystemSceneProxy* SceneProxy = (FParticleSystemSceneProxy*)Scene_GetProxyFromInfo(SceneInfo);
		if (SceneProxy)
		{
			if (EmitterInstances.Num() > 0)
			{
				BYTE CheckLODMethod = PARTICLESYSTEMLODMETHOD_DirectSet;
				if (bOverrideLODMethod)
				{
					CheckLODMethod = LODMethod;
				}
				else
				{
					if (Template)
					{
						CheckLODMethod = Template->LODMethod;
					}
				}

				if (CheckLODMethod == PARTICLESYSTEMLODMETHOD_Automatic)
				{
					FLOAT PendingDistance = SceneProxy->GetPendingLODDistance();
					if (PendingDistance > 0.0f)
					{
						INT LODIndex = 0;
						for (INT LODDistIndex = 1; LODDistIndex < Template->LODDistances.Num(); LODDistIndex++)
						{
							if (Template->LODDistances(LODDistIndex) > SceneProxy->GetPendingLODDistance())
							{
								break;
							}
							LODIndex = LODDistIndex;
						}

						if (LODIndex != LODLevel)
						{
							SetLODLevel(LODIndex);
						}
					}
				}
			}
		}
	}
	else
	{
#if WITH_EDITORONLY_DATA
		if (LODLevel != EditorLODLevel)
		{
			SetLODLevel(EditorLODLevel);
		}
#endif // WITH_EDITORONLY_DATA
	}
}

/** Orients the Z axis of the ParticleSystemComponent toward the camera while preserving the X axis direction */
void UParticleSystemComponent::OrientZAxisTowardCamera()
{
	// Orient the Z axis toward the camera
	if (GetOwner() && GetOwner()->GetALocalPlayerController() && GetOwner()->GetALocalPlayerController()->PlayerCamera)
	{
		// Local Z axis
		FVector LocalZAxis = FVector(0,0,1);

		// Direction of the camera
		FVector DirToCamera	= GetOwner()->GetALocalPlayerController()->PlayerCamera->Location - LocalToWorld.GetOrigin();
		DirToCamera.Normalize();

		// Convert the camera direction to local space
		DirToCamera = LocalToWorld.InverseTransformNormal(DirToCamera);

		// We don't want to change the X axis during rotation
		DirToCamera.X = 0.f;

		// Now, the angle between DirToCamera and LocalZAxis can be computed via the 
		// dot product since we want the rotation on a plane
		float Angle = appAcos((LocalZAxis | DirToCamera) / DirToCamera.Size());

		// Adjust our rotation
		Rotation.Roll += int(Angle * 65536.f/(2.f*PI));
	}
}

/** 
 * Returns the the correct LocalToWorld transform for this system if attached to a skeletal mesh
 * @param	Transform		output transform if it exists
 * @return					Returns true if the transform exists
 */
bool UParticleSystemComponent::GetSkeletalMeshAttachmentTransform(FMatrix &Transform)
{
	if (IsAttached() && GetOwner()->AllComponents.ContainsItem(this))
	{
		for (INT i = 0; i < GetOwner()->AllComponents.Num(); i++)
		{
			USkeletalMeshComponent* Mesh = Cast<USkeletalMeshComponent>(Owner->AllComponents(i));
			INT AttachmentIndex = 0;
			if (Mesh != NULL)
			{
				//find the attachment
				for(UINT AttachmentIndex = 0; AttachmentIndex < (UINT)(Mesh->Attachments.Num()); AttachmentIndex++)
				{
					FAttachment &Attachment = Mesh->Attachments(AttachmentIndex);
					if( Attachment.Component == this)
					{
						Transform = Mesh->GetAttachmentLocalToWorld(Attachment);
						return TRUE;
					}
				}
			}
		}	
	}		
	return FALSE;
}

#if WITH_EDITOR
//@todo. Remove this hack once PostEditChangeChainProperty can properly
// identify the index of an array entry...
// This will not work if we ever call PreEditChange mulitple times prior
// to calling the Post.
TMap<UParticleSystemComponent*,TArray<FColor> > GPsysParamColors;
#endif

void UParticleSystemComponent::PreEditChange(UProperty* PropertyThatWillChange)
{
	ResetParticles();
	Super::PreEditChange(PropertyThatWillChange);

#if WITH_EDITOR
	//@HACK. Store off the current colors
	TArray<FColor>* ColorArray = GPsysParamColors.Find(this);
	if (ColorArray == NULL)
	{
		TArray<FColor> TempColorArray;
		GPsysParamColors.Set(this, TempColorArray);
		ColorArray = GPsysParamColors.Find(this);
	}
	check(ColorArray);
	ColorArray->Empty(InstanceParameters.Num());
	for (INT InstIdx = 0; InstIdx < InstanceParameters.Num(); InstIdx++)
	{
		FParticleSysParam& PSysParam = InstanceParameters(InstIdx);
		ColorArray->AddItem(PSysParam.Color);
	}
#endif
}

void UParticleSystemComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UParticleSystemComponent::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
#if WITH_EDITOR
	if (PropertyChangedEvent.PropertyChain.Num() > 0)
	{
		UProperty* MemberProperty = PropertyChangedEvent.PropertyChain.GetActiveMemberNode()->GetValue();
		if ( MemberProperty != NULL )
		{
			FName MemberPropertyName = MemberProperty->GetFName();
 			if (MemberPropertyName == FName(TEXT("InstanceParameters")))
 			{
				FName PropertyName = PropertyChangedEvent.Property->GetFName();
				if ((PropertyName == TEXT("Color")) ||
					(PropertyName == TEXT("R")) ||
					(PropertyName == TEXT("G")) ||
					(PropertyName == TEXT("B")))
				{
					TArray<FColor>* ColorArray = GPsysParamColors.Find(this);
					if (ColorArray != NULL)
					{
						//@todo. once the property code can give the correct index, only update
						// the entry that was actually changed!
						// This function does not return an index into the array at the moment...
						// INT InstParamIdx = PropertyChangedEvent.GetArrayIndex(TEXT("InstanceParameters"));
						for (INT InstIdx = 0; InstIdx < InstanceParameters.Num(); InstIdx++)
						{
							if (InstIdx < ColorArray->Num())
							{
								FParticleSysParam& PSysParam = InstanceParameters(InstIdx);
								if (PSysParam.ParamType == PSPT_Vector
#if !UE3_RETAIL_TD
									|| PSysParam.ParamType == PSPT_VectorRand
#endif
								)
								{
									//@HACK. See if the colors have been changed
									if ((InstIdx < GPsysParamColors.Num()) && 
										((*ColorArray)(InstIdx) != PSysParam.Color))
									{
										PSysParam.Vector.X = PSysParam.Color.R / 255.0f;
										PSysParam.Vector.Y = PSysParam.Color.G / 255.0f;
										PSysParam.Vector.Z = PSysParam.Color.B / 255.0f;

										GCallbackEvent->Send(CALLBACK_ForcePropertyWindowRebuild, this->Owner);
									}
								}
							}
						}
					}
				}
			}
		}
	}
#endif

	Super::PostEditChangeChainProperty(PropertyChangedEvent);

	bIsViewRelevanceDirty = TRUE;

	InitializeSystem();
	if (bAutoActivate)
	{
		ActivateSystem();
	}
}

void UParticleSystemComponent::UpdateBounds()
{
#if !UE3_RETAIL_TD
	if (bSkipBoundsUpdate == FALSE)
	{
#endif
		FBox BoundingBox;
		BoundingBox.Init();

		if( Template && Template->bUseFixedRelativeBoundingBox )
		{
			// Use hardcoded relative bounding box from template.
			BoundingBox	= Template->FixedRelativeBoundingBox.TransformBy(LocalToWorld);
		}
		else
		{
			BoundingBox += LocalToWorld.GetOrigin();

			for (INT i=0; i<EmitterInstances.Num(); i++)
			{
				FParticleEmitterInstance* EmitterInstance = EmitterInstances(i);
				if( EmitterInstance && EmitterInstance->HasActiveParticles() )
				{
					BoundingBox += EmitterInstance->GetBoundingBox();
				}
			}

			// Expand the actual bounding-box slightly so it will be valid longer in the case of expanding particle systems.
			const FVector ExpandAmount = BoundingBox.GetExtent() * 0.1f;
			BoundingBox = FBox(BoundingBox.Min - ExpandAmount, BoundingBox.Max + ExpandAmount);
		}

		Bounds = FBoxSphereBounds(BoundingBox);
#if !UE3_RETAIL_TD
	}
#endif
}

void UParticleSystemComponent::Tick(FLOAT DeltaTime)
{
	SCOPE_CYCLE_COUNTER(STAT_PSysCompTickTime);

#if PERF_TRACK_DETAILED_PARTICLE_TICK_STATS
	// Keep track of start time if tracking is enabled.
	DOUBLE StartTime = 0;
	// Create an instance on first use to avoid order of operations with regards to static construction.
	if( !GParticleTickStatManager )
	{
		GParticleTickStatManager = new FParticleTickStatManager();
	}
	// appSeconds can be comparatively costly so we only call it when the stats are enabled.
	if( GParticleTickStatManager->bIsEnabled )
	{
		StartTime = appSeconds();
	}
	// Cache the template as particle finished might reset it.
	UParticleSystem* CachedTemplate = Template;
#endif

	// Bail out if inactive and not AutoActivate
	if ((bIsActive == FALSE) && (bAutoActivate == FALSE))
	{
		return;
	}

	// Bail out if there is no template, there are no instances, or we're running a dedicated server and we don't update on those
	if ((Template == NULL) || (EmitterInstances.Num() == 0) || (Template->Emitters.Num() == 0) || 
		((bUpdateOnDedicatedServer == FALSE) && (GWorld->GetNetMode() == NM_DedicatedServer)))
	{
		return;
	}

	// System settings may have been lowered. Support late deactivation.
	const UBOOL bDetailModeAllowsRendering	= DetailMode <= GSystemSettings.DetailMode;
	if ( bDetailModeAllowsRendering == FALSE )
	{
		if ( bIsActive )
		{
			DeactivateSystem();
			GParticleDataManager.AddParticleSystemComponent(this);
		}
		return;
	}

	// Bail out if MaxSecondsBeforeInactive > 0 and we haven't been rendered the last MaxSecondsBeforeInactive seconds.
	if (bWarmingUp == FALSE)
	{
		const FLOAT MaxSecondsBeforeInactive = Max( SecondsBeforeInactive, Template->SecondsBeforeInactive );
		if( MaxSecondsBeforeInactive > 0 
			&&	AccumTickTime > MaxSecondsBeforeInactive//SecondsBeforeInactive
			&&	GIsGame )
		{
			const FLOAT CurrentTimeSeconds = GWorld->GetTimeSeconds();
			if( CurrentTimeSeconds > (LastRenderTime + MaxSecondsBeforeInactive) )
			{
				bForcedInActive = TRUE;

#if !UE3_RETAIL_TD
				SpawnEvents.Empty();
				DeathEvents.Empty();
				CollisionEvents.Empty();
				KismetEvents.Empty();
				AttractorCollisionEvents.Empty();

#endif
				return;
			}
		}

#if !UE3_RETAIL_TD
		AccumLODDistanceCheckTime += DeltaTime;
		if ((GIsGame == TRUE) &&  (GbEnableGameThreadLODCalculation == TRUE))
		{
			if (AccumLODDistanceCheckTime > Template->LODDistanceCheckTime)
			{
				AccumLODDistanceCheckTime	= 0.0f;
				UBOOL bCalculateLODLevel = 
 					(bOverrideLODMethod == TRUE) ? (LODMethod == PARTICLESYSTEMLODMETHOD_Automatic) : 
 					 	(Template ? (Template->LODMethod == PARTICLESYSTEMLODMETHOD_Automatic) : FALSE);
				if (bCalculateLODLevel == TRUE)
				{
						FVector EffectPosition = LocalToWorld.GetOrigin();
						INT DesiredLODLevel = DetermineLODLevelForLocation(EffectPosition);
					SetLODLevel(DesiredLODLevel);
				}
			}
		}
		else
		{
			if (bLODUpdatePending == TRUE)
			{
				UpdateLODInformation();
				bLODUpdatePending = FALSE;
			}
		}
#endif

	}

#if WITH_EDITORONLY_DATA && !UE3_RETAIL_TD
	INT LocalEditorDetailMode = GSystemSettings.DetailMode;
	if (GIsEditor && !GIsGame)
	{
		// If the template for this component is currently opened in cascade and
		// particle LOD preview mode isn't active in the editor, then we need to
		// apply Cascade's Detail Level setting
		GSystemSettings.DetailMode = (!GbEnableEditorPSysRealtimeLOD && (EditorDetailMode >= 0))? EditorDetailMode: GSystemSettings.DetailMode;
	}
#endif

	bForcedInActive = FALSE;
#if UE3_RETAIL_TD
	DeltaTime *= GetOwner() ? GetOwner()->CustomTimeDilation : 1.0f;
#else
	DeltaTime *= (GetOwner() ? GetOwner()->CustomTimeDilation : 1.f) * CustomTimeDilation;
#endif

	AccumTickTime += DeltaTime;

	if (bUpdateComponentInTick && GetOwner() != NULL && (NeedsReattach() || NeedsUpdateTransform()))
	{
		if (GetOwner()->Components.ContainsItem(this))
		{
			// directly attached
			UpdateComponent(GetScene(), GetOwner(), GetOwner()->LocalToWorld());
		}
		else if (GWorld->TickGroup != TG_DuringAsyncWork) // we can't safely update everything during async work
		{
			// we have to tell the owner to update everything because we don't know what component we're attached to or how deep it is
			// we could fix this by having a pointer in ActorComponent to the SkeletalMeshComponent that is set in this case
			GetOwner()->ConditionalUpdateComponents(FALSE);
		}
		else
		{
			debugf(NAME_Warning, TEXT("%s (template: %s) needs update but can't be because it's in TG_DuringAsnycWork and indirectly attached!"), *GetName(), *Template->GetPathName());
		}
	}

#if !UE3_RETAIL_TD
	// Orient the Z axis toward the camera
	if (Template->bOrientZAxisTowardCamera)
	{
		OrientZAxisTowardCamera();
	}

#endif
	if (Template->SystemUpdateMode == EPSUM_FixedTime)
	{
		// Use the fixed delta time!
		DeltaTime = Template->UpdateTime_Delta;
	}

#if !UE3_RETAIL_TD
	// Clear out the events.
	SpawnEvents.Empty();
	DeathEvents.Empty();
	CollisionEvents.Empty();
	AttractorCollisionEvents.Empty();

#endif
	// Tick Subemitters.
	INT TotalActiveParticles = 0;
	INT EmitterIndex;
	for (EmitterIndex = 0; EmitterIndex < EmitterInstances.Num(); EmitterIndex++)
	{
		FParticleEmitterInstance* Instance = EmitterInstances(EmitterIndex);

		if (EmitterIndex + 1 < EmitterInstances.Num())
		{
			FParticleEmitterInstance* NextInstance = EmitterInstances(EmitterIndex+1);
			PREFETCH(NextInstance);
		}

		if (Instance && Instance->SpriteTemplate)
		{
			check(Instance->SpriteTemplate->LODLevels.Num() > 0);

			UParticleLODLevel* LODLevel = Instance->SpriteTemplate->GetCurrentLODLevel(Instance);
			if (LODLevel && LODLevel->bEnabled)
			{
				{
					SCOPE_CYCLE_COUNTER(STAT_ParticleTickTime);
					//warnf( TEXT( "STAT_ParticleTickTime Instance: %s %s %f %f %f %f"), *Template->GetFullName(), *GetOuter()->GetName(), LastRenderTime, AccumTickTime, SecondsBeforeInactive, Template->SecondsBeforeInactive  );
					Instance->Tick(DeltaTime, bSuppressSpawning);
				}
				TotalActiveParticles += Instance->ActiveParticles;
			}
		}
	}

#if !UE3_RETAIL_TD
	// Now, process any events that have occurred.
	for (EmitterIndex = 0; EmitterIndex < EmitterInstances.Num(); EmitterIndex++)
	{
		FParticleEmitterInstance* Instance = EmitterInstances(EmitterIndex);

		if (EmitterIndex + 1 < EmitterInstances.Num())
		{
			FParticleEmitterInstance* NextInstance = EmitterInstances(EmitterIndex+1);
			PREFETCH(NextInstance);
		}

		if (Instance && Instance->SpriteTemplate)
		{
			UParticleLODLevel* LODLevel = Instance->SpriteTemplate->GetCurrentLODLevel(Instance);
			if (LODLevel && LODLevel->bEnabled)
			{
				Instance->ProcessParticleEvents(DeltaTime, bSuppressSpawning);
			}
		}
	}

	// Clear out the Kismet events, as they should have been processed by now...
	KismetEvents.Empty();

#endif
	// Indicate that we have been ticked since being attached.
	bJustAttached = FALSE;

	// If component has just totally finished, call script event.
	const UBOOL bIsCompleted = HasCompleted(); 
	if (bIsCompleted && !bWasCompleted)
	{
		if ( DELEGATE_IS_SET(OnSystemFinished) )
		{
			delegateOnSystemFinished(this);
		}

		if (bIsCachedInPool)
		{
			ConditionalDetach();
			SetHiddenGame(TRUE);
		}
		else
		{
			// When system is done - destroy all subemitters etc. We don't need them any more.
			ResetParticles();
		}

		//deactivate the particle system so it will not continue to spawn
		DeactivateSystem();
	}
	bWasCompleted = bIsCompleted;

	// Update bounding box.
	if (!bWarmingUp && !bIsCompleted && !Template->bUseFixedRelativeBoundingBox)
	{
		// Compute the new system bounding box.
		FBox BoundingBox;
		BoundingBox.Init();

		for (INT i=0; i<EmitterInstances.Num(); i++)
		{
			FParticleEmitterInstance* Instance = EmitterInstances(i);
			if (Instance && Instance->SpriteTemplate)
			{
				UParticleLODLevel* LODLevel = Instance->SpriteTemplate->GetCurrentLODLevel(Instance);
				if (LODLevel && LODLevel->bEnabled)
				{
					BoundingBox += Instance->GetBoundingBox();
				}
			}
		}

#if UE3_RETAIL_TD
		const FBox NewBounds = Bounds.GetBox() + BoundingBox;
		if (NewBounds.Min != Bounds.GetBox().Min || NewBounds.Max != Bounds.GetBox().Max)
		{
			ConditionalUpdateTransform();
		}
#else
		TimeSinceLastForceUpdateTransform += DeltaTime;
		// Only update the primitive's bounding box in the octree if the system bounding box has gotten larger.
		if(!Bounds.GetBox().IsInside(BoundingBox.Min) 
			|| !Bounds.GetBox().IsInside(BoundingBox.Max)
			// Force an update every once in a while to shrink the bounds.
			|| TimeSinceLastForceUpdateTransform > MaxTimeBeforeForceUpdateTransform)
		{
			ConditionalUpdateTransform();
			TimeSinceLastForceUpdateTransform = 0.0f;
		}
#endif

	}

	PartSysVelocity = (LocalToWorld.GetOrigin() - OldPosition) / DeltaTime;
	OldPosition = LocalToWorld.GetOrigin();

	if (bIsViewRelevanceDirty)
	{
		CacheViewRelevanceFlags();
	}

	if (bSkipUpdateDynamicDataDuringTick == FALSE)
	{
		GParticleDataManager.AddParticleSystemComponent(this);
	}

#if PERF_TRACK_DETAILED_PARTICLE_TICK_STATS
	if( GParticleTickStatManager->bIsEnabled )
	{
		GParticleTickStatManager->UpdateStats( CachedTemplate, appSeconds() - StartTime, TotalActiveParticles );	
	}
#endif

#if WITH_EDITORONLY_DATA && !UE3_RETAIL_TD
	if (GIsEditor && !GIsGame)
	{
		// Reset the global Detail Level setting that was altered earlier in this function
		GSystemSettings.DetailMode = LocalEditorDetailMode;
	}
#endif
}

/**
 * Determine if the primitive supports motion blur velocity rendering by storing
 * motion blur transform info at the MeshElement level.
 *
 * @return TRUE if the primitive supports motion blur velocity rendering in its generated meshes
 */
#if !UE3_RETAIL_TD
UBOOL UParticleSystemComponent::HasMotionBlurVelocityMeshes() const
{
	for( INT InstanceIndex=0; InstanceIndex<EmitterInstances.Num(); InstanceIndex++ )
	{
		// mesh emitters can optionally have motion blur
		FParticleMeshEmitterInstance* MeshEmitterInstance = CastEmitterInstance<FParticleMeshEmitterInstance>(EmitterInstances(InstanceIndex));
		if( MeshEmitterInstance != NULL &&
			MeshEmitterInstance->MeshTypeData != NULL &&
			MeshEmitterInstance->MeshTypeData->bAllowMotionBlur)
		{
			return TRUE;			
		}
	}
	return FALSE;
}

/**
 * Determine if the given LODLevel requires motion blur velocity rendering.
 *
 *	@param	InLODIndex	The index of LOD level of interest
 *	@return TRUE		if the given LODLevel requires motion blur velocity rendering in its generated meshes
 */
UBOOL UParticleSystemComponent::LODLevelHasMotionBlurVelocityMeshes(INT InLODIndex) const
{
	if ((Template == NULL) || (InLODIndex == -1))
	{
		return FALSE;
	}

	for (INT EmitterIdx = 0; EmitterIdx < Template->Emitters.Num(); EmitterIdx++)
	{
		UParticleSpriteEmitter* SpriteEmitter = Cast<UParticleSpriteEmitter>(Template->Emitters(EmitterIdx));
		if (SpriteEmitter)
		{
			// Is the InLODIndex in range?
			if (InLODIndex < SpriteEmitter->LODLevels.Num())
			{
				UParticleLODLevel* LODLevel = SpriteEmitter->LODLevels(InLODIndex);
				if (LODLevel)
				{
					UParticleModuleTypeDataMesh* MeshTypeData = Cast<UParticleModuleTypeDataMesh>(LODLevel->TypeDataModule);
					if (MeshTypeData)
					{
						if (MeshTypeData->bAllowMotionBlur == TRUE)
						{
							// No need to look at additional emitters...
							return TRUE;
						}
					}
				}
			}
			else
			{
				// All emitters in a particle system must have the same number of LOD levels.
				// So, if it's outside of range on the first, it's outside for all.
				return FALSE;
			}
		}
	}

	return FALSE;
}

// If particles have not already been initialised (ie. EmitterInstances created) do it now.
#endif
void UParticleSystemComponent::InitParticles()
{
	if (IsTemplate() == TRUE)
	{
		return;
	}

	if (Template != NULL)
	{
		WarmupTime = Template->WarmupTime;
#if !UE3_RETAIL_TD
		WarmupTickRate = Template->WarmupTickRate;

		bSkipSpawnCountCheck = Template->bSkipSpawnCountCheck;

#endif
		// If nothing is initialized, create EmitterInstances here.
		if (EmitterInstances.Num() == 0)
		{
			SMComponents.Empty();
			SMMaterialInterfaces.Empty();

			const UBOOL bShowInEditor				= !HiddenEditor && (!Owner || !Owner->IsHiddenEd());
			const UBOOL bShowInGame					= !HiddenGame && (!Owner || !Owner->bHidden || bIgnoreOwnerHidden || bCastHiddenShadow);
			const UBOOL bDetailModeAllowsRendering	= DetailMode <= GSystemSettings.DetailMode;
			if ( bDetailModeAllowsRendering && ((GIsGame && bShowInGame) || (!GIsGame && bShowInEditor)) )
			{
				EmitterInstances.Empty(Template->Emitters.Num());
				for (INT Idx = 0; Idx < Template->Emitters.Num(); Idx++)
				{
					// Must have a slot for each emitter instance - even if it's NULL.
					// This is so the indexing works correctly.
					UParticleEmitter* Emitter = Template->Emitters(Idx);
					if (Emitter)
					{
						EmitterInstances.AddItem(Emitter->CreateInstance(this));
					}
					else
					{
						INT NewIndex = EmitterInstances.Add();
						EmitterInstances(NewIndex) = NULL;
					}
				}
				bWasCompleted = FALSE;
			}
		}
		else
		{
#if !UE3_RETAIL_TD
			// create new instances as needed
			for (INT Idx = 0; Idx < Template->Emitters.Num(); Idx++)
			{
				FParticleEmitterInstance* Instance = EmitterInstances(Idx);
				if (Instance)
				{
					Instance->SetHaltSpawning(FALSE);
				}
			}
#endif
			while (EmitterInstances.Num() < Template->Emitters.Num())
			{
				INT					Index	= EmitterInstances.Num();
				UParticleEmitter*	Emitter	= Template->Emitters(Index);
				if (Emitter)
				{
					FParticleEmitterInstance* Instance = Emitter->CreateInstance(this);
					EmitterInstances.AddItem(Instance);
					if (Instance)
					{
						Instance->InitParameters(Emitter, this);
					}
				}
				else
				{
					INT NewIndex = EmitterInstances.Add();
					EmitterInstances(NewIndex) = NULL;
				}
			}

			INT PreferredLODLevel = LODLevel;
			// re-initialize the instances
			for (INT Idx = 0; Idx < EmitterInstances.Num(); Idx++)
			{
				FParticleEmitterInstance* Instance = EmitterInstances(Idx);
				if (Instance != NULL)
				{
					UParticleEmitter* Emitter = NULL;
					if (Idx < Template->Emitters.Num())
					{
						Emitter = Template->Emitters(Idx);
					}
					if (Emitter)
					{
						Instance->InitParameters(Emitter, this, FALSE);
						Instance->Init();
						if (PreferredLODLevel >= Emitter->LODLevels.Num())
						{
							PreferredLODLevel = Emitter->LODLevels.Num() - 1;
						}
					}
					else
					{
						// Get rid of the 'phantom' instance
						Instance->RemovedFromScene();
#if STATS
						Instance->PreDestructorCall();
#endif
						delete Instance;
						EmitterInstances(Idx) = NULL;
					}
				}
				else
				{
					UParticleEmitter* Emitter = NULL;
					if (Idx < Template->Emitters.Num())
					{
						Emitter = Template->Emitters(Idx);
					}
					if (Emitter)
					{
						Instance = Emitter->CreateInstance(this);
						EmitterInstances(Idx) = Instance;
						if (Instance != NULL)
						{
							Instance->InitParameters(Emitter, this, FALSE);
							Instance->Init();
							if (PreferredLODLevel >= Emitter->LODLevels.Num())
							{
								PreferredLODLevel = Emitter->LODLevels.Num() - 1;
							}
						}
					}
					else
					{
						EmitterInstances(Idx) = NULL;
					}
				}
			}

			if (PreferredLODLevel != LODLevel)
			{
				// This should never be higher...
				check(PreferredLODLevel < LODLevel);
				LODLevel = PreferredLODLevel;
			}

			for (INT Idx = 0; Idx < EmitterInstances.Num(); Idx++)
			{
				FParticleEmitterInstance* Instance = EmitterInstances(Idx);
				// set the LOD levels here
				if (Instance)
				{
					Instance->CurrentLODLevelIndex	= LODLevel;
					Instance->CurrentLODLevel		= Instance->SpriteTemplate->LODLevels(Instance->CurrentLODLevelIndex);
				}
			}
		}
	}
}

void UParticleSystemComponent::ResetParticles(UBOOL bEmptyInstances)
{
	// Remove instances from scene.
	for( INT InstanceIndex=0; InstanceIndex<EmitterInstances.Num(); InstanceIndex++ )
	{
		FParticleEmitterInstance* EmitterInstance = EmitterInstances(InstanceIndex);
		if( EmitterInstance )
		{
			EmitterInstance->RemovedFromScene();
			if (GbEnableGameThreadLODCalculation == FALSE)
			{
				if (!(!GIsGame || bEmptyInstances))
				{
					EmitterInstance->SpriteTemplate	= NULL;
					EmitterInstance->Component	= NULL;
				}
			}
		}
	}

	// Set the system as deactive
	bIsActive	= FALSE;

	// Remove instances if we're not running gameplay.
	if (!GIsGame || bEmptyInstances)
	{
		if (GIsGame)
		{
			AEmitterPool* EmitterPool = NULL;
			if (GWorld && GWorld->GetWorldInfo())
			{
				EmitterPool = GWorld->GetWorldInfo()->MyEmitterPool;
				if (EmitterPool)
				{
					EmitterPool->FreeStaticMeshComponents(this);
				}
			}
		}

		SMComponents.Empty();
		SMMaterialInterfaces.Empty();
		for (INT EmitterIndex = 0; EmitterIndex < EmitterInstances.Num(); EmitterIndex++)
		{
			FParticleEmitterInstance* EmitInst = EmitterInstances(EmitterIndex);
			if (EmitInst)
			{
#if STATS
				EmitInst->PreDestructorCall();
#endif
				delete EmitInst;
				EmitterInstances(EmitterIndex) = NULL;
			}
		}
		EmitterInstances.Empty();
	}
	else
	{
		for (INT EmitterIndex = 0; EmitterIndex < EmitterInstances.Num(); EmitterIndex++)
		{
			FParticleEmitterInstance* EmitInst = EmitterInstances(EmitterIndex);
			if (EmitInst)
			{
				EmitInst->Rewind();
			}
		}
	}
}

void UParticleSystemComponent::ResetBurstLists()
{
	for (INT i=0; i<EmitterInstances.Num(); i++)
	{
		if (EmitterInstances(i))
		{
			EmitterInstances(i)->ResetBurstList();
		}
	}
}

void UParticleSystemComponent::SetTemplate(class UParticleSystem* NewTemplate)
{
	SCOPE_CYCLE_COUNTER(STAT_ParticleSetTemplateTime);

	if( GIsAllowingParticles || GIsEditor ) 
	{
		bIsViewRelevanceDirty = TRUE;

		UBOOL bIsTemplate = IsTemplate();
		// duplicated in ActivateSystem
		// check to see if we need to update the component
		if (bIsTemplate == FALSE && NewTemplate )
		{
			if (Owner != NULL)
			{
				FMatrix LocalToWorldTransform = Owner->LocalToWorld();
				
				//check if this system is attaches to a socket on a skeletal mesh and use that transform instead
				FMatrix AttachmentToWorldTransform;
				if (GetSkeletalMeshAttachmentTransform(AttachmentToWorldTransform))
				{
					LocalToWorldTransform = AttachmentToWorldTransform;
				}

				UpdateComponent(GWorld->Scene,Owner,LocalToWorldTransform);
			}
		}
		bWasCompleted = FALSE;
		// remember if we were active and therefore should restart after setting up the new template
		UBOOL bWasActive = bIsActive && !bWasDeactivated; 
		UBOOL bResetInstances = FALSE;
		if (NewTemplate != Template)
		{
			bResetInstances = TRUE;
		}
		if (bIsTemplate == FALSE)
		{
			ResetParticles(bResetInstances);
		}

		Template = NewTemplate;
		if (Template)
		{
			WarmupTime = Template->WarmupTime;
		}
		else
		{
			WarmupTime = 0.0f;
		}

		if( NewTemplate )
		{
			if ((bAutoActivate || bWasActive) && (bIsTemplate == FALSE))
			{
				ActivateSystem();
			}
			else
			{
				InitializeSystem();
			}

#if UE3_RETAIL_TD
			bAcceptsLights = NewTemplate->bLit;
#else
			bAcceptsLights = (LODLevel >= 0 && LODLevel < NewTemplate->LODSettings.Num() && NewTemplate->LODSettings.Num() > 0) ? 
				NewTemplate->LODSettings(LODLevel).bLit : FALSE;
#endif

			if ((SceneInfo == NULL) || bResetInstances)
			{
				BeginDeferredReattach();
			}
		}
		else
		{
			bAcceptsLights = FALSE;
		}
	}
	else
	{
		Template = NULL;
	}
}

void UParticleSystemComponent::ActivateSystem(UBOOL bFlagAsJustAttached)
{
	SCOPE_CYCLE_COUNTER(STAT_ParticleActivateTime);

	if (IsTemplate() == TRUE)
	{
		return;
	}

#if !FINAL_RELEASE
	if( GShouldLogAllParticleActivateSystemCalls == TRUE )
	{
		warnf( TEXT("%f ActivateSystem %s"), GWorld->GetWorldInfo()->TimeSeconds, *Template->GetName() );
	}
#endif

#if defined(_LOG_POTENTIAL_ACTIVATION_ERRORS_)
if (Template)
{
	if (EmitterInstances.Num() > 0)
	{
		INT LiveCount = 0;

		for (INT EmitterIndex =0; EmitterIndex < EmitterInstances.Num(); EmitterIndex++)
		{
			FParticleEmitterInstance* EmitInst = EmitterInstances(EmitterIndex);
			if (EmitInst)
			{
				LiveCount += EmitInst->ActiveParticles;
			}
		}

		if (LiveCount > 0)
		{
			debugf(TEXT("ActivateSystem called on PSysComp w/ live particles - %5d, %s"),
				LiveCount, *(Template->GetFullName()));
		}
	}
}
#endif  //#if defined(_LOG_POTENTIAL_ACTIVATION_ERRORS_)

	// System settings may have been lowered. Support late deactivation.
	const UBOOL bDetailModeAllowsRendering	= DetailMode <= GSystemSettings.DetailMode;

	if( GIsAllowingParticles && bDetailModeAllowsRendering )
	{
#if !UE3_RETAIL_TD
		// Force an LOD update
		if ((GIsGame == TRUE) && (LODMethod == PARTICLESYSTEMLODMETHOD_DirectSet))
		{
			// Set the LOD based on the GSystemSettings.ParticleLODBias
			if (GSystemSettings.ParticleLODBias > 0)
			{
				// This will take care of the bias
				SetLODLevel(0);
			}
		}
		else if ((GIsGame == TRUE) && (GbEnableGameThreadLODCalculation == TRUE))
		{
			FVector EffectPosition = LocalToWorld.GetOrigin();
			INT DesiredLODLevel = DetermineLODLevelForLocation(EffectPosition);
			if (DesiredLODLevel != LODLevel)
			{
				SetLODLevel(DesiredLODLevel);
			}
		}
		else
		{
			bLODUpdatePending = TRUE;
		}

#endif
		if (bFlagAsJustAttached)
		{
			bJustAttached = TRUE;
		}
	
		// Stop suppressing particle spawning.
		bSuppressSpawning = FALSE;
		
		// Set the system as active
		UBOOL bNeedToUpdateTransform = bWasDeactivated;
		bWasCompleted = FALSE;
		bWasDeactivated = FALSE;
		bIsActive = TRUE;

		if (SceneInfo == NULL)
		{
			BeginDeferredUpdateTransform();
		}

#if UE3_RETAIL_TD
		if (EmitterInstances.Num() && !GIsGame)
		{
			RewindEmitterInstances();
		}
		else
		{
			InitializeSystem();
		}

#else
		// if no instances, or recycling
		if (EmitterInstances.Num() == 0 || (GIsGame && (!bAutoActivate || bHasBeenActivated)))
		{
			InitializeSystem();
		}
		else if (EmitterInstances.Num() > 0 && !GIsGame)
		{
			// If currently running, re-activating rewinds the emitter to the start. Existing particles should stick around.
			for (INT i=0; i<EmitterInstances.Num(); i++)
			{
				if (EmitterInstances(i))
				{
					EmitterInstances(i)->Rewind();
					EmitterInstances(i)->SetHaltSpawning(FALSE);
				}
			}
		}

		// Flag the system as having been activated at least once
		bHasBeenActivated = TRUE;

#endif
		INT DesiredLODLevel = 0;
		UBOOL bCalculateLODLevel = 
			(bOverrideLODMethod == TRUE) ? (LODMethod != PARTICLESYSTEMLODMETHOD_DirectSet) : 
				(Template ? (Template->LODMethod != PARTICLESYSTEMLODMETHOD_DirectSet) : FALSE);
		// duplicated in SetTemplate
		// check to see if we need to update the component
		if (Owner != NULL)
		{
			if( bNeedToUpdateTransform )
			{
				DirtyTransform();
			}

			FMatrix LocalToWorldTransform = Owner->LocalToWorld();
			
			//check if this system is attaches to a socket on a skeletal mesh and use that transform instead
			FMatrix AttachmentToWorldTransform;
			if (GetSkeletalMeshAttachmentTransform(AttachmentToWorldTransform))
			{
				LocalToWorldTransform = AttachmentToWorldTransform;
			}

			UpdateComponent(GWorld->Scene,Owner,LocalToWorldTransform);
		}
		else if (bNeedToUpdateTransform)
		{
			ConditionalUpdateTransform();
		}

		if (bCalculateLODLevel)
		{
			FVector EffectPosition = LocalToWorld.GetOrigin();
			DesiredLODLevel = DetermineLODLevelForLocation(EffectPosition);
			if (GbEnableGameThreadLODCalculation == TRUE)
			{
				if (DesiredLODLevel != LODLevel)
				{
					bIsActive = TRUE;
				}
				SetLODLevel(DesiredLODLevel);
			}
		}

		if (WarmupTime != 0.0f)
		{
			UBOOL bSaveSkipUpdate = bSkipUpdateDynamicDataDuringTick;
			bSkipUpdateDynamicDataDuringTick = TRUE;
			bWarmingUp = TRUE;
			ResetBurstLists();

#if UE3_RETAIL_TD
			const FLOAT NativeWarmupTimeStep = 0.096f;
			WarmupTime = Min(WarmupTime, 4.0f);
			FLOAT WarmupElapsed = 0.0f;
			const FLOAT WarmupTimestep = NativeWarmupTimeStep;
#else
			FLOAT WarmupElapsed = 0.f;
			FLOAT WarmupTimestep = 0.032f;
			if (WarmupTickRate > 0)
			{
				WarmupTimestep = (WarmupTickRate <= WarmupTime) ? WarmupTickRate : WarmupTime;
			}

#endif
			while (WarmupElapsed < WarmupTime)
			{
				Tick(WarmupTimestep);
				WarmupElapsed += WarmupTimestep;
			}

			bWarmingUp = FALSE;
			WarmupTime = 0.0f;
			bSkipUpdateDynamicDataDuringTick = bSaveSkipUpdate;
		}
		AccumTickTime = 0.0;
	}

	GParticleDataManager.AddParticleSystemComponent(this);

	LastRenderTime = GWorld->GetTimeSeconds();
}

/**
 *	DeactivateSystem
 *	Called to deactivate the particle system.
 *
 *	@param	bResetParticles		If TRUE, call ResetParticles on each emitter.
 */
void UParticleSystemComponent::DeactivateSystem()
{
	if (IsTemplate() == TRUE)
	{
		return;
	}

	bSuppressSpawning = TRUE;
	bWasDeactivated = TRUE;

	for (INT i = 0; i < EmitterInstances.Num(); i++)
	{
		FParticleEmitterInstance*	Instance = EmitterInstances(i);
		if (Instance)
		{
			if (Instance->KillOnDeactivate)
			{
				//debugf(TEXT("%s killed on deactivate"),EmitterInstances(i)->GetName());
				Instance->RemovedFromScene();
#if STATS
				Instance->PreDestructorCall();
#endif
				delete Instance;
				EmitterInstances(i) = NULL;
			}
			else
			{
				Instance->OnDeactivateSystem();
			}
		}
	}

	LastRenderTime = GWorld->GetTimeSeconds();
}

/** calls ActivateSystem() or DeactivateSystem() only if the component is not already activated/deactivated
 * necessary because ActivateSystem() resets already active emitters so it shouldn't be called multiple times on looping effects
 * @param bNowActive - whether the system should be active
 */
void UParticleSystemComponent::SetActive(UBOOL bNowActive, UBOOL bFlagAsJustAttached)
{
	if (bNowActive)
	{
		if (!bIsActive || (bWasDeactivated || bWasCompleted))
		{
			ActivateSystem(bFlagAsJustAttached);
		}
	}
	else if (bIsActive && !(bWasDeactivated || bWasCompleted))
	{
		DeactivateSystem();
	}
}

/** stops the emitter, detaches the component, and resets the component's properties to the values of its template */
void UParticleSystemComponent::ResetToDefaults()
{
	if (!IsTemplate())
	{
		// make sure we're fully stopped and detached
		DeactivateSystem();
		SetTemplate(NULL);
		DetachFromAny();

		UParticleSystemComponent* Default = GetArchetype<UParticleSystemComponent>();

		// copy all non-native, non-duplicatetransient, non-Component properties we have from all classes up to and including UActorComponent
		for (UProperty* Property = GetClass()->PropertyLink; Property != NULL; Property = Property->PropertyLinkNext)
		{
			if ( !(Property->PropertyFlags & CPF_Native) && !(Property->PropertyFlags & CPF_DuplicateTransient) && !(Property->PropertyFlags & CPF_Component) &&
				Property->GetOwnerClass()->IsChildOf(UActorComponent::StaticClass()) )
			{
				Property->CopyCompleteValue((BYTE*)this + Property->Offset, (BYTE*)Default + Property->Offset, NULL, this);
			}
		}
	}
}

#if !UE3_RETAIL_TD
void UParticleSystemComponent::SetStopSpawning(INT InEmitterIndex,UBOOL bInStopSpawning)
{
	if ((InEmitterIndex >= 0) && (InEmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmtterInst = EmitterInstances(InEmitterIndex);
		if (EmtterInst != NULL)
		{
			EmtterInst->SetHaltSpawning(bInStopSpawning);
		}
	}
	else if (InEmitterIndex == -1)
	{
		for (INT InstIdx = 0; InstIdx < EmitterInstances.Num(); InstIdx++)
		{
			FParticleEmitterInstance* EmtterInst = EmitterInstances(InstIdx);
			if (EmtterInst != NULL)
			{
				EmtterInst->SetHaltSpawning(bInStopSpawning);
			}
		}
	}
}

#endif
void UParticleSystemComponent::UpdateInstances()
{
	SCOPE_CYCLE_COUNTER(STAT_ParticleUpdateInstancesTime);

	// Editing an emitter notifies every referencing component, including those
	// stored in an asset. Attach initializes those instances when a scene owns them.
	if (!IsAttached())
	{
		return;
	}

	ResetParticles();

	InitializeSystem();
	if (bAutoActivate)
	{
		ActivateSystem();
	}

	if (Template && Template->bUseFixedRelativeBoundingBox)
	{
		ConditionalUpdateTransform();
	}
}

UBOOL UParticleSystemComponent::HasCompleted()
{
	UBOOL bHasCompleted = TRUE;

#if !UE3_RETAIL_TD
	// If we're currently capturing or replaying captured frames, then we'll stay active for that
	if( ReplayState != PRS_Disabled )
	{
		// While capturing, we want to stay active so that we'll just record empty frame data for
		// completed particle systems.  While replaying, we never want our particles/meshes removed from
		// the scene, so we'll force the system to stay alive!
		return FALSE;
	}
#endif

	for (INT i=0; i<EmitterInstances.Num(); i++)
	{
		FParticleEmitterInstance* Instance = EmitterInstances(i);

		if (Instance && Instance->CurrentLODLevel)
		{
			if (Instance->CurrentLODLevel->bEnabled)
			{
				if (Instance->CurrentLODLevel->RequiredModule->EmitterLoops > 0)
				{
					if (bWasDeactivated && bSuppressSpawning)
					{
						if (Instance->ActiveParticles != 0)
						{
							bHasCompleted = FALSE;
						}
					}
					else
					{
						if (Instance->HasCompleted())
						{
							if (Instance->bKillOnCompleted)
							{
								Instance->RemovedFromScene();
#if STATS
								Instance->PreDestructorCall();
#endif
								delete Instance;
								EmitterInstances(i) = NULL;
							}
						}
						else
						{
							bHasCompleted = FALSE;
						}
					}
				}
				else
				{
					if (bWasDeactivated)
					{
						if (Instance->ActiveParticles != 0)
						{
							bHasCompleted = FALSE;
						}
					}
					else
					{
						bHasCompleted = FALSE;
					}
				}
			}
			else
			{
				// In the disabled LOD set, we don't want to disable infinite loops...
				if (Instance->CurrentLODLevel->RequiredModule->EmitterLoops == 0)
				{
					if (bWasDeactivated == FALSE)
					{
						bHasCompleted = FALSE;
					}
				}
			}
		}
	}
	
	return bHasCompleted;
}

void UParticleSystemComponent::InitializeSystem()
{
	SCOPE_CYCLE_COUNTER(STAT_ParticleInitializeTime);

	// System settings may have been lowered. Support late deactivation.
	const UBOOL bDetailModeAllowsRendering	= DetailMode <= GSystemSettings.DetailMode;

	if( GIsAllowingParticles && bDetailModeAllowsRendering )
	{
		if (IsTemplate() == TRUE)
		{
			return;
		}

#if !UE3_RETAIL_TD
		if( Template != NULL )
		{
			EmitterDelay = Template->Delay;

			if( Template->bUseDelayRange )
			{
				const FLOAT	Rand = appFrand();
				EmitterDelay	 = Template->DelayLow + ((Template->Delay - Template->DelayLow) * Rand);
			}
		}

#endif
		// Allocate the emitter instances and particle data
		InitParticles();
		if (IsAttached())
		{
			AccumTickTime = 0.0;
			if ((bIsActive == FALSE) && (bAutoActivate == TRUE) && (bWasDeactivated == FALSE))
			{
				SetActive(TRUE);
			}
		}
	}
}

#if USE_GAMEPLAY_PROFILER
/** 
 * This function actually does the work for the GetProfilerAssetObject and is virtual.  
 * It should only be called from GetProfilerAssetObject as GetProfilerAssetObject is safe to call on NULL object pointers
 **/
UObject* UParticleSystemComponent::GetProfilerAssetObjectInternal() const
{
	return Template;
}
#endif

/**
 * This will return detail info about this specific object. (e.g. AudioComponent will return the name of the cue,
 * ParticleSystemComponent will return the name of the ParticleSystem)  The idea here is that in many places
 * you have a component of interest but what you really want is some characteristic that you can use to track
 * down where it came from.  
 *
 */
FString UParticleSystemComponent::GetDetailedInfoInternal() const
{
	FString Result;  

	if( Template != NULL )
	{
		Result = Template->GetPathName( NULL );
	}
	else
	{
		Result = TEXT("No_ParticleSystem");
	}

	return Result;  
}



/**
 *	Cache the view-relevance for each emitter at each LOD level.
 *
 *	@param	NewTemplate		The UParticleSystem* to use as the template.
 *							If NULL, use the currently set template.
 */
void UParticleSystemComponent::CacheViewRelevanceFlags(class UParticleSystem* NewTemplate)
{
	if (NewTemplate && (NewTemplate != Template))
	{
		bIsViewRelevanceDirty = TRUE;
		CachedViewRelevanceFlags.Empty();
	}

	if (bIsViewRelevanceDirty)
	{
		UParticleSystem* TemplateToCache = Template;
		if (NewTemplate)
		{
			TemplateToCache = NewTemplate;
		}

		if (TemplateToCache)
		{
			for (INT EmitterIndex = 0; EmitterIndex < TemplateToCache->Emitters.Num(); EmitterIndex++)
			{
				UParticleSpriteEmitter* Emitter = Cast<UParticleSpriteEmitter>(TemplateToCache->Emitters(EmitterIndex));
				if (Emitter == NULL)
				{
					// Handle possible empty slots in the emitter array.
					continue;
				}
				FParticleEmitterInstance* EmitterInst = NULL;
				if (EmitterIndex < EmitterInstances.Num())
				{
					EmitterInst = EmitterInstances(EmitterIndex);
				}

				FParticleMeshEmitterInstance* MeshEmitInst = CastEmitterInstance<FParticleMeshEmitterInstance>(EmitterInst);

				for (INT LODIndex = 0; LODIndex < Emitter->LODLevels.Num(); LODIndex++)
				{
					UParticleLODLevel* LODLevel = Emitter->LODLevels(LODIndex);

					// Prime the array
					// This code assumes that the particle system emitters all have the same number of LODLevels. 
					if (LODIndex >= CachedViewRelevanceFlags.Num())
					{
						CachedViewRelevanceFlags.AddZeroed(1);
					}
					FMaterialViewRelevance& LODViewRel = CachedViewRelevanceFlags(LODIndex);
					check(LODLevel->RequiredModule);

					FMaterialViewRelevance LocalMaterialViewRelevance;
					if (LODLevel->bEnabled == TRUE)
					{
						UMaterialInterface* MaterialInst = NULL;
						check(Emitter->LODLevels.Num() >= 1);
						UParticleLODLevel* ZeroLODLevel = Emitter->LODLevels(0);
						if (ZeroLODLevel && ZeroLODLevel->TypeDataModule)
						{
							UParticleModuleTypeDataMesh* MeshTD = Cast<UParticleModuleTypeDataMesh>(ZeroLODLevel->TypeDataModule);
							if (MeshTD && MeshTD->Mesh)
							{
								const FStaticMeshRenderData& LODModel = MeshTD->Mesh->LODModels(0);
								// Gather the materials applied to the LOD.
								for (INT ElementIndex = 0; ElementIndex < LODModel.Elements.Num(); ElementIndex++)
								{
									if (MeshEmitInst)
									{
										if (ElementIndex < MeshEmitInst->CurrentMaterials.Num())
										{
											MaterialInst = MeshEmitInst->CurrentMaterials(ElementIndex);
										}

										// See if there is a mesh material module.
										if (MaterialInst == NULL)
										{
											for (INT ModuleIndex = 0; ModuleIndex < LODLevel->Modules.Num(); ModuleIndex++)
											{
												UParticleModuleMeshMaterial* MeshMatModule = Cast<UParticleModuleMeshMaterial>(LODLevel->Modules(ModuleIndex));
												if (MeshMatModule && MeshMatModule->bEnabled)
												{
													if (ElementIndex < MeshMatModule->MeshMaterials.Num())
													{
														MaterialInst = MeshMatModule->MeshMaterials(ElementIndex);
														break;
													}
												}
											}
										}

										if (MaterialInst == NULL)
										{
											// Are we overriding the material w/ the sprite one?
											if (MeshTD->bOverrideMaterial == TRUE)
											{
												MaterialInst = LODLevel->RequiredModule->Material;
											}
										}

										if (MaterialInst == NULL)
										{
											if ((MeshEmitInst->MeshComponentIndex > -1) && (MeshEmitInst->MeshComponentIndex < SMComponents.Num()))
											{
												UStaticMeshComponent* MeshComponent = SMComponents(MeshEmitInst->MeshComponentIndex);
												if (MeshComponent)
												{
													// The emitter instance Materials array will be filled in with entries from the 
													// MeshMaterial module, if present.
													if (MeshComponent->Materials.Num() > ElementIndex)
													{
														MaterialInst = MeshComponent->Materials(ElementIndex);
													}
												}
											}
										}

										if (MaterialInst == NULL)
										{
											// Is the emitter instance CurrentMaterial set to one?
											MaterialInst = MeshEmitInst->CurrentMaterial;
										}
									}

									if (MaterialInst == NULL)
									{
										// Grab the material assigned to the static mesh itself
										if (ElementIndex < MeshTD->Mesh->LODModels(0).Elements.Num())
										{
											FStaticMeshElement&	Element = MeshTD->Mesh->LODModels(0).Elements(ElementIndex);
											if (Element.Material)
											{
												MaterialInst = Element.Material;
											}
										}
									}

									// Use the default material...
									if (MaterialInst == NULL)
									{
										MaterialInst = GEngine->DefaultMaterial;
									}

									// Let the last one fall through...
									if ((MaterialInst) &&
										(ElementIndex < (LODModel.Elements.Num() - 1)))
									{
										LODViewRel |= MaterialInst->GetViewRelevance();
									}
								}
							}
						}

						// These will catch the sprite cases...
						if (MaterialInst == NULL)
						{
							if (EmitterInst)
							{
								MaterialInst = EmitterInst->CurrentMaterial;
							}
						}
						if (MaterialInst == NULL)
						{
							MaterialInst = LODLevel->RequiredModule->Material;
						}
						// Use the default material...
						if (MaterialInst == NULL)
						{
							MaterialInst = GEngine->DefaultMaterial;
						}

						// Or in the view relevance
						if(MaterialInst)
						{
							LODViewRel |= MaterialInst->GetViewRelevance();
						}
					}

					// Don't allow the emitter to render distortion if set by system settings
					if (GSystemSettings.bAllowParticleDistortionDropping
						&& GWorld
						// And WorldInfo is indicating that high detail should be dropped
						&& GWorld->GetWorldInfo()->bDropDetail)
					{
						LODViewRel.bDistortion = FALSE;
					}
				}
			}
		}
		bIsViewRelevanceDirty = FALSE;
#if !UE3_RETAIL_TD
		bRecacheViewRelevance = TRUE;
#endif
	}
}

/**
 * SetKillOnDeactivate is used to set the KillOnDeactivate flag. If true, when
 * the particle system is deactivated, it will immediately kill the emitter
 * instance. If false, the emitter instance live particles will complete their
 * lifetime.
 *
 * Set this to true for cached ParticleSystems
 *
 *	@param	EmitterIndex		The index of the emitter to set it on
 *	@param	bKill				value to set KillOnDeactivate to
 */
void UParticleSystemComponent::SetKillOnDeactivate(INT EmitterIndex,UBOOL bKill)
{
	if (EmitterInstances.Num() == 0)
	{
		return;
	}

	if ((EmitterIndex >= 0) && EmitterIndex < EmitterInstances.Num())
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			EmitterInst->SetKillOnDeactivate(bKill);
		}
	}
}

/**
 * SetKillOnDeactivate is used to set the KillOnCompleted( flag. If true, when
 * the particle system is completed, it will immediately kill the emitter
 * instance.
 *
 * Set this to true for cached ParticleSystems
 *
 *	@param	EmitterIndex		The index of the emitter to set it on
 *	@param	bKill				The value to set it to
 **/
void UParticleSystemComponent::SetKillOnCompleted(INT EmitterIndex,UBOOL bKill)
{
	if ((EmitterIndex >= 0) && (EmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			EmitterInst->SetKillOnCompleted(bKill);
		}
	}
}

/**
 * Rewind emitter instances.
 **/
void UParticleSystemComponent::RewindEmitterInstance(INT EmitterIndex)
{
	if ((EmitterIndex >= 0) && (EmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			EmitterInst->Rewind();
		}
	}
}

void UParticleSystemComponent::RewindEmitterInstances()
{
	for (INT EmitterIndex = 0; EmitterIndex < EmitterInstances.Num(); EmitterIndex++)
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			EmitterInst->Rewind();
		}
	}
}

/**
 *	Set the beam type
 *
 *	@param	EmitterIndex		The index of the emitter to set it on
 *	@param	NewMethod			The new method/type of beam to generate
 */
void UParticleSystemComponent::SetBeamType(INT EmitterIndex,INT NewMethod)
{
	if ((EmitterIndex >= 0) && (EmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			FParticleBeam2EmitterInstance* BeamInst = CastEmitterInstance<FParticleBeam2EmitterInstance>(EmitterInst);
			if (BeamInst)
			{
				BeamInst->SetBeamType(NewMethod);
			}
		}
	}
}

/**
 *	Set the beam tessellation factor
 *
 *	@param	EmitterIndex		The index of the emitter to set it on
 *	@param	NewFactor			The value to set it to
 */
void UParticleSystemComponent::SetBeamTessellationFactor(INT EmitterIndex,FLOAT NewFactor)
{
	if ((EmitterIndex >= 0) && (EmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			FParticleBeam2EmitterInstance* BeamInst = CastEmitterInstance<FParticleBeam2EmitterInstance>(EmitterInst);
			if (BeamInst)
			{
				BeamInst->SetTessellationFactor(NewFactor);
			}
		}
	}
}

/**
 *	Set the beam end point
 *
 *	@param	EmitterIndex		The index of the emitter to set it on
 *	@param	NewEndPoint			The value to set it to
 */
void UParticleSystemComponent::SetBeamEndPoint(INT EmitterIndex,FVector NewEndPoint)
{
	if ((EmitterIndex >= 0) && (EmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			FParticleBeam2EmitterInstance* BeamInst = CastEmitterInstance<FParticleBeam2EmitterInstance>(EmitterInst);
			if (BeamInst)
			{
				BeamInst->SetEndPoint(NewEndPoint);
			}
		}
	}
}

/**
 *	Set the beam distance
 *
 *	@param	EmitterIndex		The index of the emitter to set it on
 *	@param	Distance			The value to set it to
 */
void UParticleSystemComponent::SetBeamDistance(INT EmitterIndex,FLOAT Distance)
{
	if ((EmitterIndex >= 0) && (EmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			FParticleBeam2EmitterInstance* BeamInst = CastEmitterInstance<FParticleBeam2EmitterInstance>(EmitterInst);
			if (BeamInst)
			{
				BeamInst->SetDistance(Distance);
			}
		}
	}
}

/**
 *	Set the beam source point
 *
 *	@param	EmitterIndex		The index of the emitter to set it on
 *	@param	NewSourcePoint		The value to set it to
 *	@param	SourceIndex			Which beam within the emitter to set it on
 */
void UParticleSystemComponent::SetBeamSourcePoint(INT EmitterIndex,FVector NewSourcePoint,INT SourceIndex)
{
	if ((EmitterIndex >= 0) && (EmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			FParticleBeam2EmitterInstance* BeamInst = CastEmitterInstance<FParticleBeam2EmitterInstance>(EmitterInst);
			if (BeamInst)
			{
				BeamInst->SetSourcePoint(NewSourcePoint, SourceIndex);
			}
		}
	}
}

/**
 *	Set the beam source tangent
 *
 *	@param	EmitterIndex		The index of the emitter to set it on
 *	@param	NewTangentPoint		The value to set it to
 *	@param	SourceIndex			Which beam within the emitter to set it on
 */
void UParticleSystemComponent::SetBeamSourceTangent(INT EmitterIndex,FVector NewTangentPoint,INT SourceIndex)
{
	if ((EmitterIndex >= 0) && (EmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			FParticleBeam2EmitterInstance* BeamInst = CastEmitterInstance<FParticleBeam2EmitterInstance>(EmitterInst);
			if (BeamInst)
			{
				BeamInst->SetSourceTangent(NewTangentPoint, SourceIndex);
			}
		}
	}
}

/**
 *	Set the beam source strength
 *
 *	@param	EmitterIndex		The index of the emitter to set it on
 *	@param	NewSourceStrength	The value to set it to
 *	@param	SourceIndex			Which beam within the emitter to set it on
 */
void UParticleSystemComponent::SetBeamSourceStrength(INT EmitterIndex,FLOAT NewSourceStrength,INT SourceIndex)
{
	if ((EmitterIndex >= 0) && (EmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			FParticleBeam2EmitterInstance* BeamInst = CastEmitterInstance<FParticleBeam2EmitterInstance>(EmitterInst);
			if (BeamInst)
			{
				BeamInst->SetSourceStrength(NewSourceStrength, SourceIndex);
			}
		}
	}
}

/**
 *	Set the beam target point
 *
 *	@param	EmitterIndex		The index of the emitter to set it on
 *	@param	NewTargetPoint		The value to set it to
 *	@param	TargetIndex			Which beam within the emitter to set it on
 */
void UParticleSystemComponent::SetBeamTargetPoint(INT EmitterIndex,FVector NewTargetPoint,INT TargetIndex)
{
	if ((EmitterIndex >= 0) && (EmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			FParticleBeam2EmitterInstance* BeamInst = CastEmitterInstance<FParticleBeam2EmitterInstance>(EmitterInst);
			if (BeamInst)
			{
				BeamInst->SetTargetPoint(NewTargetPoint, TargetIndex);
			}
		}
	}
}

/**
 *	Set the beam target tangent
 *
 *	@param	EmitterIndex		The index of the emitter to set it on
 *	@param	NewTangentPoint		The value to set it to
 *	@param	TargetIndex			Which beam within the emitter to set it on
 */
void UParticleSystemComponent::SetBeamTargetTangent(INT EmitterIndex,FVector NewTangentPoint,INT TargetIndex)
{
	if ((EmitterIndex >= 0) && (EmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			FParticleBeam2EmitterInstance* BeamInst = CastEmitterInstance<FParticleBeam2EmitterInstance>(EmitterInst);
			if (BeamInst)
			{
				BeamInst->SetTargetTangent(NewTangentPoint, TargetIndex);
			}
		}
	}
}

/**
 *	Set the beam target strength
 *
 *	@param	EmitterIndex		The index of the emitter to set it on
 *	@param	NewTargetStrength	The value to set it to
 *	@param	TargetIndex			Which beam within the emitter to set it on
 */
void UParticleSystemComponent::SetBeamTargetStrength(INT EmitterIndex,FLOAT NewTargetStrength,INT TargetIndex)
{
	if ((EmitterIndex >= 0) && (EmitterIndex < EmitterInstances.Num()))
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIndex);
		if (EmitterInst)
		{
			FParticleBeam2EmitterInstance* BeamInst = CastEmitterInstance<FParticleBeam2EmitterInstance>(EmitterInst);
			if (BeamInst)
			{
				BeamInst->SetTargetStrength(NewTargetStrength, TargetIndex);
			}
		}
	}
}

/**
 * This will determine which LOD to use based off the specific ParticleSystem passed in
 * and the distance to where that PS is being displayed.
 *
 * NOTE:  This is distance based LOD not perf based.  Perf and distance are orthogonal concepts.
 **/
INT UParticleSystemComponent::DetermineLODLevelForLocation(const FVector& EffectLocation)
{
	// No particle system, ignore
	if (Template == NULL)
	{
		return 0;
	}

	// Don't change the LOD
	if (LODMethod == PARTICLESYSTEMLODMETHOD_DirectSet)
	{
		return LODLevel;
	}

	// Don't bother if we only have 1 LOD level...
	if (Template->LODDistances.Num() <= 1)
	{
		return 0;
	}

	INT Retval = 0;
	
	// Run this for all local player controllers.
	// If several are found (split screen?). Take the closest for highest LOD.
	AWorldInfo* Info = GWorld->GetWorldInfo();
	if ((Info != NULL) && (Info->ControllerList != NULL))
	{
		FLOAT DistanceToEffect = 0.0f;
		//@todo. This will now put everything in LODLevel 0 (high detail) by default
		// Need to investigate possibly using player starts if there are no controllers present.
		FLOAT LODDistance = Info->ControllerList ? WORLD_MAX : 0.0f;
		for (AController* Controller = Info->ControllerList; Controller != NULL; Controller = Controller->NextController)
		{
			APlayerController* PlayerController = Cast<APlayerController>(Controller);
			if (PlayerController && PlayerController->IsLocalPlayerController())
			{
				FVector POVLoc;
				AActor* TheViewTarget;

				if (PlayerController->PlayerCamera != NULL)
				{
#if UE3_RETAIL_TD
					POVLoc = PlayerController->PlayerCamera->CameraCache.POV.Location;
#else
					POVLoc = PlayerController->PlayerCamera->LastFrameCameraCache.POV.Location;
#endif
				}
				else
				{
					TheViewTarget = PlayerController->GetViewTarget();
					if (TheViewTarget != NULL)
					{
						POVLoc = TheViewTarget->Location;
					}
					else
					{
						POVLoc = PlayerController->Location;
					}
				}

				DistanceToEffect = FVector(POVLoc - EffectLocation).Size();

				// Take closest
				if ((LODDistance == 0.f) || (DistanceToEffect < LODDistance))
				{
					LODDistance = DistanceToEffect;
				}
			}
		}

		// Find appropriate LOD based on distance
		Retval = Template->LODDistances.Num() - 1;
		for (INT LODIdx = 1; LODIdx < Template->LODDistances.Num(); LODIdx++)
		{
			if (LODDistance < Template->LODDistances(LODIdx))
			{
				Retval = LODIdx - 1;
				break;
			}
		}
	}

	return Retval;
}

/** 
 *	Get the longest possible lifespan for this particle system.
 *	
 *	@return	FLOAT				The longest lifespan this PSys could have; 0.0f if infinite.
 */
FLOAT UParticleSystemComponent::GetMaxLifespan()
{
	if (Template != NULL)
	{
#if UE3_RETAIL_TD
		return Template->GetMaxLifespan(0.0f);
#else
		return Template->GetMaxLifespan(EmitterDelay);
#endif
	}
	return 0.0f;
}

UBOOL UParticleSystemComponent::SystemHasCompleted()
{
	return HasCompleted();
}

/** Set the LOD level of the particle system									*/
void UParticleSystemComponent::SetLODLevel(INT InLODLevel)
{
	if (Template == NULL)
	{
		return;
	}

	if (Template->LODDistances.Num() == 0)
	{
		return;
	}

	INT NewLODLevel = Clamp(InLODLevel + GSystemSettings.ParticleLODBias,0,Template->GetLODLevelCount()-1);
	if (LODLevel != NewLODLevel)
	{
#if UE3_RETAIL_TD
		LODLevel = NewLODLevel;
		bIsViewRelevanceDirty = TRUE;

#else
		bRecacheViewRelevance = TRUE;

		const UBOOL bHasMotionBlur = LODLevelHasMotionBlurVelocityMeshes(LODLevel);
		const UBOOL bNewHasMotionBlur = LODLevelHasMotionBlurVelocityMeshes(NewLODLevel);

		const INT OldLODLevel = LODLevel;
		LODLevel = NewLODLevel;

		if (Owner
			&& Template != NULL 
			&& Template->LODSettings.Num() > 0
			&& OldLODLevel < Template->LODSettings.Num() 
			&& NewLODLevel < Template->LODSettings.Num()
			&& ((Template->LODSettings(OldLODLevel).bLit != Template->LODSettings(NewLODLevel).bLit) ||
				(bHasMotionBlur != bNewHasMotionBlur))
		   )
		{
			// Force a reattach if the new LOD's lighting is different from the previous LOD's
			// This will update the DLE already being used or setup a new DLE for use
			BeginDeferredReattach();
		}

#endif
		for (INT i=0; i<EmitterInstances.Num(); i++)
		{
			FParticleEmitterInstance* Instance = EmitterInstances(i);
			if (Instance)
			{
				Instance->SetCurrentLODIndex(LODLevel, TRUE);
			}
		}
	}
}

/** Set the editor LOD level of the particle system								*/
void UParticleSystemComponent::SetEditorLODLevel(INT InLODLevel)
{
	if (InLODLevel < 0)
	{
		InLODLevel	= 0;
	}

#if WITH_EDITORONLY_DATA
	EditorLODLevel	= InLODLevel;
#endif // WITH_EDITORONLY_DATA
}

/** Get the LOD level of the particle system									*/
INT UParticleSystemComponent::GetLODLevel()
{
	return LODLevel;
}

/** Get the editor LOD level of the particle system								*/
INT UParticleSystemComponent::GetEditorLODLevel()
{
#if WITH_EDITORONLY_DATA
	return EditorLODLevel;
#else
	return 0;
#endif // WITH_EDITORONLY_DATA
}

/**
 *	Determine the appropriate LOD level to utilize
 */
INT UParticleSystemComponent::DetermineLODLevel(const FSceneView* View)
{
	INT	LODIndex = -1;


	BYTE CheckLODMethod = PARTICLESYSTEMLODMETHOD_DirectSet;
	if (bOverrideLODMethod)
	{
		CheckLODMethod = LODMethod;
	}
	else
	{
		if (Template)
		{
			CheckLODMethod = Template->LODMethod;
		}
	}

	if (CheckLODMethod == PARTICLESYSTEMLODMETHOD_Automatic)
	{
		// Default to the highest LOD level
		LODIndex = 0;

		FVector	CameraPosition	= View->ViewOrigin;
		FVector	CompPosition	= LocalToWorld.GetOrigin();
		FVector	DistDiff		= CompPosition - CameraPosition;
		FLOAT	Distance		= DistDiff.Size();
		//debugf(TEXT("Perform LOD Determination Check - Dist = %8.5f, PSys %s"), Distance, *GetFullName());

		for (INT LODDistIndex = 1; LODDistIndex < Template->LODDistances.Num(); LODDistIndex++)
		{
			if (Template->LODDistances(LODDistIndex) > Distance)
			{
				break;
			}
			LODIndex = LODDistIndex;
		}
	}

	return LODIndex;
}

/** 
 *	Set a named float instance parameter on this ParticleSystemComponent. 
 *	Updates the parameter if it already exists, or creates a new entry if not. 
 */
void UParticleSystemComponent::SetFloatParameter(FName Name, FLOAT Param)
{
	if(Name == NAME_None)
	{
		return;
	}

	// First see if an entry for this name already exists
	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		FParticleSysParam& P = InstanceParameters(i);
		if (P.Name == Name && P.ParamType == PSPT_Scalar)
		{
			P.Scalar = Param;
			return;
		}
	}

	// We didn't find one, so create a new one.
	INT NewParamIndex = InstanceParameters.AddZeroed();
	InstanceParameters(NewParamIndex).Name = Name;
	InstanceParameters(NewParamIndex).ParamType = PSPT_Scalar;
	InstanceParameters(NewParamIndex).Scalar = Param;
}

#if !UE3_RETAIL_TD
/** 
 *	Set a named random float instance parameter on this ParticleSystemComponent. 
 *	Updates the parameter if it already exists, or creates a new entry if not. 
 */
void UParticleSystemComponent::SetFloatRandParameter(FName ParameterName,FLOAT Param,FLOAT ParamLow)
{
	if (ParameterName == NAME_None)
	{
		return;
	}

	// First see if an entry for this name already exists
	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		FParticleSysParam& P = InstanceParameters(i);
		if (P.Name == ParameterName && P.ParamType == PSPT_ScalarRand)
		{
			P.Scalar = Param;
			P.Scalar_Low = ParamLow;
			return;
		}
	}

	// We didn't find one, so create a new one.
	INT NewParamIndex = InstanceParameters.AddZeroed();
	InstanceParameters(NewParamIndex).Name = ParameterName;
	InstanceParameters(NewParamIndex).ParamType = PSPT_ScalarRand;
	InstanceParameters(NewParamIndex).Scalar = Param;
	InstanceParameters(NewParamIndex).Scalar_Low = ParamLow;
}
#endif

/** 
 *	Set a named vector instance parameter on this ParticleSystemComponent. 
 *	Updates the parameter if it already exists, or creates a new entry if not. 
 */
void UParticleSystemComponent::SetVectorParameter(FName Name, FVector Param)
{
	if (Name == NAME_None)
	{
		return;
	}

	// First see if an entry for this name already exists
	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		FParticleSysParam& P = InstanceParameters(i);
		if (P.Name == Name && P.ParamType == PSPT_Vector)
		{
			P.Vector = Param;
			return;
		}
	}

	// We didn't find one, so create a new one.
	INT NewParamIndex = InstanceParameters.AddZeroed();
	InstanceParameters(NewParamIndex).Name = Name;
	InstanceParameters(NewParamIndex).ParamType = PSPT_Vector;
	InstanceParameters(NewParamIndex).Vector = Param;
}

#if !UE3_RETAIL_TD
/** 
 *	Set a named random vector instance parameter on this ParticleSystemComponent. 
 *	Updates the parameter if it already exists, or creates a new entry if not. 
 */
void UParticleSystemComponent::SetVectorRandParameter(FName ParameterName,const FVector& Param,const FVector& ParamLow)
{
	if (ParameterName == NAME_None)
	{
		return;
	}

	// First see if an entry for this name already exists
	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		FParticleSysParam& P = InstanceParameters(i);
		if (P.Name == ParameterName && P.ParamType == PSPT_VectorRand)
		{
			P.Vector = Param;
			P.Vector_Low = ParamLow;
			return;
		}
	}

	// We didn't find one, so create a new one.
	INT NewParamIndex = InstanceParameters.AddZeroed();
	InstanceParameters(NewParamIndex).Name = ParameterName;
	InstanceParameters(NewParamIndex).ParamType = PSPT_VectorRand;
	InstanceParameters(NewParamIndex).Vector = Param;
	InstanceParameters(NewParamIndex).Vector_Low = ParamLow;
}
#endif

/** 
 *	Set a named color instance parameter on this ParticleSystemComponent. 
 *	Updates the parameter if it already exists, or creates a new entry if not. 
 */
void UParticleSystemComponent::SetColorParameter(FName Name, FColor Param)
{
	if(Name == NAME_None)
	{
		return;
	}

	// First see if an entry for this name already exists
	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		FParticleSysParam& P = InstanceParameters(i);
		if (P.Name == Name && P.ParamType == PSPT_Color)
		{
			P.Color = Param;
			return;
		}
	}

	// We didn't find one, so create a new one.
	INT NewParamIndex = InstanceParameters.AddZeroed();
	InstanceParameters(NewParamIndex).Name = Name;
	InstanceParameters(NewParamIndex).ParamType = PSPT_Color;
	InstanceParameters(NewParamIndex).Color = Param;
}

/** 
 *	Set a named actor instance parameter on this ParticleSystemComponent. 
 *	Updates the parameter if it already exists, or creates a new entry if not. 
 */
void UParticleSystemComponent::SetActorParameter(FName Name, AActor* Param)
{
	if(Name == NAME_None)
	{
		return;
	}

	// First see if an entry for this name already exists
	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		FParticleSysParam& P = InstanceParameters(i);
		if (P.Name == Name && P.ParamType == PSPT_Actor)
		{
			P.Actor = Param;
			return;
		}
	}

	// We didn't find one, so create a new one.
	INT NewParamIndex = InstanceParameters.AddZeroed();
	InstanceParameters(NewParamIndex).Name = Name;
	InstanceParameters(NewParamIndex).ParamType = PSPT_Actor;
	InstanceParameters(NewParamIndex).Actor = Param;
}

/** 
 *	Set a named material instance parameter on this ParticleSystemComponent. 
 *	Updates the parameter if it already exists, or creates a new entry if not. 
 */
void UParticleSystemComponent::SetMaterialParameter(FName Name, UMaterialInterface* Param)
{
	if(Name == NAME_None)
	{
		return;
	}

	// First see if an entry for this name already exists
	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		FParticleSysParam& P = InstanceParameters(i);
		if (P.Name == Name && P.ParamType == PSPT_Material)
		{
			bIsViewRelevanceDirty = (P.Material != Param) ? TRUE : FALSE;
			P.Material = Param;
			return;
		}
	}

	// We didn't find one, so create a new one.
	INT NewParamIndex = InstanceParameters.AddZeroed();
	InstanceParameters(NewParamIndex).Name = Name;
	InstanceParameters(NewParamIndex).ParamType = PSPT_Material;
	bIsViewRelevanceDirty = (InstanceParameters(NewParamIndex).Material != Param) ? TRUE : FALSE;
	InstanceParameters(NewParamIndex).Material = Param;
}

/**
 *	Retrieve the Float parameter value for the given name.
 *
 *	@param	InName		Name of the parameter
 *	@param	OutFloat	The value of the parameter found
 *
 *	@return	TRUE		Parameter was found - OutFloat is valid
 *			FALSE		Parameter was not found - OutFloat is invalid
 */
UBOOL UParticleSystemComponent::GetFloatParameter(const FName InName,FLOAT& OutFloat)
{
	// Always fail if we pass in no name.
	if(InName == NAME_None)
	{
		return FALSE;
	}

	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		FParticleSysParam& Param = InstanceParameters(i);
		if (Param.Name == InName)
		{
			if (Param.ParamType == PSPT_Scalar)
			{
				OutFloat = Param.Scalar;
				return TRUE;
			}
#if !UE3_RETAIL_TD
			else if (Param.ParamType == PSPT_ScalarRand)
			{
				OutFloat = Param.Scalar + (Param.Scalar_Low - Param.Scalar) * appSRand();
				return TRUE;
			}
#endif
		}
	}

	return FALSE;
}

/**
 *	Retrieve the Vector parameter value for the given name.
 *
 *	@param	InName		Name of the parameter
 *	@param	OutVector	The value of the parameter found
 *
 *	@return	TRUE		Parameter was found - OutVector is valid
 *			FALSE		Parameter was not found - OutVector is invalid
 */
UBOOL UParticleSystemComponent::GetVectorParameter(const FName InName,FVector& OutVector)
{
	// Always fail if we pass in no name.
	if(InName == NAME_None)
	{
		return FALSE;
	}

	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		FParticleSysParam& Param = InstanceParameters(i);
		if (Param.Name == InName)
		{
			if (Param.ParamType == PSPT_Vector)
			{
				OutVector = Param.Vector;
				return TRUE;
			}
#if !UE3_RETAIL_TD
			else if (Param.ParamType == PSPT_VectorRand)
			{
				FVector RandValue(appSRand(), appSRand(), appSRand());
				OutVector = Param.Vector + (Param.Vector_Low - Param.Vector) * RandValue;
				return TRUE;
			}
#endif
		}
	}

	return FALSE;
}

/**
 *	Retrieve the Color parameter value for the given name.
 *
 *	@param	InName		Name of the parameter
 *	@param	OutColor	The value of the parameter found
 *
 *	@return	TRUE		Parameter was found - OutColor is valid
 *			FALSE		Parameter was not found - OutColor is invalid
 */
UBOOL UParticleSystemComponent::GetColorParameter(const FName InName,FColor& OutColor)
{
	// Always fail if we pass in no name.
	if(InName == NAME_None)
	{
		return FALSE;
	}

	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		FParticleSysParam& Param = InstanceParameters(i);
		if (Param.Name == InName && Param.ParamType == PSPT_Color)
		{
			OutColor = Param.Color;
			return TRUE;
		}
	}

	return FALSE;
}

/**
 *	Retrieve the Actor parameter value for the given name.
 *
 *	@param	InName		Name of the parameter
 *	@param	OutActor	The value of the parameter found
 *
 *	@return	TRUE		Parameter was found - OutActor is valid
 *			FALSE		Parameter was not found - OutActor is invalid
 */
UBOOL UParticleSystemComponent::GetActorParameter(const FName InName,class AActor*& OutActor)
{
	// Always fail if we pass in no name.
	if (InName == NAME_None)
	{
		return FALSE;
	}

	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		FParticleSysParam& Param = InstanceParameters(i);
		if (Param.Name == InName && Param.ParamType == PSPT_Actor)
		{
			OutActor = Param.Actor;
			return TRUE;
		}
	}

	return FALSE;
}

/**
 *	Retrieve the Material parameter value for the given name.
 *
 *	@param	InName		Name of the parameter
 *	@param	OutMaterial	The value of the parameter found
 *
 *	@return	TRUE		Parameter was found - OutMaterial is valid
 *			FALSE		Parameter was not found - OutMaterial is invalid
 */
UBOOL UParticleSystemComponent::GetMaterialParameter(const FName InName,class UMaterialInterface*& OutMaterial)
{
	// Always fail if we pass in no name.
	if (InName == NAME_None)
	{
		return FALSE;
	}

	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		FParticleSysParam& Param = InstanceParameters(i);
		if (Param.Name == InName && Param.ParamType == PSPT_Material)
		{
			OutMaterial = Param.Material;
			return TRUE;
		}
	}

	return FALSE;
}

/** clears the specified parameter, returning it to the default value set in the template
 * @param ParameterName name of parameter to remove
 * @param ParameterType type of parameter to remove; if omitted or PSPT_None is specified, all parameters with the given name are removed
 */
void UParticleSystemComponent::ClearParameter(FName ParameterName, BYTE ParameterType)
{
	for (INT i = 0; i < InstanceParameters.Num(); i++)
	{
		if (InstanceParameters(i).Name == ParameterName && (ParameterType == PSPT_None || InstanceParameters(i).ParamType == ParameterType))
		{
			InstanceParameters.Remove(i--);
		}
	}
}

/** 
 *	Auto-populate the instance parameters based on contained modules.
 */
void UParticleSystemComponent::AutoPopulateInstanceProperties()
{
	if (Template)
	{
		for (INT EmitterIndex = 0; EmitterIndex < Template->Emitters.Num(); EmitterIndex++)
		{
			UParticleEmitter* Emitter = Template->Emitters(EmitterIndex);
			Emitter->AutoPopulateInstanceProperties(this);
		}
	}
}

void UParticleSystemComponent::FlushSMComponentsArray()
{
	if (GWorld && GWorld->GetWorldInfo())
	{
		AEmitterPool* EmitterPool = GWorld->GetWorldInfo()->MyEmitterPool;
		if (EmitterPool)
		{
			EmitterPool->FreeStaticMeshComponents(this);
		}
	}
	SMComponents.Empty();
	SMMaterialInterfaces.Empty();
}

/** 
 * Retrieves the materials used in this component 
 * 
 * @param OutMaterials	The list of used materials.
 */
void UParticleSystemComponent::GetUsedMaterials( TArray<UMaterialInterface*>& OutMaterials ) const
{
	if( Template )
	{
		for( INT EmitterIdx = 0; EmitterIdx < Template->Emitters.Num(); ++EmitterIdx )
		{
			const UParticleEmitter* Emitter = Template->Emitters( EmitterIdx );
			for( INT LodLevel = 0; LodLevel < Emitter->LODLevels.Num(); ++LodLevel )
			{
				const UParticleLODLevel* LOD = Emitter->LODLevels( LodLevel );
				// Only process enabled emitters
				if( LOD->bEnabled )
				{
					// Assume no materials will be found on the modules.  If this remains true, the material off the required module will be taken
					UBOOL bMaterialsFound = FALSE;
					for( INT ModuleIdx = 0; ModuleIdx < LOD->Modules.Num(); ++ModuleIdx )
					{
						UParticleModule* Module = LOD->Modules( ModuleIdx );
						if( Module->bEnabled && // module is enabled 
							Module->IsA( UParticleModuleMaterialByParameter::StaticClass() ) ) // module is a material by parameter module
						{		
							// Module is a valid material by parameter.  Each material parameter should be taken
							const UParticleModuleMaterialByParameter* Module = Cast<UParticleModuleMaterialByParameter>( LOD->Modules( ModuleIdx ) );
							for (INT MaterialIdx= 0; MaterialIdx < Module->MaterialParameters.Num(); ++MaterialIdx )
							{
								UMaterialInterface* Material = NULL;
								const_cast< UParticleSystemComponent* >( this )->GetMaterialParameter( Module->MaterialParameters( MaterialIdx ), Material );
								if( Material )
								{
									bMaterialsFound = TRUE;
									OutMaterials.AddItem( Material );
								}
							}
						}
						else if( Module->bEnabled && // Module is enabled
								 Module->IsA( UParticleModuleMeshMaterial::StaticClass() ) && // Module is a mesh material module
								 LOD->TypeDataModule && // There is a type data module
								 LOD->TypeDataModule->bEnabled && // They type data module is enabled 
								 LOD->TypeDataModule->IsA( UParticleModuleTypeDataMesh::StaticClass() ) ) // The type data module is mesh type data
						{
							// Module is a valid TypeDataMesh module
							const UParticleModuleTypeDataMesh* TypeDataModule = Cast<UParticleModuleTypeDataMesh>( LOD->TypeDataModule );
							if( !TypeDataModule->bOverrideMaterial )
							{
								// If the material isnt being overriden by the required module, for each mesh section, find the corresponding entry in the mesh material module
								// If that entry does not exist, take the material directly off the mesh section
								const UParticleModuleMeshMaterial* MaterialModule = Cast<UParticleModuleMeshMaterial>( LOD->Modules( ModuleIdx ) );
								if( TypeDataModule->Mesh )
								{
									const FStaticMeshRenderData& MeshLODModel = TypeDataModule->Mesh->LODModels(0);

									for (INT ElementIdx = 0; ElementIdx < MeshLODModel.Elements.Num(); ++ElementIdx)
									{
										const FStaticMeshElement& MeshElement = MeshLODModel.Elements( ElementIdx );
										if( IsWithin<INT>( ElementIdx, 0, MaterialModule->MeshMaterials.Num() ) && MaterialModule->MeshMaterials(ElementIdx) != NULL )
										{
											bMaterialsFound = TRUE;
											OutMaterials.AddItem( MaterialModule->MeshMaterials( ElementIdx ) ) ;
										}
										else if( MeshElement.Material )
										{
											bMaterialsFound = TRUE;
											OutMaterials.AddItem( MeshElement.Material );
										}
									}
								}
							}
						}
					}
					if( bMaterialsFound == FALSE )
					{
						// If no material overrides were found in any of the lod modules, take the material off the required module
						OutMaterials.AddItem( LOD->RequiredModule->Material );
					}
				}
			}
		}
	}
}

/** 
 *	Record a spawning event. 
 *
 *	@param	InEventName			The name of the event that fired.
 *	@param	InEmitterTime		The emitter time when the event fired.
 *	@param	InLocation			The location of the particle when the event fired.
 *	@param	InVelocity			The velocity of the particle when the event fired.
 */
#if !UE3_RETAIL_TD
void UParticleSystemComponent::ReportEventSpawn(FName& InEventName, FLOAT InEmitterTime, 
	FVector& InLocation, FVector& InVelocity)
{
	FParticleEventSpawnData* SpawnData = new(SpawnEvents)FParticleEventSpawnData;
	SpawnData->Type = EPET_Spawn;
	SpawnData->EventName = InEventName;
	SpawnData->EmitterTime = InEmitterTime;
	SpawnData->Location = InLocation;
	SpawnData->Velocity = InVelocity;
}

/** 
 *	Record a death event.
 *
 *	@param	InEventName			The name of the event that fired.
 *	@param	InEmitterTime		The emitter time when the event fired.
 *	@param	InLocation			The location of the particle when the event fired.
 *	@param	InVelocity			The velocity of the particle when the event fired.
 *	@param	InParticleTime		The relative life of the particle when the event fired.
 */
void UParticleSystemComponent::ReportEventDeath(FName& InEventName, FLOAT InEmitterTime, 
	FVector& InLocation, FVector& InVelocity, FLOAT InParticleTime)
{
	FParticleEventDeathData* DeathData = new(DeathEvents)FParticleEventDeathData;
	DeathData->Type = EPET_Death;
	DeathData->EventName = InEventName;
	DeathData->EmitterTime = InEmitterTime;
	DeathData->Location = InLocation;
	DeathData->Velocity = InVelocity;
	DeathData->ParticleTime = InParticleTime;
}

/** 
 *	Record a collision event.
 *
 *	@param	InEventName		The name of the event that fired.
 *	@param	InEmitterTime	The emitter time when the event fired.
 *	@param	InLocation		The location of the particle when the event fired.
 *	@param	InDirection		The direction of the particle when the event fired.
 *	@param	InVelocity		The velocity of the particle when the event fired.
 *	@param	InParticleTime	The relative life of the particle when the event fired.
 *	@param	InNormal		Normal vector of the collision in coordinate system of the returner. Zero=none.
 *	@param	InTime			Time until hit, if line check.
 *	@param	InItem			Primitive data item which was hit, INDEX_NONE=none.
 *	@param	InBoneName		Name of bone we hit (for skeletal meshes).
 */
void UParticleSystemComponent::ReportEventCollision(FName& InEventName, FLOAT InEmitterTime, 
													FVector& InLocation, FVector& InDirection, FVector& InVelocity, FLOAT InParticleTime, 
													FVector& InNormal, FLOAT InTime, INT InItem, FName& InBoneName)
{
	FParticleEventCollideData* CollideData = new(CollisionEvents)FParticleEventCollideData;
	CollideData->Type = EPET_Collision;
	CollideData->EventName = InEventName;
	CollideData->EmitterTime = InEmitterTime;
	CollideData->Location = InLocation;
	CollideData->Direction = InDirection;
	CollideData->Velocity = InVelocity;
	CollideData->ParticleTime = InParticleTime;
	CollideData->Normal = InNormal;
	CollideData->Time = InTime;
	CollideData->Item = InItem;
	CollideData->BoneName = InBoneName;
}

/** 
 *	Record a world attractor collision event.
 *
 *	@param	InEventName		The name of the event that fired.
 *	@param	InEmitterTime	The emitter time when the event fired.
 *	@param	InLocation		The location of the particle when the event fired.
 *	@param	InDirection		The direction of the particle when the event fired.
 *	@param	InVelocity		The velocity of the particle when the event fired.
 *	@param	InParticleTime	The relative life of the particle when the event fired.
 *	@param	InNormal		Normal vector of the collision in coordinate system of the returner. Zero=none.
 *	@param	InTime			Time until hit, if line check.
 *	@param	InItem			Primitive data item which was hit, INDEX_NONE=none.
 *	@param	InBoneName		Name of bone we hit (for skeletal meshes).
 */
void UParticleSystemComponent::ReportEventAttractorCollision(FName& InEventName, FLOAT InEmitterTime, 
															 FVector& InLocation, FVector& InDirection, FVector& InVelocity, FLOAT InParticleTime, 
															 FVector& InNormal, FLOAT InTime, INT InItem, FName& InBoneName)
{
	FParticleEventAttractorCollideData* CollideData = new(AttractorCollisionEvents)FParticleEventAttractorCollideData;
	CollideData->Type = EPET_WorldAttractorCollision;
	CollideData->EventName = InEventName;
	CollideData->EmitterTime = InEmitterTime;
	CollideData->Location = InLocation;
	CollideData->Direction = InDirection;
	CollideData->Velocity = InVelocity;
	CollideData->ParticleTime = InParticleTime;
	CollideData->Normal = InNormal;
	CollideData->Time = InTime;
	CollideData->Item = InItem;
	CollideData->BoneName = InBoneName;
}

/** 
 *	Record a kismet event.
 *
 *	@param	InEventName				The name of the event that fired.
 *	@param	InEmitterTime			The emitter time when the event fired.
 *	@param	InLocation				The location of the particle when the event fired.
 *	@param	InVelocity				The velocity of the particle when the event fired.
 *	@param	bInUsePSysCompLocation	If TRUE, use the particle system component location as spawn location.
 *	@param	InNormal				Normal vector of the collision in coordinate system of the returner. Zero=none.
 */
void UParticleSystemComponent::ReportEventKismet(FName& InEventName, FLOAT InEmitterTime, FVector& InLocation, 
	FVector& InDirection, FVector& InVelocity, UBOOL bInUsePSysCompLocation, FVector& InNormal)
{
	FParticleEventKismetData* KismetData = new(KismetEvents)FParticleEventKismetData;
	KismetData->Type = EPET_Kismet;
	KismetData->EventName = InEventName;
	KismetData->EmitterTime = InEmitterTime;
	KismetData->Location = InLocation;
	KismetData->Direction = InDirection;
	KismetData->Velocity = InVelocity;
	KismetData->UsePSysCompLocation = bInUsePSysCompLocation;
	KismetData->Normal = InNormal;
}

#endif
void UParticleSystemComponent::KillParticlesForced()
{
	for (INT EmitterIndex=0;EmitterIndex<EmitterInstances.Num();EmitterIndex++)
	{
		if (EmitterInstances(EmitterIndex))
		{
			EmitterInstances(EmitterIndex)->KillParticlesForced();
		}
	}
}

/** 
*	Kill the particles in the specified emitter(s)
*
*	@param	InEmitterName		The name of the emitter to kill the particles in.
*/
void UParticleSystemComponent::KillParticlesInEmitter(FName InEmitterName)
{
	for (INT EmitterIdx = 0; EmitterIdx < EmitterInstances.Num(); EmitterIdx++)
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(EmitterIdx);
		if ((EmitterInst != NULL) && 
			(EmitterInst->SpriteTemplate != NULL) && 
			(EmitterInst->SpriteTemplate->GetEmitterName() == InEmitterName))
		{
			EmitterInst->KillParticlesForced();
		}
	}
}

/**
 *	Function for setting the bSkipUpdateDynamicDataDuringTick flag.
 */
void UParticleSystemComponent::SetSkipUpdateDynamicDataDuringTick(UBOOL bInSkipUpdateDynamicDataDuringTick)
{
	bSkipUpdateDynamicDataDuringTick = bInSkipUpdateDynamicDataDuringTick;
}

/**
 *	Function for retrieving the bSkipUpdateDynamicDataDuringTick flag.
 */
UBOOL UParticleSystemComponent::GetSkipUpdateDynamicDataDuringTick()
{
	return bSkipUpdateDynamicDataDuringTick;
}

/**
 *	Function for setting the bSkipBoundsUpdate flag.
 */
#if !UE3_RETAIL_TD
void UParticleSystemComponent::SetSkipBoundsUpdate(UBOOL bInSkipBoundsUpdate)
{
	bSkipBoundsUpdate = bInSkipBoundsUpdate;
}

/**
 *	Function for retrieving the bSkipBoundsUpdate flag.
 */
UBOOL UParticleSystemComponent::GetSkipBoundsUpdate()
{
	return bSkipBoundsUpdate;
}

/**
 * Finds the replay clip of the specified ID number
 *
 * @return Returns the replay clip or NULL if none
 */
UParticleSystemReplay* UParticleSystemComponent::FindReplayClipForIDNumber( const INT InClipIDNumber )
{
	// @todo: If we ever end up with more than a few clips, consider changing this to a hash
	for( INT CurClipIndex = 0; CurClipIndex < ReplayClips.Num(); ++CurClipIndex )
	{
		UParticleSystemReplay* CurReplayClip = ReplayClips( CurClipIndex );
		if( CurReplayClip != NULL )
		{
			if( CurReplayClip->ClipIDNumber == InClipIDNumber )
			{
				// Found it!  We're done.
				return CurReplayClip;
			}
		}
	}

	// Not found
	return NULL;
}

/**
 * Called by AnimNotify_Trails
 *
 * @param AnimNotifyData The AnimNotify_Trails which will have all of the various params on it
 */
#endif
void UParticleSystemComponent::TrailsNotify(const UAnimNotify_Trails* AnimNotifyData)
{
	for (INT InstIdx = 0; InstIdx < EmitterInstances.Num(); InstIdx++)
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(InstIdx);
		if (EmitterInst != NULL)
		{
			EmitterInst->TrailsNotify(AnimNotifyData);
		}
	}
}

/**
 * Called by AnimNotify_Trails
 *
 * @param AnimNotifyData The AnimNotify_Trails which will have all of the various params on it
 */
void UParticleSystemComponent::TrailsNotifyTick(const UAnimNotify_Trails* AnimNotifyData)
{
	for (INT InstIdx = 0; InstIdx < EmitterInstances.Num(); InstIdx++)
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(InstIdx);
		if (EmitterInst != NULL)
		{
			EmitterInst->TrailsNotifyTick(AnimNotifyData);
		}
	}
}

/**
 * Called by AnimNotify_Trails
 *
 * @param AnimNotifyData The AnimNotify_Trails which will have all of the various params on it
 */
void UParticleSystemComponent::TrailsNotifyEnd(const UAnimNotify_Trails* AnimNotifyData)
{
	for (INT InstIdx = 0; InstIdx < EmitterInstances.Num(); InstIdx++)
	{
		FParticleEmitterInstance* EmitterInst = EmitterInstances(InstIdx);
		if (EmitterInst != NULL)
		{
			EmitterInst->TrailsNotifyEnd(AnimNotifyData);
		}
	}
}

#if !UE3_RETAIL_TD
/** UParticleSystemReplay serialization */
void UParticleSystemReplay::Serialize( FArchive& Ar )
{
	Super::Serialize( Ar );

	// Serialize clip ID number
	Ar << ClipIDNumber;

	// Serialize our native members
	Ar << Frames;
}



/** FParticleSystemReplayFrame serialization operator */
FArchive& operator<<( FArchive& Ar, FParticleSystemReplayFrame& Obj )
{
	if( Ar.IsLoading() )
	{
		// Zero out the struct if we're loading from disk since we won't be cleared by default
		appMemzero( &Obj, sizeof( FParticleEmitterReplayFrame ) );
	}

	// Serialize emitter frames
	Ar << Obj.Emitters;

	return Ar;
}



/** FParticleEmitterReplayFrame serialization operator */
FArchive& operator<<( FArchive& Ar, FParticleEmitterReplayFrame& Obj )
{
	if( Ar.IsLoading() )
	{
		// Zero out the struct if we're loading from disk since we won't be cleared by default
		appMemzero( &Obj, sizeof( FParticleEmitterReplayFrame ) );
	}

	// Emitter type
	Ar << Obj.EmitterType;

	// Original emitter index
	Ar << Obj.OriginalEmitterIndex;

	if( Ar.IsLoading() )
	{
		switch( Obj.EmitterType )
		{
#if WITH_APEX_PARTICLES
			case DET_Apex:
				Obj.FrameState = new FDynamicApexEmitterReplayData();
				break;
#endif
			case DET_Sprite:
				Obj.FrameState = new FDynamicSpriteEmitterReplayData();
				break;

			case DET_SubUV:
				Obj.FrameState = new FDynamicSubUVEmitterReplayData();
				break;

			case DET_Mesh:
				Obj.FrameState = new FDynamicMeshEmitterReplayData();
				break;

			case DET_Beam2:
				Obj.FrameState = new FDynamicBeam2EmitterReplayData();
				break;

			case DET_Trail2:
				Obj.FrameState = new FDynamicTrail2EmitterReplayData();
				break;

			case DET_Ribbon:
				Obj.FrameState = new FDynamicRibbonEmitterReplayData();
				break;

			case DET_AnimTrail:
				Obj.FrameState = new FDynamicTrailsEmitterReplayData();
				break;

			default:
				{
					// @todo: Support other particle types
					Obj.FrameState = NULL;
				}
				break;
		}
	}

	if( Obj.FrameState != NULL )
	{
		// Serialize this emitter frame state
		Obj.FrameState->Serialize( Ar );
	}

	return Ar;
}


#endif

#if !UE3_RETAIL_TD
void AEmitterCameraLensEffectBase::UpdateLocation(const FVector& CamLoc, const FRotator& CamRot, FLOAT CamFOVDeg)
{
	FRotationMatrix M(CamRot);

	// the particle is FACING X being parallel to the Y axis.  So we just flip the entire thing to face toward the player who is looking down X
	const FVector& X = M.GetAxis(0);
	M.SetAxis(0, -X);
	M.SetAxis(1, -M.GetAxis(1));

	const FRotator& NewRot = M.Rotator();

	// base dist uses BaseFOV which is set on the indiv camera lens effect class
	const FLOAT DistAdjustedForFOV = DistFromCamera * ( appTan(float(BaseFOV*0.5f*PI/180.f)) / appTan(float(CamFOVDeg*0.5f*PI/180.f)) );

	//warnf( TEXT("DistAdjustedForFOV: %f  BaseFOV: %f  CamFOVDeg: %f"), DistAdjustedForFOV, BaseFOV, CamFOVDeg );

	SetLocation( CamLoc + X * DistAdjustedForFOV );
	SetRotation( NewRot );

	// have to do this, since in UWorld::Tick the actors do the component update for all
	// actors before the camera ticks.  without this, the blood appears to be a frame behind
	// the camera.
	ConditionalUpdateComponents();
}
#endif
