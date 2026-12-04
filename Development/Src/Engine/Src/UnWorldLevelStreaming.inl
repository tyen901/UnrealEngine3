// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

/**
 * Helper structure encapsulating functionality used to defer marking actors and their components as pending
 * kill till right before garbage collection by registering a callback.
 */
struct FLevelStreamingGCHelper
{
	/**
	 * Request level associated with level streaming object to be unloaded.
	 *
	 * @param LevelStreaming	Level streaming object whose level should be unloaded
	 */
	static void RequestUnload( ULevelStreaming* LevelStreaming )
	{
#if !UE3_RETAIL_NATIVE_LOOKUP
		check( LevelStreaming->LoadedLevel );
		check( LevelStreamingObjects.FindItemIndex( LevelStreaming ) == INDEX_NONE );
#endif
		LevelStreamingObjects.AddItem( LevelStreaming );
		LevelStreaming->bHasUnloadRequestPending = TRUE;
	}

	/**
	 * Cancel any pending unload requests for passed in LevelStreaming object.
	 */
	static void CancelUnloadRequest( ULevelStreaming* LevelStreaming )
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		LevelStreamingObjects.RemoveItem(LevelStreaming);
#else
		verify( LevelStreamingObjects.RemoveItem( LevelStreaming ) <= 1 );
#endif
		LevelStreaming->bHasUnloadRequestPending = FALSE;
	}

#if UE3_RETAIL_NATIVE_LOOKUP
	static void RetireNetActor(UNetDriver* Driver, AActor* Actor)
	{
		if (Driver)
		{
			Driver->NotifyActorDestroyed(Actor);
			if (Driver->ServerConnection)
			{
				if (UActorChannel* Channel = Driver->ServerConnection->ActorChannels.FindRef(Actor))
				{
					Driver->ServerConnection->ActorChannels.Remove(Actor);
					Channel->Broken = TRUE;
					Channel->Actor = NULL;
				}
			}
		}
	}
#endif

	/**
	 * Prepares levels that are marked for unload for the GC call by marking their actors and components as
	 * pending kill.
	 */
	static void PrepareStreamedOutLevelsForGC()
	{
#if UE3_RETAIL_NATIVE_LOOKUP
		if (GIsEditor)
		{
			LevelStreamingObjects.Empty();
			return;
		}
#else
		// This can never ever be called during tick; same goes for GC in general.
		check( !GWorld || !GWorld->InTick );
#endif

		// Iterate over all streaming level objects that want their levels unloaded.
		for( INT LevelStreamingIndex=0; LevelStreamingIndex<LevelStreamingObjects.Num(); LevelStreamingIndex++ )
		{
			ULevelStreaming*	LevelStreaming	= LevelStreamingObjects(LevelStreamingIndex);
			ULevel*				Level			= LevelStreaming->LoadedLevel;
#if !UE3_RETAIL_NATIVE_LOOKUP
			check(Level);

			if( !GIsEditor || (Level->GetOutermost()->PackageFlags & PKG_PlayInEditor) )
#endif
			{
#if !UE3_RETAIL_NATIVE_LOOKUP
				debugfSuppressed( NAME_DevStreaming, TEXT("PrepareStreamedOutLevelsForGC called on '%s'"), *Level->GetOutermost()->GetName() );
#endif

				// Make sure that this package has been unloaded after GC pass.
				LevelPackageNames.AddItem( Level->GetOutermost()->GetFName() );

				// Mark level as pending kill so references to it get deleted.
				Level->MarkPendingKill();

				// Mark all model components as pending kill so GC deletes references to them.
				for( INT ModelComponentIndex=0; ModelComponentIndex<Level->ModelComponents.Num(); ModelComponentIndex++ )
				{
					UModelComponent* ModelComponent = Level->ModelComponents(ModelComponentIndex);
					if( ModelComponent )
					{
						ModelComponent->MarkPendingKill();
					}
				}

				// Mark all actors and their components as pending kill so GC will delete references to them.
				for( INT ActorIndex=0; ActorIndex<Level->Actors.Num(); ActorIndex++ )
				{
					AActor* Actor = Level->Actors(ActorIndex);
					if (Actor != NULL)
					{
#if UE3_RETAIL_NATIVE_LOOKUP
						if (GWorld)
						{
							RetireNetActor(GWorld->GetNetDriver(), Actor);
							RetireNetActor(GWorld->DemoRecDriver, Actor);
						}
#endif
						Actor->MarkComponentsAsPendingKill( FALSE );
						Actor->MarkPendingKill();
					}
				}

				for (INT SeqIdx = 0; SeqIdx < Level->GameSequences.Num(); SeqIdx++)
				{
					USequence* Sequence = Level->GameSequences(SeqIdx);
					if( Sequence != NULL )
					{
#if UE3_RETAIL_NATIVE_LOOKUP
						Sequence->MarkPendingKill();
#else
						Sequence->MarkSequencePendingKill();
#endif
					}
				}

#if UE3_RETAIL_NATIVE_LOOKUP
				LevelStreaming->bHasUnloadRequestPending = FALSE;
				LevelStreaming->LoadedLevel = NULL;
#else
				// Remove reference so GC can delete it.
				LevelStreaming->LoadedLevel					= NULL;
				// We're no longer having an unload request pending.
				LevelStreaming->bHasUnloadRequestPending	= FALSE;
#endif
			}
		}
		LevelStreamingObjects.Empty();
	}

	/**
	 * Verify that the level packages are no longer around.
	 */
	static void VerifyLevelsGotRemovedByGC()
	{
		if( !GIsEditor )
		{
#if DO_GUARD_SLOW && !UE3_RETAIL_NATIVE_LOOKUP
			INT FailCount = 0;
			// Iterate over all objects and find out whether they reside in a GC'ed level package.
			for( FObjectIterator It; It; ++It )
			{
				UObject* Object = *It;
				// Check whether object's outermost is in the list.
				if( LevelPackageNames.FindItemIndex( Object->GetOutermost()->GetFName() ) != INDEX_NONE
				// But disregard package object itself.
				&&	!Object->IsA(UPackage::StaticClass()) )
				{
					debugf(TEXT("%s didn't get garbage collected! Trying to find culprit, though this might crash. Try increasing stack size if it does."), *Object->GetFullName());
					UObject::StaticExec(*FString::Printf(TEXT("OBJ REFS CLASS=%s NAME=%s"),*Object->GetClass()->GetName(), *Object->GetPathName()));
					TMap<UObject*,UProperty*>	Route		= FArchiveTraceRoute::FindShortestRootPath( Object, TRUE, GARBAGE_COLLECTION_KEEPFLAGS );
					FString						ErrorString	= FArchiveTraceRoute::PrintRootPath( Route, Object );
					// Print out error message. We don't assert here as there might be multiple culprits.
					warnf( TEXT("%s didn't get garbage collected!") LINE_TERMINATOR TEXT("%s"), *Object->GetFullName(), *ErrorString );
					FailCount++;
				}
			}
			if( FailCount > 0 )
			{
				appErrorf(TEXT("Streamed out levels were not completely garbage collected! Please see previous log entries."));
			}
#endif
			LevelPackageNames.Empty();
		}
	}

	/**
	 * @return	The number of levels pending a purge by the garbage collector
	 */
	static INT GetNumLevelsPendingPurge()
	{
		return LevelStreamingObjects.Num();
	}

