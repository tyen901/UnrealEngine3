// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

IMPLEMENT_CLASS(USeqAct_LevelStreaming);
IMPLEMENT_CLASS(USeqAct_LevelStreamingBase);
IMPLEMENT_CLASS(USeqAct_MultiLevelStreaming);
IMPLEMENT_CLASS(USeqAct_LevelVisibility);

/**
 * Given a level name, returns a level name that will work with Play on Editor or Play on Console
 *
 * @param	InLevelName		Raw level name (no UEDPIE or UED<console> prefix)
 */
FName MakeSafeLevelName( const FName& InLevelName )
{
	// Special case for PIE, the PackageName gets mangled.
	FName SafeLevelName = InLevelName;

	if( GIsPlayInEditorWorld )
	{
		SafeLevelName = *FString::Printf(PLAYWORLD_PACKAGE_PREFIX TEXT("%s"), *InLevelName.ToString() );
	}
#if !FINAL_RELEASE		// Don't bother checking for Play on Console packages in final release builds
	else if( !GIsEditor && ensure( !GIsRoutingPostLoad ) )		// Can't call GetOutermost during loading as Package outer isn't set at that time
	{
		// Are we running a "play on console" map package?
		const FString WorldPackageFilename( FFilename( GWorld->GetOutermost()->GetName() ).GetBaseFilename() );

		// Check for Play on PC.  That prefix is a bit special as it's only 5 characters. (All others are 6)
		if( WorldPackageFilename.StartsWith( FString( PLAYWORLD_CONSOLE_BASE_PACKAGE_PREFIX ) + TEXT( "PC") ) )
		{
			FString PlayOnConsolePrefix = WorldPackageFilename.Left( 5 );
			SafeLevelName = *FString( PlayOnConsolePrefix + InLevelName.ToString() );
		}
		else if( WorldPackageFilename.StartsWith( FString( PLAYWORLD_CONSOLE_BASE_PACKAGE_PREFIX ) + TEXT( "WiiU") ) )
		{
			FString PlayOnConsolePrefix = WorldPackageFilename.Left( 7 );
			SafeLevelName = *FString( PlayOnConsolePrefix + InLevelName.ToString() );
		}
		else if( WorldPackageFilename.StartsWith( PLAYWORLD_CONSOLE_BASE_PACKAGE_PREFIX ) )
		{
			// This is a Play on Console map package prefix. (6 characters)
			FString PlayOnConsolePrefix = WorldPackageFilename.Left( 6 );
			SafeLevelName = *FString( PlayOnConsolePrefix + InLevelName.ToString() );
		}
	}
#endif

	return SafeLevelName;
}


/**
 * Helper function to potentially find a level streaming object by name and cache the result
 *
 * @param	LevelStreamingObject	[in/out]	Level streaming object, can be NULL
 * @param	LevelName							Name of level to search streaming object for in case Level is NULL
 * @return	level streaming object or NULL if none was found
 */
static ULevelStreaming* FindAndCacheLevelStreamingObject( ULevelStreaming*& LevelStreamingObject, FName LevelName )
{
	// Search for the level object by name.
	if( !LevelStreamingObject && LevelName != NAME_None )
	{
		const FName SearchName = MakeSafeLevelName( LevelName );

#if !CONSOLE
		// look for Play on PC package name
		FName SearchNamePC = *FString::Printf(PLAYWORLD_CONSOLE_BASE_PACKAGE_PREFIX CONSOLESUPPORT_NAME_PC TEXT("%s"),*LevelName.ToString());
#else
		FName SearchNamePC = NAME_None;
#endif

		// Iterate over all streaming level objects in world info to find one with matching name.
		AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
		for( INT LevelIndex=0; LevelIndex<WorldInfo->StreamingLevels.Num(); LevelIndex++ )
		{
			ULevelStreaming* CurrentStreamingObject = WorldInfo->StreamingLevels(LevelIndex);
			if( CurrentStreamingObject
			&&	(CurrentStreamingObject->PackageName == SearchName || CurrentStreamingObject->PackageName == SearchNamePC) )
			{
				LevelStreamingObject = CurrentStreamingObject;
				break;
			}
		}
	}
	return LevelStreamingObject;
}

/**
 * Handles "Activated" for single ULevelStreaming object.
 *
 * @param	LevelStreamingObject	LevelStreaming object to handle "Activated" for.
 */
