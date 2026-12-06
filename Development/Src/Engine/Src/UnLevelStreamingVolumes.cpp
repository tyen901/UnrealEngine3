/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

DECLARE_CYCLE_STAT(TEXT("Volume Streaming Tick"),STAT_VolumeStreamingTickTime,STATGROUP_StreamingDetails);
DECLARE_DWORD_COUNTER_STAT(TEXT("Streaming Volumes"),STAT_VolumeStreamingChecks,STATGROUP_StreamingDetails);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(ALevelStreamingVolume) == 0x210);
static_assert(offsetof(ALevelStreamingVolume, StreamingLevels) == 0x1fc);
static_assert(offsetof(ALevelStreamingVolume, Usage) == 0x20c);
#endif

namespace UE3::RetailEngine
{
UClass* StaticClassLevelStreamingVolume()
{
	return ALevelStreamingVolume::StaticClass();
}
}
#endif

static EStreamingVolumeUsage GetStreamingVolumeUsage(const ALevelStreamingVolume& Volume)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	return static_cast<EStreamingVolumeUsage>(Volume.Usage);
#else
	return static_cast<EStreamingVolumeUsage>(Volume.StreamingUsage);
#endif
}

/**
 * Streaming settings for levels which are detrmined visible by level streaming volumes.
 */
class FVisibleLevelStreamingSettings
{
public:
	FVisibleLevelStreamingSettings()
	{
		bShouldBeVisible		= FALSE;
		bShouldBlockOnLoad		= FALSE;
		bShouldChangeVisibility	= FALSE;
	}

	FVisibleLevelStreamingSettings( EStreamingVolumeUsage Usage )
	{
		switch( Usage )
		{
		case SVB_Loading:
			bShouldBeVisible		= FALSE;
			bShouldBlockOnLoad		= FALSE;
			bShouldChangeVisibility	= FALSE;
			break;
		case SVB_LoadingNotVisible:
			bShouldBeVisible		= FALSE;
			bShouldBlockOnLoad		= FALSE;
			bShouldChangeVisibility	= TRUE;
			break;
		case SVB_LoadingAndVisibility:
			bShouldBeVisible		= TRUE;
			bShouldBlockOnLoad		= FALSE;
			bShouldChangeVisibility	= TRUE;
			break;
		case SVB_VisibilityBlockingOnLoad:
			bShouldBeVisible		= TRUE;
			bShouldBlockOnLoad		= TRUE;
			bShouldChangeVisibility	= TRUE;
			break;
		case SVB_BlockingOnLoad:
			bShouldBeVisible		= FALSE;
			bShouldBlockOnLoad		= TRUE;
			bShouldChangeVisibility	= FALSE;
			break;
		default:
			appErrorf(TEXT("Unsupported usage %i"),(INT)Usage);
		}
	}

	FVisibleLevelStreamingSettings& operator|=(const FVisibleLevelStreamingSettings& B)
	{
		bShouldBeVisible		|= B.bShouldBeVisible;
		bShouldBlockOnLoad		|= B.bShouldBlockOnLoad;
		bShouldChangeVisibility	|= B.bShouldChangeVisibility;
		return *this;
	}

	UBOOL AllSettingsEnabled() const
	{
		return bShouldBeVisible && bShouldBlockOnLoad;
	}

	UBOOL ShouldBeVisible( UBOOL bCurrentShouldBeVisible ) const
	{
		if( bShouldChangeVisibility )
		{
			return bShouldBeVisible;
		}
		else
		{
			return bCurrentShouldBeVisible;
		}
	}

	UBOOL ShouldBlockOnLoad() const
	{
		return bShouldBlockOnLoad;
	}

private:
	/** Whether level should be visible.						*/
	UBOOL bShouldBeVisible;
	/** Whether level should block on load.						*/
	UBOOL bShouldBlockOnLoad;
	/** Whether existing visibility settings should be changed. */
	UBOOL bShouldChangeVisibility;
};

/**
 * Issues level streaming load/unload requests based on whether
 * players are inside/outside level streaming volumes.
 */