private:
	/** Static array of level streaming objects that want their levels to be unloaded */
	static TArray<ULevelStreaming*> LevelStreamingObjects;
	/** Static array of level packages that have been marked by PrepareStreamedOutLevelsForGC */
	static TArray<FName> LevelPackageNames;
};
/** Static array of level streaming objects that want their levels to be unloaded */
TArray<ULevelStreaming*> FLevelStreamingGCHelper::LevelStreamingObjects;
/** Static array of level packages that have been marked by PrepareStreamedOutLevelsForGC */
TArray<FName> FLevelStreamingGCHelper::LevelPackageNames;

IMPLEMENT_PRE_GARBAGE_COLLECTION_CALLBACK( DUMMY_PrepareStreamedOutLevelsForGC, FLevelStreamingGCHelper::PrepareStreamedOutLevelsForGC, GCCB_PRE_PrepareLevelsForGC );
IMPLEMENT_POST_GARBAGE_COLLECTION_CALLBACK( DUMMY_VerifyLevelsGotRemovedByGC, FLevelStreamingGCHelper::VerifyLevelsGotRemovedByGC, GCCB_POST_VerifyLevelsGotRemovedByGC );

/**
 * Callback function used in UpdateLevelStreaming to pass to LoadPackageAsync. Sets LoadedLevel to map found in LinkerRoot.
 * @param	LevelPackage	level package that finished async loading
 * @param	Unused
 */