void USeqAct_LevelStreamingBase::ActivateLevel( ULevelStreaming* LevelStreamingObject )
{
	if( LevelStreamingObject != NULL )
	{
		// Loading.
		if( InputLinks(0).bHasImpulse )
		{
			debugfSuppressed( NAME_DevStreaming, TEXT("Streaming in level %s (%s)..."),*LevelStreamingObject->GetName(),*LevelStreamingObject->PackageName.ToString());
			LevelStreamingObject->bShouldBeLoaded		= TRUE;
			LevelStreamingObject->bShouldBeVisible		|= bMakeVisibleAfterLoad;
			LevelStreamingObject->bShouldBlockOnLoad	= bShouldBlockOnLoad;
		}
		// Unloading.
		else if( InputLinks(1).bHasImpulse )
		{
			debugfSuppressed( NAME_DevStreaming, TEXT("Streaming out level %s (%s)..."),*LevelStreamingObject->GetName(),*LevelStreamingObject->PackageName.ToString());
			LevelStreamingObject->bShouldBeLoaded		= FALSE;
			LevelStreamingObject->bShouldBeVisible		= FALSE;
		}
		// notify players of the change
		for (AController *Controller = GWorld->GetWorldInfo()->ControllerList; Controller != NULL; Controller = Controller->NextController)
		{
			APlayerController *PC = Cast<APlayerController>(Controller);
			if (PC != NULL)
			{
				debugf(TEXT("ActivateLevel %s %i %i %i"),
							*LevelStreamingObject->PackageName.ToString(),
							LevelStreamingObject->bShouldBeLoaded,
							LevelStreamingObject->bShouldBeVisible,
							LevelStreamingObject->bShouldBlockOnLoad );



				PC->eventLevelStreamingStatusChanged(
					LevelStreamingObject,
					LevelStreamingObject->bShouldBeLoaded,
					LevelStreamingObject->bShouldBeVisible,
					LevelStreamingObject->bShouldBlockOnLoad );
			}
		}
	}
	else
	{
		KISMET_WARN(TEXT("Failed to find streaming level object associated with '%s'"),*GetFullName());
	}
}

/**
 * Handles "UpdateOp" for single ULevelStreaming object.
 *
 * @param	LevelStreamingObject	LevelStreaming object to handle "UpdateOp" for.
 *
 * @return TRUE if operation has completed, FALSE if still in progress
 */
UBOOL USeqAct_LevelStreamingBase::UpdateLevel( ULevelStreaming* LevelStreamingObject )
{
	// No level streaming object associated with this sequence.
	if( LevelStreamingObject == NULL )
	{
		return TRUE;
	}
	// Level is neither loaded nor should it be so we finished (in the sense that we have a pending GC request) unloading.
	else if( (LevelStreamingObject->LoadedLevel == NULL || LevelStreamingObject->bHasUnloadRequestPending) && !LevelStreamingObject->bShouldBeLoaded )
	{
		return TRUE;
	}
	// Level shouldn't be loaded but is as background level streaming is enabled so we need to fire finished event regardless.
	else if( LevelStreamingObject->LoadedLevel && !LevelStreamingObject->bShouldBeLoaded && !GEngine->bUseBackgroundLevelStreaming )
	{
		return TRUE;
	}
	// Level is both loaded and wanted so we finished loading.
	else if(	LevelStreamingObject->LoadedLevel && LevelStreamingObject->bShouldBeLoaded
	// Make sure we are visible if we are required to be so.
	&&	(!bMakeVisibleAfterLoad || LevelStreamingObject->bIsVisible) )
	{
		return TRUE;
	}

	// Loading/ unloading in progress.
	return FALSE;
}

void USeqAct_LevelStreaming::Activated()
{
	USequenceOp::Activated(); // Required for triggering Kismet visual debugger breakpoints
	ULevelStreaming* LevelStreamingObject = FindAndCacheLevelStreamingObject( Level, LevelName );
	ActivateLevel( LevelStreamingObject );
}

void USeqAct_LevelStreaming::UpdateStatus()
{
	// if both are set and the name does not match
	if (Level != NULL && LevelName != NAME_None && Level->PackageName != LevelName)
	{
		// clear the object ref assuming the name is the valid one
		Level = NULL;
	}

	// NOTE: In UpdateStatus we don't want to be holding on to the streaming level reference since that would
	//   create a cross-level object reference in the editor, so we only cache to a temporary
	ULevelStreaming* FoundStreamingLevel = Level;
	bStatusIsOk = FindAndCacheLevelStreamingObject(FoundStreamingLevel,LevelName) != NULL;
}