void UWorld::ProcessLevelStreamingVolumes(FVector* OverrideViewLocation)
{
	// if we are delaying using streaming volumes, return now
	if( StreamingVolumeUpdateDelay > 0 )
	{
		StreamingVolumeUpdateDelay--;
		return;
	}
	// Option to skip indefinitely.
	else if( StreamingVolumeUpdateDelay == INDEX_NONE )
	{
		return;
	}

	SCOPE_CYCLE_COUNTER( STAT_VolumeStreamingTickTime );

	// Begin by assembling a list of kismet streaming objects that have non-EditorPreVisOnly volumes associated with them.
	// @todo DB: Cache this, e.g. level startup.
	TArray<ULevelStreaming*> LevelStreamingObjectsWithVolumes;
	TMap<ULevelStreaming*,UBOOL> LevelStreamingObjectsWithVolumesOtherThanBlockingLoad;
	AWorldInfo* WorldInfo = GetWorldInfo();
	for( INT LevelIndex = 0 ; LevelIndex < WorldInfo->StreamingLevels.Num() ; ++LevelIndex )
	{
		ULevelStreaming* LevelStreamingObject = WorldInfo->StreamingLevels(LevelIndex);
		if( LevelStreamingObject )
		{
			for ( INT i = 0 ; i < LevelStreamingObject->EditorStreamingVolumes.Num() ; ++i )
			{
				ALevelStreamingVolume* StreamingVolume = LevelStreamingObject->EditorStreamingVolumes(i);
				if( StreamingVolume
				&& !StreamingVolume->bEditorPreVisOnly
				&& !StreamingVolume->bDisabled )
				{
					LevelStreamingObjectsWithVolumes.AddItem( LevelStreamingObject );
					if( GetStreamingVolumeUsage(*StreamingVolume) != SVB_BlockingOnLoad )
					{
						LevelStreamingObjectsWithVolumesOtherThanBlockingLoad.Set( LevelStreamingObject, TRUE );
					}
					break;
				}
			}

#if !UE3_RETAIL_TD
			ALevelGridVolume* LevelGridVolume = LevelStreamingObject->EditorGridVolume;
			if( LevelGridVolume != NULL )
			{
				LevelStreamingObjectsWithVolumes.AddItem( LevelStreamingObject );
				LevelStreamingObjectsWithVolumesOtherThanBlockingLoad.Set( LevelStreamingObject, TRUE );
			}
#endif
		}
	}

	// The set of levels with volumes whose volumes current contain player viewpoints.
	TMap<ULevelStreaming*,FVisibleLevelStreamingSettings> VisibleLevelStreamingObjects;

	// Iterate over all players and build a list of level streaming objects with
	// volumes that contain player viewpoints.
	UBOOL bStreamingVolumesAreRelevant = FALSE;
	for (AController* C = WorldInfo->ControllerList; C != NULL; C = C->NextController)
	{
		APlayerController* PlayerActor = C->GetAPlayerController();

		if (PlayerActor != NULL && PlayerActor->bIsUsingStreamingVolumes)
		{
			bStreamingVolumesAreRelevant = TRUE;

			FVector ViewLocation(0,0,0);
			// let the caller override the location to check for volumes
			if (OverrideViewLocation)
			{
				ViewLocation = *OverrideViewLocation;
			}
			else
			{
				FRotator ViewRotation(0,0,0);
				PlayerActor->eventGetPlayerViewPoint( ViewLocation, ViewRotation );
			}

			TMap<AVolume*,UBOOL> VolumeMap;

			// Iterate over streaming levels with volumes and compute whether the
			// player's ViewLocation is in any of their volumes.
			for( INT LevelIndex = 0 ; LevelIndex < LevelStreamingObjectsWithVolumes.Num() ; ++LevelIndex )
			{
				ULevelStreaming* LevelStreamingObject = LevelStreamingObjectsWithVolumes( LevelIndex );

				// StreamingSettings is an OR of all level streaming settings of volumes containing player viewpoints.
				FVisibleLevelStreamingSettings StreamingSettings;

				// See if level streaming settings were computed for other players.
				FVisibleLevelStreamingSettings* ExistingStreamingSettings = VisibleLevelStreamingObjects.Find( LevelStreamingObject );
				if ( ExistingStreamingSettings )
				{
					// Stop looking for viewpoint-containing volumes once all streaming settings have been enabled for the level.
					if ( ExistingStreamingSettings->AllSettingsEnabled() )
					{
						continue;
					}

					// Initialize the level's streaming settings with settings that were computed for other players.
					StreamingSettings = *ExistingStreamingSettings;
				}

				// For each streaming volume associated with this level . . .
				for ( INT i = 0 ; i < LevelStreamingObject->EditorStreamingVolumes.Num() ; ++i )
				{
					ALevelStreamingVolume* StreamingVolume = LevelStreamingObject->EditorStreamingVolumes(i);
					if ( StreamingVolume && !StreamingVolume->bEditorPreVisOnly && !StreamingVolume->bDisabled )
					{
						UBOOL bViewpointInVolume;
						UBOOL* bResult = VolumeMap.Find(StreamingVolume);
						if ( bResult )
						{
							// This volume has already been considered for another level.
							bViewpointInVolume = *bResult;
						}
						else
						{
							// Compute whether the viewpoint is inside the volume and cache the result.
							bViewpointInVolume = StreamingVolume->Encompasses( ViewLocation );

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
							// If not inside, see if we should test distance to volume
							if(!bViewpointInVolume && StreamingVolume->bTestDistanceToVolume)
							{
								// we need a brush component..
								if(StreamingVolume->BrushComponent)
								{
									// Then use GJK to find closest point on volume to view
									FVector PointA, PointB;
									FVector Extent(0,0,0);
									StreamingVolume->BrushComponent->ClosestPointOnComponentToPoint( ViewLocation, Extent, PointA, PointB );

									// See how far closest point is
									FLOAT DistSqr = (PointA - PointB).SizeSquared();
									//debugf(TEXT("%s - %f"), *StreamingVolume->GetName(), appSqrt(DistSqr));

									if(DistSqr < Square(StreamingVolume->TestVolumeDistance))
									{
										bViewpointInVolume = TRUE;
									}
								}
							}
#endif

							VolumeMap.Set( StreamingVolume, bViewpointInVolume );
							INC_DWORD_STAT( STAT_VolumeStreamingChecks );
						}

						if ( bViewpointInVolume )
						{
							// Copy off the streaming settings for this volume.
							StreamingSettings |= FVisibleLevelStreamingSettings(GetStreamingVolumeUsage(*StreamingVolume));

							// Update the streaming settings for the level.
							// This also marks the level as "should be loaded".
							VisibleLevelStreamingObjects.Set( LevelStreamingObject, StreamingSettings );

							// Stop looking for viewpoint-containing volumes once all streaming settings have been enabled.
							if ( StreamingSettings.AllSettingsEnabled() )
							{
								break;
							}
						}
					}
				}

#if !UE3_RETAIL_TD
				// Does this level have a grid volume associated with it?  If so then we'll process that now
				if( LevelStreamingObject->EditorGridVolume != NULL )
				{
					ALevelGridVolume* LevelGridVolume = LevelStreamingObject->EditorGridVolume;

					// Grab the bounds of the volume's grid cell that's associated with the current level
					FLevelGridCellCoordinate GridCell;
					GridCell.X = LevelStreamingObject->GridPosition[ 0 ];
					GridCell.Y = LevelStreamingObject->GridPosition[ 1 ];
					GridCell.Z = LevelStreamingObject->GridPosition[ 2 ];

					// Figure out if this level should be streamed in
					const UBOOL bIsLevelAlreadyLoaded = ( LevelStreamingObject->LoadedLevel != NULL );
					const UBOOL bShouldBeLoaded = LevelGridVolume->ShouldLevelBeLoaded( GridCell, ViewLocation, bIsLevelAlreadyLoaded );

					INC_DWORD_STAT( STAT_VolumeStreamingChecks );

					if( bShouldBeLoaded )
					{
						// Copy off the streaming settings for this volume.
						StreamingSettings |= FVisibleLevelStreamingSettings( SVB_LoadingAndVisibility );

						// Update the streaming settings for the level.
						// This also marks the level as "should be loaded".
						VisibleLevelStreamingObjects.Set( LevelStreamingObject, StreamingSettings );
					}
				}

#endif
			} // for each streaming level
		} // if PlayerActor
	} // for each Player

	// do nothing if no players are using streaming volumes
	if (bStreamingVolumesAreRelevant)
	{
		// Iterate over all streaming levels and set the level's loading status based
		// on whether it was found to be visible by a level streaming volume.
		for( INT LevelIndex = 0 ; LevelIndex < LevelStreamingObjectsWithVolumes.Num() ; ++LevelIndex )
		{
			ULevelStreaming* LevelStreamingObject = LevelStreamingObjectsWithVolumes(LevelIndex);

			// Figure out whether level should be loaded and keep track of original state for notifications on change.
			FVisibleLevelStreamingSettings* NewStreamingSettings= VisibleLevelStreamingObjects.Find( LevelStreamingObject );
			UBOOL bShouldAffectLoading							= LevelStreamingObjectsWithVolumesOtherThanBlockingLoad.Find( LevelStreamingObject ) != NULL;
			UBOOL bShouldBeLoaded								= (NewStreamingSettings != NULL);
			UBOOL bOriginalShouldBeLoaded						= LevelStreamingObject->bShouldBeLoaded;
			UBOOL bOriginalShouldBeVisible						= LevelStreamingObject->bShouldBeVisible;
			UBOOL bOriginalShouldBlockOnLoad					= LevelStreamingObject->bShouldBlockOnLoad;

			if( bShouldBeLoaded || bShouldAffectLoading )
			{
				if( bShouldBeLoaded )
				{
					// Loading.
					LevelStreamingObject->bShouldBeLoaded		= TRUE;
					LevelStreamingObject->bShouldBeVisible		= NewStreamingSettings->ShouldBeVisible( bOriginalShouldBeVisible );
					LevelStreamingObject->bShouldBlockOnLoad	= NewStreamingSettings->ShouldBlockOnLoad();
				}
				// Prevent unload request flood.  The additional check ensures that unload requests can still be issued in the first UnloadCooldownTime seconds of play.
				else
				if( WorldInfo->TimeSeconds - LevelStreamingObject->LastVolumeUnloadRequestTime > LevelStreamingObject->MinTimeBetweenVolumeUnloadRequests
				||  LevelStreamingObject->LastVolumeUnloadRequestTime < 0.1f )
				{
					//warnf( TEXT("Unloading") );
					for( AController* Controller = GWorld->GetWorldInfo()->ControllerList; Controller != NULL; Controller = Controller->NextController )
					{
						APlayerController* PC = Cast<APlayerController>(Controller);
						if (PC != NULL)
						{
							LevelStreamingObject->LastVolumeUnloadRequestTime	= WorldInfo->TimeSeconds;
							LevelStreamingObject->bShouldBeLoaded				= FALSE;
							LevelStreamingObject->bShouldBeVisible				= FALSE;
						}
						else
						{
							// do nothing
						}
					}
				}

				// Notify players of the change.
				if( bOriginalShouldBeLoaded		!= LevelStreamingObject->bShouldBeLoaded
				||	bOriginalShouldBeVisible	!= LevelStreamingObject->bShouldBeVisible
				||	bOriginalShouldBlockOnLoad	!= LevelStreamingObject->bShouldBlockOnLoad )
				{
					for (AController *Controller = GWorld->GetWorldInfo()->ControllerList; Controller != NULL; Controller = Controller->NextController)
					{
						APlayerController* PC = Cast<APlayerController>(Controller);
						if (PC != NULL)
						{
							PC->eventLevelStreamingStatusChanged(
								LevelStreamingObject,
								LevelStreamingObject->bShouldBeLoaded,
								LevelStreamingObject->bShouldBeVisible,
								LevelStreamingObject->bShouldBlockOnLoad );
						}
					}
				}
			}
		}
	}
}