static void AsyncLevelLoadCompletionCallback( UObject* LevelPackage, void* /*Unused*/ )
{
	if( !GWorld )
	{
		// This happens if we change levels while there are outstanding load requests.
	}
	else if( LevelPackage )
	{
		// Try to find a UWorld object in the level package.
		UWorld* World = (UWorld*) UObject::StaticFindObjectFast( UWorld::StaticClass(), LevelPackage, NAME_TheWorld );
		ULevel* Level = World ? World->PersistentLevel : NULL;
		if( Level )
		{
			// Iterate over level streaming objects to find the ones that have a package name matching the name of the LinkerRoot.
			AWorldInfo*	WorldInfo = GWorld->GetWorldInfo();
			for( INT LevelIndex=0; LevelIndex<WorldInfo->StreamingLevels.Num(); LevelIndex++ )
			{
				ULevelStreaming* StreamingLevel	= WorldInfo->StreamingLevels(LevelIndex);
				if( StreamingLevel && StreamingLevel->PackageName == LevelPackage->GetFName() )
				{
					// Propagate loaded level so garbage collection doesn't delete it in case async loading was flushed by GC.
					StreamingLevel->LoadedLevel = Level;

					// Cancel any pending unload requests.
					FLevelStreamingGCHelper::CancelUnloadRequest( StreamingLevel );
				}
			}
		}
#if !UE3_RETAIL_NATIVE_LOOKUP
		else
		{
			debugf( NAME_Warning, TEXT("Couldn't find ULevel object in package '%s'"), *LevelPackage->GetName() );
		}
#endif
	}
#if !UE3_RETAIL_NATIVE_LOOKUP
	else
	{
		debugf( NAME_Warning, TEXT("NULL LevelPackage as argument to AsyncLevelCompletionCallback") );
	}
#endif
}


static UBOOL HasPendingLevelVisibility(const AWorldInfo& WorldInfo)
{
	for (INT Index = 0; Index < WorldInfo.StreamingLevels.Num(); ++Index)
	{
		ULevelStreaming* Descriptor = WorldInfo.StreamingLevels(Index);
		if (Descriptor && Descriptor->LoadedLevel && Descriptor->LoadedLevel->bHasVisibilityRequestPending)
		{
			return TRUE;
		}
	}
	return FALSE;
}

#if UE3_RETAIL_NATIVE_LOOKUP
namespace
{
	UBOOL GIsFlushingLevelStreaming;
	INT GLevelStreamingCooldown;
	constexpr INT LevelVisibilityCooldownUpdates = 10;
}