void USeqAct_LevelStreaming::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;
	if (PropertyThatChanged != NULL && (PropertyThatChanged->GetFName() == FName(TEXT("Level")) || PropertyThatChanged->GetFName() == FName(TEXT("LevelName"))))
	{
		UpdateStatus();
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

/**
 * Called from parent sequence via ExecuteActiveOps, return
 * TRUE to indicate this action has completed.
 */
UBOOL USeqAct_LevelStreaming::UpdateOp(FLOAT DeltaTime)
{
	ULevelStreaming* LevelStreamingObject = Level; // to avoid confusion.
	UBOOL bIsOperationFinished = UpdateLevel( LevelStreamingObject );
	return bIsOperationFinished;
}

USequenceObject* USeqAct_LevelStreaming::ConvertObject()
{
	USeqAct_MultiLevelStreaming* NewSeqObj = Cast<USeqAct_MultiLevelStreaming>(StaticDuplicateObject(this, this, GetOuter(), TEXT("None"), 0, USeqAct_MultiLevelStreaming::StaticClass()));

	FLevelStreamingNameCombo LevelStreamingData;
	LevelStreamingData.Level = Level;
	LevelStreamingData.LevelName = LevelName;
	NewSeqObj->Levels.AddItem(LevelStreamingData);

	ConvertObjectInternal(NewSeqObj);

	return NewSeqObj;
};

void USeqAct_MultiLevelStreaming::Activated()
{
	USequenceOp::Activated(); // Required for triggering Kismet visual debugger breakpoints

	for( INT LevelIndex=0; LevelIndex < Levels.Num(); LevelIndex++ )
	{
		FLevelStreamingNameCombo& Combo = Levels(LevelIndex);
		ULevelStreaming* LevelStreamingObject = FindAndCacheLevelStreamingObject( Combo.Level, Combo.LevelName );
		ActivateLevel( LevelStreamingObject );
	}
	if (bUnloadAllOtherLevels)
	{
		// iterate through currently streamed in levels and see if they are in the list to be loaded
		for (INT LevelIndex = 0; LevelIndex < GWorld->GetWorldInfo()->StreamingLevels.Num(); LevelIndex++)
		{
			ULevelStreaming *StreamingLevel = GWorld->GetWorldInfo()->StreamingLevels(LevelIndex);
			if (StreamingLevel != NULL)
			{
				UBOOL bShouldBeLoaded = FALSE;
				for (INT Idx = 0; Idx < Levels.Num(); Idx++)
				{
					if (StreamingLevel == Levels(Idx).Level || StreamingLevel->PackageName == Levels(Idx).LevelName)
					{
						bShouldBeLoaded = TRUE;
						break;
					}
				}
				// if not supposed to be loaded then mark it as such
				if (!bShouldBeLoaded)
				{
					StreamingLevel->bShouldBeLoaded = FALSE;
					StreamingLevel->bShouldBeVisible = FALSE;
					// notify players of change
					for (AController* Controller = GWorld->GetWorldInfo()->ControllerList; Controller != NULL; Controller = Controller->NextController)
					{
						APlayerController* PlayerController = Controller->GetAPlayerController();
						if (PlayerController != NULL)
						{
							debugf( TEXT("Activated %s %i %i %i"), *StreamingLevel->PackageName.ToString(), StreamingLevel->bShouldBeLoaded,
																	StreamingLevel->bShouldBeVisible, StreamingLevel->bShouldBlockOnLoad );

							PlayerController->eventLevelStreamingStatusChanged( StreamingLevel, StreamingLevel->bShouldBeLoaded,
																				StreamingLevel->bShouldBeVisible, StreamingLevel->bShouldBlockOnLoad );
						}
					}
				}
			}
		}
	}
}


void USeqAct_MultiLevelStreaming::UpdateStatus()
{
	bStatusIsOk = TRUE;
	for( INT LevelIndex=0; LevelIndex < Levels.Num() && bStatusIsOk; LevelIndex++ )
	{
		FLevelStreamingNameCombo& Combo = Levels(LevelIndex);
		// if both are set and the name does not match
		if (Combo.Level != NULL && Combo.LevelName != NAME_None && Combo.Level->PackageName != Combo.LevelName)
		{
			// clear the object ref assuming the name is the valid one
			Combo.Level = NULL;
		}

		// NOTE: In UpdateStatus we don't want to be holding on to the streaming level reference since that would
		//   create a cross-level object reference in the editor, so we only cache to a temporary
		ULevelStreaming* FoundStreamingLevel = Combo.Level;
		bStatusIsOk = bStatusIsOk && (FindAndCacheLevelStreamingObject( FoundStreamingLevel, Combo.LevelName ) != NULL);
	}
}

void USeqAct_MultiLevelStreaming::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;
	if (PropertyThatChanged != NULL && (PropertyThatChanged->GetFName() == FName(TEXT("Levels")) || PropertyThatChanged->GetFName() == FName(TEXT("LevelName"))))
	{
		UpdateStatus();
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}


/**
 * Called from parent sequence via ExecuteActiveOps, return
 * TRUE to indicate this action has completed.
 */
UBOOL USeqAct_MultiLevelStreaming::UpdateOp(FLOAT DeltaTime)
{
	UBOOL bIsOperationFinished = TRUE;
	for( INT LevelIndex=0; LevelIndex<Levels.Num(); LevelIndex++ )
	{
		FLevelStreamingNameCombo& Combo = Levels(LevelIndex);
		if( UpdateLevel( Combo.Level ) == FALSE )
		{
			bIsOperationFinished = FALSE;
			break;
		}
	}
	return bIsOperationFinished;
}

void USeqAct_LevelVisibility::Activated()
{
	USequenceOp::Activated(); // Required for triggering Kismet visual debugger breakpoints

	ULevelStreaming* LevelStreamingObject = FindAndCacheLevelStreamingObject( Level, LevelName );

	if( LevelStreamingObject != NULL )
	{
		// Make visible.
		if( InputLinks(0).bHasImpulse )
		{
			debugfSuppressed( NAME_DevStreaming, TEXT("Making level %s (%s) visible."), *LevelStreamingObject->GetName(), *LevelStreamingObject->PackageName.ToString() );
			LevelStreamingObject->bShouldBeVisible	= TRUE;
			// We also need to make sure that the level gets loaded.
			LevelStreamingObject->bShouldBeLoaded	= TRUE;
		}
		// Hide.
		else if( InputLinks(1).bHasImpulse )
		{
			debugfSuppressed( NAME_DevStreaming, TEXT("Hiding level %s (%s)."), *LevelStreamingObject->GetName(), *LevelStreamingObject->PackageName.ToString() );
			LevelStreamingObject->bShouldBeVisible	= FALSE;
		}

		// Notify players of the change.
		for( AController* Controller=GWorld->GetWorldInfo()->ControllerList; Controller!=NULL; Controller=Controller->NextController )
		{
			APlayerController* PlayerController = Controller->GetAPlayerController();
			if (PlayerController != NULL)
			{

				debugf(TEXT("Activated %s %i %i %i"),
							*LevelStreamingObject->PackageName.ToString(),
							LevelStreamingObject->bShouldBeLoaded,
							LevelStreamingObject->bShouldBeVisible,
							LevelStreamingObject->bShouldBlockOnLoad );



				PlayerController->eventLevelStreamingStatusChanged(
					LevelStreamingObject,
					LevelStreamingObject->bShouldBeLoaded,
					LevelStreamingObject->bShouldBeVisible,
					LevelStreamingObject->bShouldBlockOnLoad);
			}
		}
	}
	else
	{
		KISMET_WARN(TEXT("Failed to find streaming level object, LevelName: '%s'"),*LevelName.ToString());
	}
}

void USeqAct_LevelVisibility::UpdateStatus()
{
	// if both are set and the name does not match
	if (Level != NULL && LevelName != NAME_None && Level->PackageName != LevelName)
	{
		// clear the object ref assuming the name is the valid one
		Level = NULL;
	}

	// NOTE: In UpdateStatus we don't want to be holding on to the streaming level reference since that would
	//   create a cross-level object reference in the editor, so we only cache to a temporary
	ULevelStreaming* FoundStreamingLevel = Level;
	bStatusIsOk = FindAndCacheLevelStreamingObject(FoundStreamingLevel,LevelName) != NULL;
}

void USeqAct_LevelVisibility::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;
	if (PropertyThatChanged != NULL && (PropertyThatChanged->GetFName() == FName(TEXT("Level")) || PropertyThatChanged->GetFName() == FName(TEXT("LevelName"))))
	{
		UpdateStatus();
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

/**
 * Called from parent sequence via ExecuteActiveOps, return
 * TRUE to indicate this action has completed.
 */
UBOOL USeqAct_LevelVisibility::UpdateOp(FLOAT DeltaTime)
{
	// To avoid confusion.
	ULevelStreaming* LevelStreamingObject = Level;

	if( LevelStreamingObject == NULL )
	{
		// No level streaming object associated with this sequence.
		return TRUE;
	}
	else
	if( LevelStreamingObject->bIsVisible == LevelStreamingObject->bShouldBeVisible )
	{
		// Status matches so we're done.
		return TRUE;
	}

	// Toggling visibility in progress.
	return FALSE;
}