void UWorld::UpdateLevelStreaming(FSceneViewFamily* ViewFamily)
{
	if (!GIsFlushingLevelStreaming && GLevelStreamingCooldown > 0)
	{
		--GLevelStreamingCooldown;
		return;
	}

	AWorldInfo* WorldInfo = GetWorldInfo();
	const UGameEngine* GameEngine = Cast<UGameEngine>(GEngine);
	const UBOOL bInitialStreaming = !HasBegunPlay() ||
		(GameEngine ? GameEngine->bWorldWasLoadedThisTick : GetTimeSeconds() < 1.0f);
	UBOOL bRequestedUnload = FALSE;
	UBOOL bPendingLoad = FALSE;

	for (INT Index = 0; Index < WorldInfo->StreamingLevels.Num(); ++Index)
	{
		if (!GIsFlushingLevelStreaming && GLevelStreamingCooldown > 0)
		{
			break;
		}

		ULevelStreaming* StreamingLevel = WorldInfo->StreamingLevels(Index);
		if (!StreamingLevel)
		{
			continue;
		}

		const UBOOL bVisibilityPending = StreamingLevel->LoadedLevel &&
			StreamingLevel->LoadedLevel->bHasVisibilityRequestPending;
		const UBOOL bRemoveDescriptor = StreamingLevel->bIsRequestingUnloadAndRemoval;
		UBOOL bShouldLoad = bVisibilityPending || (!GEngine->bUseBackgroundLevelStreaming && !bRemoveDescriptor);
		UBOOL bShouldShow = bVisibilityPending;
		const UBOOL bBlockOnLoad = StreamingLevel->bShouldBlockOnLoad;

		if (!bRemoveDescriptor)
		{
			const auto ApplyView = [&](const FVector& ViewOrigin)
			{
				bShouldLoad = bShouldLoad || !GIsGame || StreamingLevel->ShouldBeLoaded(ViewOrigin);
				bShouldShow = bShouldShow || (bShouldLoad && StreamingLevel->ShouldBeVisible(ViewOrigin));
			};
			if (ViewFamily)
			{
				for (INT ViewIndex = 0; ViewIndex < ViewFamily->Views.Num(); ++ViewIndex)
				{
					ApplyView(ViewFamily->Views(ViewIndex)->ViewOrigin);
				}
			}
			else
			{
				ApplyView(FVector(0.f, 0.f, 0.f));
			}
		}

		const UBOOL bMayRequestLoad = AllowLevelLoadRequests() || bBlockOnLoad;
		if (bShouldLoad && !StreamingLevel->LoadedLevel)
		{
			if (!StreamingLevel->bHasLoadRequestPending)
			{
				UPackage* LevelPackage = Cast<UPackage>(StaticFindObjectFast(UPackage::StaticClass(),
					NULL, StreamingLevel->PackageName));
				UWorld* LevelWorld = LevelPackage
					? Cast<UWorld>(StaticFindObjectFast(UWorld::StaticClass(), LevelPackage, NAME_TheWorld))
					: NULL;
				if (LevelWorld)
				{
					StreamingLevel->LoadedLevel = LevelWorld->PersistentLevel;
				}
				else if (bMayRequestLoad)
				{
					const FString PackageName = StreamingLevel->PackageName.ToString();
					if (GUseSeekFreeLoading)
					{
						const FString LocalizedPackage = PackageName + LOCALIZED_SEEKFREE_SUFFIX;
						FString Filename;
						if (GPackageFileCache->FindPackageFile(*LocalizedPackage, NULL, Filename))
						{
							LoadPackageAsync(LocalizedPackage, NULL, NULL);
						}
					}

					LoadPackageAsync(PackageName, AsyncLevelLoadCompletionCallback, NULL);
					if (GIsEditor || !GEngine->bUseBackgroundLevelStreaming)
					{
						FlushAsyncLoading();
					}
					StreamingLevel->bHasLoadRequestPending = !StreamingLevel->LoadedLevel;
				}
			}

			if (StreamingLevel->bHasLoadRequestPending && bBlockOnLoad && !GIsEditor)
			{
				GWorld->GetWorldInfo()->bRequestedBlockOnAsyncLoading = TRUE;
			}
		}

		if (StreamingLevel->LoadedLevel)
		{
			StreamingLevel->bHasLoadRequestPending = FALSE;
			if (bShouldShow && !StreamingLevel->bIsVisible)
			{
				const FVector RelativeOffset = StreamingLevel->Offset - StreamingLevel->OldOffset;
				StreamingLevel->OldOffset = StreamingLevel->Offset;
				AddToWorld(StreamingLevel, RelativeOffset);
				GLevelStreamingCooldown = bInitialStreaming ? 0 : LevelVisibilityCooldownUpdates;
			}
			else if (!bShouldShow && StreamingLevel->bIsVisible)
			{
				RemoveFromWorld(StreamingLevel);
				GLevelStreamingCooldown = LevelVisibilityCooldownUpdates;
			}

			if (bShouldLoad || StreamingLevel->bIsVisible)
			{
				FLevelStreamingGCHelper::CancelUnloadRequest(StreamingLevel);
			}
			else if (!StreamingLevel->bHasUnloadRequestPending)
			{
				FLevelStreamingGCHelper::RequestUnload(StreamingLevel);
				bRequestedUnload = TRUE;
			}
		}
		else if (GIsEditor || !GEngine->bUseBackgroundLevelStreaming)
		{
			StreamingLevel->bHasLoadRequestPending = FALSE;
		}

		if (StreamingLevel->bIsRequestingUnloadAndRemoval && !bShouldLoad && !StreamingLevel->bIsVisible)
		{
			WorldInfo->StreamingLevels.Remove(Index--);
		}
		bPendingLoad = bPendingLoad || StreamingLevel->bHasLoadRequestPending;
	}

	if (bPendingLoad && bInitialStreaming)
	{
		FlushAsyncLoading();
	}
	if (bRequestedUnload && !GIsEditor)
	{
		WorldInfo->ForceGarbageCollection(FALSE);
	}
}

void UWorld::FlushLevelStreaming(FSceneViewFamily* ViewFamily, UBOOL bOnlyFlushVisibility)
{
	AWorldInfo* WorldInfo = GetWorldInfo();
	const INT PreviousLoadOverride = AllowLevelLoadOverride;
	GIsFlushingLevelStreaming = TRUE;
	AllowLevelLoadOverride = bOnlyFlushVisibility ? 0 : 1;

	GWorld->UpdateLevelStreaming();
	if (!bOnlyFlushVisibility)
	{
		FlushAsyncLoading();
	}

	GWorld->UpdateLevelStreaming();
	while (HasPendingLevelVisibility(*WorldInfo))
	{
		if (!bOnlyFlushVisibility)
		{
			FlushAsyncLoading();
		}
		GWorld->UpdateLevelStreaming(ViewFamily);
	}

	GWorld->UpdateLevelStreaming(ViewFamily);
	GIsFlushingLevelStreaming = FALSE;
	if (!bOnlyFlushVisibility)
	{
		GWorld->GetWorldInfo()->bRequestedBlockOnAsyncLoading = FALSE;
	}
	AllowLevelLoadOverride = PreviousLoadOverride;
}

#else
/**
 * Updates the world based on the current view location of the player and sets level LODs accordingly.
 *
 * @param ViewFamily	Optional collection of views to take into account
 */
void UWorld::UpdateLevelStreaming( FSceneViewFamily* ViewFamily )
{
	SCOPE_CYCLE_COUNTER(STAT_UpdateLevelStreamingTime);
	// do nothing if level streaming is frozen
	if (bIsLevelStreamingFrozen)
	{
		return;
	}

	AWorldInfo*	WorldInfo						= GetWorldInfo();
	UBOOL		bLevelsHaveBeenUnloaded			= FALSE;
	// whether one or more levels has a pending load request
	UBOOL		bLevelsHaveLoadRequestPending	= FALSE;

	// Iterate over level collection to find out whether we need to load/ unload any levels.
	for( INT LevelIndex=0; LevelIndex<WorldInfo->StreamingLevels.Num(); LevelIndex++ )
	{
		ULevelStreaming* StreamingLevel	= WorldInfo->StreamingLevels(LevelIndex);
		if( !StreamingLevel )
		{
			// This can happen when manually adding a new level to the array via the property editing code.
			continue;
		}

		// Don't bother loading sub-levels in PIE for levels that aren't visible in editor
		if( GIsPlayInEditorWorld && GEngine->OnlyLoadEditorVisibleLevelsInPIE() )
		{
			// create a new streaming level helper object
			UBOOL bShouldAlwaysBeLoaded = FALSE;	// Cast< ULevelStreamingAlwaysLoaded >( StreamingLevel ) != NULL;
			if( !bShouldAlwaysBeLoaded && !StreamingLevel->bShouldBeVisibleInEditor )
			{
				continue;
			}
		}

		// Work performed to make a level visible is spread across several frames and we can't unload/ hide a level that is currently pending
		// to be made visible, so we fulfill those requests first.
		UBOOL bHasVisibilityRequestPending	= StreamingLevel->LoadedLevel && StreamingLevel->LoadedLevel->bHasVisibilityRequestPending;

		// Figure out whether level should be loaded, visible and block on load if it should be loaded but currently isn't.
		UBOOL bShouldBeLoaded				= bHasVisibilityRequestPending || (!GEngine->bUseBackgroundLevelStreaming && !StreamingLevel->bIsRequestingUnloadAndRemoval);
		UBOOL bShouldBeVisible				= bHasVisibilityRequestPending;
		UBOOL bShouldBlockOnLoad			= StreamingLevel->bShouldBlockOnLoad;

		// Don't update if the code requested this level object to be unloaded and removed.
		if( !StreamingLevel->bIsRequestingUnloadAndRemoval )
		{
			// Take all views into account if any were passed in.
			if( ViewFamily )
			{
				// Iterate over all views in collection.
				for( INT ViewIndex=0; ViewIndex<ViewFamily->Views.Num(); ViewIndex++ )
				{
					const FSceneView* View		= ViewFamily->Views(ViewIndex);
					const FVector& ViewLocation	= View->ViewOrigin;
					bShouldBeLoaded	= bShouldBeLoaded  || ( StreamingLevel && (!GIsGame || StreamingLevel->ShouldBeLoaded(ViewLocation)) );
					bShouldBeVisible= bShouldBeVisible || ( bShouldBeLoaded && StreamingLevel && StreamingLevel->ShouldBeVisible(ViewLocation) );
				}
			}
			// Or default to view location of 0,0,0
			else
			{
				FVector ViewLocation(0,0,0);
				bShouldBeLoaded		= bShouldBeLoaded  || ( StreamingLevel && (!GIsGame || StreamingLevel->ShouldBeLoaded(ViewLocation)) );
				bShouldBeVisible	= bShouldBeVisible || ( bShouldBeLoaded && StreamingLevel && StreamingLevel->ShouldBeVisible(ViewLocation) );
			}
		}

		// Figure out whether there are any levels we haven't collected garbage yet.
		UBOOL bAreLevelsPendingPurge	=	FLevelStreamingGCHelper::GetNumLevelsPendingPurge() > 0;
		// We want to give the garbage collector a chance to remove levels before we stream in more. We can't do this in the
		// case of a blocking load as it means those requests should be fulfilled right away. By waiting on GC before kicking
		// off new levels we potentially delay streaming in maps, but AllowLevelLoadRequests already looks and checks whether
		// async loading in general is active. E.g. normal package streaming would delay loading in this case. This is done
		// on purpose as well so the GC code has a chance to execute between consecutive loads of maps.
		//
		// NOTE: AllowLevelLoadRequests not an invariant as streaming might affect the result, do NOT pulled out of the loop.
		UBOOL bAllowLevelLoadRequests	=	(AllowLevelLoadRequests() && !bAreLevelsPendingPurge) || bShouldBlockOnLoad;

		// Request a 'soft' GC if there are levels pending purge and there are levels to be loaded. In the case of a blocking
		// load this is going to guarantee GC firing first thing afterwards and otherwise it is going to sneak in right before
		// kicking off the async load.
		if( bAreLevelsPendingPurge && bShouldBeLoaded && !StreamingLevel->LoadedLevel )
		{
			GWorld->GetWorldInfo()->ForceGarbageCollection( FALSE );
		}

		// See whether level is already loaded
		if(	bShouldBeLoaded
		&&	!StreamingLevel->LoadedLevel )
		{
			if( !StreamingLevel->bHasLoadRequestPending )
			{
				// Try to find the [to be] loaded package.
				UPackage* LevelPackage = (UPackage*) UObject::StaticFindObjectFast( UPackage::StaticClass(), NULL, StreamingLevel->PackageName );

				// Package is already or still loaded.
				UBOOL bNeedToLoad = TRUE;
				if( LevelPackage )
				{
					// Find world object and use its PersistentLevel pointer.
					UWorld* World = (UWorld*) UObject::StaticFindObjectFast( UWorld::StaticClass(), LevelPackage, NAME_TheWorld );
					if (World != NULL)
					{
#if !FINAL_RELEASE
						if (World->PersistentLevel == NULL)
						{
							debugf(TEXT("World exists but PersistentLevel doesn't for %s, most likely caused by reference to world of unloaded level and GC setting reference to NULL while keeping world object"), *World->GetOutermost()->GetName());
							// print out some debug information...
							UObject::StaticExec(*FString::Printf(TEXT("OBJ REFS CLASS=WORLD NAME=%s.TheWorld"), *World->GetOutermost()->GetName()));
							TMap<UObject*,UProperty*> Route = FArchiveTraceRoute::FindShortestRootPath( World, TRUE, GARBAGE_COLLECTION_KEEPFLAGS );
							FString ErrorString = FArchiveTraceRoute::PrintRootPath( Route, World );
							debugf(TEXT("%s"), *ErrorString);
							// before asserting
							checkMsg(World->PersistentLevel,TEXT("Most likely caused by reference to world of unloaded level and GC setting reference to NULL while keeping world object"));
						}
#endif
						StreamingLevel->LoadedLevel	= World->PersistentLevel;
						bNeedToLoad = FALSE;
					}
				}

				if( GUseFastPIE )
				{
					// copy streaming level on demand
					if( GIsPlayInEditorWorld && bNeedToLoad )
					{
						const FString PrefixedLevelName = StreamingLevel->PackageName.ToString();
						const FString NonPrefixedLevelName = PrefixedLevelName.Right(PrefixedLevelName.Len() - appStrlen(PLAYWORLD_PACKAGE_PREFIX));

						// Find the original (non-PIE) level package
						UPackage* LevelPackage = Cast<UPackage>(UObject::StaticFindObjectFast( UPackage::StaticClass(), NULL, FName(*NonPrefixedLevelName) ));
						if( LevelPackage )
						{
							// Find world object and use its PersistentLevel pointer.
							UWorld* World = Cast<UWorld>(UObject::StaticFindObjectFast(UWorld::StaticClass(), LevelPackage, NAME_TheWorld));
							if( World )
							{
								UPackage* PlayWorldLevelPackage = CastChecked<UPackage>(CreatePackage(NULL,*PrefixedLevelName));
								PlayWorldLevelPackage->PackageFlags |= PKG_PlayInEditor;
								UWorld* PIELevelWorld = CastChecked<UWorld>(StaticDuplicateObject(World,World,PlayWorldLevelPackage,TEXT("TheWorld")));
								if( PIELevelWorld )
								{
									PIELevelWorld->ClearFlags(RF_Standalone);
									StreamingLevel->LoadedLevel = PIELevelWorld->PersistentLevel;
									bNeedToLoad = FALSE;

									debugf(TEXT("PIE: Copying PIE streaming level from %s to %s"),
										*World->GetPathName(),
										*PIELevelWorld->GetPathName());
								}
							}
						}
					}
				}

				// Async load package if world object couldn't be found and we are allowed to request a load.
				if( bNeedToLoad && bAllowLevelLoadRequests  )
				{
					MALLOC_PROFILER( FMallocProfiler::SnapshotMemoryLevelStreamStart( StreamingLevel->PackageName.ToString() ); )

					if( GUseSeekFreeLoading )
					{
						// Only load localized package if it exists as async package loading doesn't handle errors gracefully.
						FString LocalizedPackageName = StreamingLevel->PackageName.ToString() + LOCALIZED_SEEKFREE_SUFFIX;
						FString LocalizedFileName;
						if( GPackageFileCache->FindPackageFile( *LocalizedPackageName, NULL, LocalizedFileName ) )
						{
							// Load localized part of level first in case it exists. We don't need to worry about GC or completion
							// callback as we always kick off another async IO for the level below.
							UObject::LoadPackageAsync( *LocalizedPackageName, NULL, NULL );
						}
					}

					// Kick off async load request.
					UObject::LoadPackageAsync( *StreamingLevel->PackageName.ToString(), AsyncLevelLoadCompletionCallback, NULL );

					// streamingServer: server loads everything?
					// Editor immediately blocks on load and we also block if background level streaming is disabled.
					if( GIsEditor || !GEngine->bUseBackgroundLevelStreaming )
					{
						// Finish all async loading.
						UObject::FlushAsyncLoading( NAME_None );

						// Completion callback should have associated level by now.
						if( StreamingLevel->LoadedLevel == NULL )
						{
							debugfSuppressed( NAME_DevStreaming, TEXT("Failed to load %s"), *StreamingLevel->PackageName.ToString() );
						}
					}

					// Load request is still pending if level isn't set.
					StreamingLevel->bHasLoadRequestPending = (StreamingLevel->LoadedLevel == NULL) ? TRUE : FALSE;
				}
			}

			// We need to tell the game to bring up a loading screen and flush async loading during this or the next tick.
			if( StreamingLevel->bHasLoadRequestPending && bShouldBlockOnLoad && !GIsEditor )
			{
				GWorld->GetWorldInfo()->bRequestedBlockOnAsyncLoading = TRUE;
				debugfSuppressed( NAME_DevStreaming, TEXT("Requested blocking on load for level %s"), *StreamingLevel->PackageName.ToString() );
			}
		}

		// See whether we have a loaded level.
		if( StreamingLevel->LoadedLevel )
		{
			// Cache pointer for convenience. This cannot happen before this point as e.g. flushing async loaders
			// or such will modify StreamingLevel->LoadedLevel.
			ULevel* Level = StreamingLevel->LoadedLevel;

			// We have a level so there is no load request pending.
			StreamingLevel->bHasLoadRequestPending = FALSE;

			// Associate level if it should be visible and hasn't been in the past.
			if( bShouldBeVisible && !StreamingLevel->bIsVisible )
			{
#if ENABLE_ADDTOWORLD_TRACE
				DOUBLE Start = appSeconds();
				appStartCPUTrace( FName(TEXT("ADDTOWORLD")), FALSE, TRUE, 40, NULL );
#endif

				// Make level visible.  Updates bIsVisible if level is finished being made visible.
				AddToWorld( StreamingLevel );

#if ENABLE_ADDTOWORLD_TRACE
				debugf(TEXT("AddToWorld took: %f ms"), (appSeconds() - Start)*1000);
				appStopCPUTrace( FName(TEXT("ADDTOWORLD")) );
#endif

#if USE_MALLOC_PROFILER
				if( StreamingLevel->bIsVisible )
				{
					FMallocProfiler::SnapshotMemoryLevelStreamEnd( StreamingLevel->PackageName.ToString() );
				}
#endif
			}
			// Level was visible before but no longer should be.
			else if( !bShouldBeVisible && StreamingLevel->bIsVisible )
			{
				// Hide this level/ remove from world. Updates bIsVisible.
				RemoveFromWorld( StreamingLevel );
			}

			// Make sure level is referenced if it should be loaded or is currently visible.
			if( bShouldBeLoaded || StreamingLevel->bIsVisible )
			{
				// Cancel any pending requests to unload this level.
				FLevelStreamingGCHelper::CancelUnloadRequest( StreamingLevel );
			}
			else if( !StreamingLevel->bHasUnloadRequestPending )
			{
				// Request unloading this level.
				FLevelStreamingGCHelper::RequestUnload( StreamingLevel );
				bLevelsHaveBeenUnloaded	= TRUE;
			}
		}
		// Editor is always blocking on load and if we don't have a level now it is because it couldn't be found. Ditto if background
		// level streaming is disabled.
		else if( GIsEditor || !GEngine->bUseBackgroundLevelStreaming )
		{
			StreamingLevel->bHasLoadRequestPending = FALSE;
		}

		// If requested, remove this level from iterated over array once it is unloaded.
		if( StreamingLevel->bIsRequestingUnloadAndRemoval
		&&	!bShouldBeLoaded
		&&	!StreamingLevel->bIsVisible )
		{
			// The -- is required as we're forward iterating over the StreamingLevels array.
			WorldInfo->StreamingLevels.Remove( LevelIndex-- );
		}

		bLevelsHaveLoadRequestPending = (bLevelsHaveLoadRequestPending || StreamingLevel->bHasLoadRequestPending);
	}

	// Force initial loading to be "bShouldBlockOnLoad".
	if (bLevelsHaveLoadRequestPending && (!HasBegunPlay() || (GEngine->IsA(UGameEngine::StaticClass()) ? ((UGameEngine*)GEngine)->bWorldWasLoadedThisTick : GetTimeSeconds() < 1.f)))
	{
		// Block till all async requests are finished.
		UObject::FlushAsyncLoading( NAME_None );
	}

	if( bLevelsHaveBeenUnloaded && !GIsEditor )
	{
		//@todo seamless: we need to request GC to unload
	}
}

/**
 * Flushes level streaming in blocking fashion and returns when all levels are loaded/ visible/ hidden
 * so further calls to UpdateLevelStreaming won't do any work unless state changes. Basically blocks
 * on all async operation like updating components.
 *
 * @param ViewFamily	Optional collection of views to take into account
 * @param bOnlyFlushVisibility		Whether to only flush level visibility operations (optional)
 * @param ExcludeType				Exclude packages of this type from flushing
 */
void UWorld::FlushLevelStreaming( FSceneViewFamily* ViewFamily, UBOOL bOnlyFlushVisibility, FName ExcludeType)
{
	// Can't happen from within Tick as we are adding/ removing actors to the world.
	check( !InTick );

	AWorldInfo* WorldInfo = GetWorldInfo();

	// Allow queuing multiple load requests if we're performing a full flush and disallow if we're just
	// flushing level visibility.
	INT OldAllowLevelLoadOverride = AllowLevelLoadOverride;
	AllowLevelLoadOverride = bOnlyFlushVisibility ? 0 : 1;

	// Update internals with current loaded/ visibility flags.
	GWorld->UpdateLevelStreaming();

	// Only flush async loading if we're performing a full flush.
	if( !bOnlyFlushVisibility )
	{
		// Make sure all outstanding loads are taken care of, other than ones associated with the excluded type
		UObject::FlushAsyncLoading(ExcludeType);
	}

	// Kick off making levels visible if loading finished by flushing.
	GWorld->UpdateLevelStreaming();

	// Making levels visible is spread across several frames so we simply loop till it is done.
	UBOOL bLevelsPendingVisibility = TRUE;
	while( bLevelsPendingVisibility )
	{
		bLevelsPendingVisibility = IsVisibilityRequestPending();

		// Tick level streaming to make levels visible.
		if( bLevelsPendingVisibility )
		{
			// Only flush async loading if we're performing a full flush.
			if( !bOnlyFlushVisibility )
			{
				// Make sure all outstanding loads are taken care of...
				UObject::FlushAsyncLoading(NAME_None);
			}

			// Update level streaming.
			GWorld->UpdateLevelStreaming( ViewFamily );
		}
	}
	check( CurrentLevelPendingVisibility == NULL );

	// Update level streaming one last time to make sure all RemoveFromWorld requests made it.
	GWorld->UpdateLevelStreaming( ViewFamily );

	// We already blocked on async loading.
	if( !bOnlyFlushVisibility )
	{
		GWorld->GetWorldInfo()->bRequestedBlockOnAsyncLoading = FALSE;
	}

	AllowLevelLoadOverride = OldAllowLevelLoadOverride;
}

#endif

/** @return whether there is at least one level with a pending visibility request */
UBOOL UWorld::IsVisibilityRequestPending()
{
	return HasPendingLevelVisibility(*GetWorldInfo());
}

/**
 * Returns whether the level streaming code is allowed to issue load requests.
 *
 * @return TRUE if level load requests are allowed, FALSE otherwise.
 */
UBOOL UWorld::AllowLevelLoadRequests()
{
	UBOOL bAllowLevelLoadRequests = FALSE;
	// Hold off requesting new loads if there is an active async load request.
	if( !GIsEditor )
	{
		// Let code choose.
		if( AllowLevelLoadOverride == 0 )
		{
			// There are pending queued requests and gameplay has already started so hold off queueing.
			if( UObject::IsAsyncLoading() && GetTimeSeconds() > 1.f )
			{
				bAllowLevelLoadRequests = FALSE;
			}
			// No load requests or initial load so it's save to queue.
			else
			{
				bAllowLevelLoadRequests = TRUE;
			}
		}
		// Use override, < 0 == don't allow, > 0 == allow
		else
		{
			bAllowLevelLoadRequests = AllowLevelLoadOverride > 0 ? TRUE : FALSE;
		}
	}
	// Always allow load request in the Editor.
	else
	{
		bAllowLevelLoadRequests = TRUE;
	}
	return bAllowLevelLoadRequests;
}

