#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineInterpolationClasses.h"

IMPLEMENT_CLASS(UPlayer);
IMPLEMENT_CLASS(ULocalPlayer);

#if UE3_RETAIL_TD && PLATFORM_32BITS
static_assert(sizeof(UPlayer) == 0x60);
static_assert(offsetof(UPlayer, Actor) == 0x40);
#endif

UBOOL GShouldLogOutAFrameOfSkelCompTick = FALSE;
UBOOL GShouldLogOutAFrameOfIsOverlapping = FALSE;

#if !UE3_RETAIL_TD
extern UBOOL GShouldLogOutAFrameOfLightEnvTick;
extern UBOOL GShouldLogOutAFrameOfMoveActor;
extern UBOOL GShouldLogOutAFrameOfPhysAssetBoundsUpdate;
extern UBOOL GShouldLogOutAFrameOfComponentUpdates;
extern UBOOL GShouldLogOutAFrameOfSkelCompLODs;
extern UBOOL GShouldLogOutAFrameOfSkelMeshLODs;
extern UBOOL GShouldLogOutAFrameOfFaceFXBones;
extern UBOOL GShouldLogOutAFrameOfFaceFXDebug;
extern UBOOL GShouldTraceFaceFX;
extern UBOOL GShouldTraceOutAFrameOfPain;
#endif

UBOOL UPlayer::Exec(const TCHAR* Cmd,FOutputDevice& Ar)
{
	if(Actor)
	{
		// Since UGameViewportClient calls Exec on UWorld, we only need to explicitly
		// call UWorld::Exec if we either have a null GEngine or a null ViewportClient
		UBOOL bWorldNeedsExec = GEngine == NULL || Cast<ULocalPlayer>(this) == NULL || static_cast<ULocalPlayer*>(this)->ViewportClient == NULL;
		if( bWorldNeedsExec && GWorld->Exec(Cmd,Ar) )
		{
			return TRUE;
		}
		else if( Actor->PlayerInput && Actor->PlayerInput->ScriptConsoleExec(Cmd,Ar,Actor->Pawn) )
		{
			return TRUE;
		}
		else if( Actor->ScriptConsoleExec(Cmd,Ar,Actor->Pawn) )
		{
			return TRUE;
		}
		else if( Actor->Pawn )
		{
			if( Actor->Pawn->ScriptConsoleExec(Cmd,Ar,Actor->Pawn) )
			{
				return TRUE;
			}
			else if( Actor->Pawn->InvManager && Actor->Pawn->InvManager->ScriptConsoleExec(Cmd,Ar,Actor->Pawn) )
			{
				return TRUE;
			}
			else if( Actor->Pawn->Weapon && Actor->Pawn->Weapon->ScriptConsoleExec(Cmd,Ar,Actor->Pawn) )
			{
				return TRUE;
			}
		}
		if( Actor->myHUD && Actor->myHUD->ScriptConsoleExec(Cmd,Ar,Actor->Pawn) )
		{
			return TRUE;
		}
		else if( GWorld->GetGameInfo() && GWorld->GetGameInfo()->ScriptConsoleExec(Cmd,Ar,Actor->Pawn) )
		{
			return TRUE;
		}
		else if( Actor->CheatManager && Actor->CheatManager->ScriptConsoleExec(Cmd,Ar,Actor->Pawn) )
		{
			return TRUE;
		}
#if !UE3_RETAIL_TD
		else
		{
			// allow Interactions to have exec functions
			for(INT InteractionIndex = 0;InteractionIndex < Actor->Interactions.Num();InteractionIndex++)
			{
				if (Actor->Interactions(InteractionIndex))
				{
					if (Actor->Interactions(InteractionIndex)->ScriptConsoleExec(Cmd, Ar, Actor->Pawn))
					{
						return TRUE;
					}
				}
			}
			return FALSE;
		}
#endif
	}
	return FALSE;
}


/**
 * Dynamically assign Controller to Player and set viewport.
 *
 * @param    PC - new player controller to assign to player
 **/
void UPlayer::SwitchController(class APlayerController* PC)
{
	// Detach old player.
	if( this->Actor )
	{
		this->Actor->Player = NULL;
	}

	// Set the viewport.
	PC->Player = this;
	this->Actor = PC;
}

UBOOL SetOverrideView(const TCHAR* InCmd)
{
	const TCHAR*& Cmd = InCmd;

	FString x = ParseToken(Cmd, 0);
	FString y = ParseToken(Cmd, 0);
	FString z = ParseToken(Cmd, 0);
	FString wx = ParseToken(Cmd, 0);
	FString wy = ParseToken(Cmd, 0);
	FString wz = ParseToken(Cmd, 0);

	if(x.IsEmpty() || y.IsEmpty() || z.IsEmpty() || wx.IsEmpty() || wy.IsEmpty() || wz.IsEmpty())
	{
		return FALSE;
	}

	ULocalPlayer::OverrideLocation.X = appAtof(*x);
	ULocalPlayer::OverrideLocation.Y = appAtof(*y);
	ULocalPlayer::OverrideLocation.Z = appAtof(*z);

	ULocalPlayer::OverrideRotation.Pitch = appAtoi(*wx);
	ULocalPlayer::OverrideRotation.Yaw   = appAtoi(*wy);
	ULocalPlayer::OverrideRotation.Roll  = appAtoi(*wz);

	return TRUE;
}

//
//	ULocalPlayer::Exec
//

UBOOL ULocalPlayer::Exec(const TCHAR* Cmd,FOutputDevice& Ar)
{
	// Create a pending Note actor (only in PIE)
	if( ParseCommand(&Cmd,TEXT("DN")) )
	{
#if !FINAL_RELEASE
		if( GIsEditor && Actor
#if UE3_RETAIL_TD
			&& Actor->Pawn
#endif
			)
		{
			FString Comment = FString(Cmd);
			INT NewNoteIndex = GEngine->PendingDroppedNotes.AddZeroed();
			FDropNoteInfo& NewNote = GEngine->PendingDroppedNotes(NewNoteIndex);


			NewNote.Location = Actor->Pawn ? Actor->Pawn->Location : Actor->Location;

			NewNote.Rotation = Actor->Rotation;
			NewNote.Comment = Comment;
#if !UE3_RETAIL_TD
			debugf(TEXT("Note Dropped: (%3.2f,%3.2f,%3.2f) - '%s'"), NewNote.Location.X, NewNote.Location.Y, NewNote.Location.Z, *NewNote.Comment);
#endif
		}
#endif // !FINAL_RELEASE
		return TRUE;
	}


// NOTE: all of these can probably be #if !FINAL_RELEASE out

    // This will show all of the SkeletalMeshComponents that were ticked for one frame
	else if( ParseCommand(&Cmd,TEXT("SHOWSKELCOMPTICKTIME")) )
	{
		GShouldLogOutAFrameOfSkelCompTick = TRUE;
		return TRUE;
	}
#if !UE3_RETAIL_TD
	else if( ParseCommand(&Cmd,TEXT("SHOWLIGHTENVS")) )
	{
		GShouldLogOutAFrameOfLightEnvTick = TRUE;
		return TRUE;
	}
#endif
	// This will show all IsOverlapping calls for one frame
	else if( ParseCommand(&Cmd,TEXT("SHOWISOVERLAPPING")) )
	{
		GShouldLogOutAFrameOfIsOverlapping = TRUE;
		return TRUE;
	}
#if !UE3_RETAIL_TD
	// This will list all awake rigid bodies
	else if( ParseCommand(&Cmd,TEXT("LISTAWAKEBODIES")) )
	{
		ListAwakeRigidBodies(TRUE);
		return TRUE;
	}
	// This will list all simulating rigid bodies
	else if( ParseCommand(&Cmd,TEXT("LISTSIMBODIES")) )
	{
		ListAwakeRigidBodies(FALSE);
		return TRUE;
	}
	// Allow crowds to be toggled on and off.
	else if( ParseCommand(&Cmd, TEXT("TOGGLECROWDS")) )
	{
		GWorld->bDisableCrowds = !GWorld->bDisableCrowds;
		return TRUE;
	}
	else if( ParseCommand(&Cmd, TEXT("MOVEACTORTIMES")) )
	{
		GShouldLogOutAFrameOfMoveActor = TRUE;
		return TRUE;
	}
	else if( ParseCommand(&Cmd, TEXT("PHYSASSETBOUNDS")) )
	{
		GShouldLogOutAFrameOfPhysAssetBoundsUpdate = TRUE;
		return TRUE;
	}
	else if( ParseCommand(&Cmd, TEXT("FRAMECOMPUPDATES")) )
	{
		GShouldLogOutAFrameOfComponentUpdates = TRUE;
		return TRUE;
	}
	else if( ParseCommand(&Cmd, TEXT("FRAMEOFPAIN")) )
	{
		GShouldTraceOutAFrameOfPain = TRUE;
		return TRUE;
	}
	else if( ParseCommand(&Cmd, TEXT("SHOWSKELCOMPLODS")) )
	{
		GShouldLogOutAFrameOfSkelCompLODs = TRUE;
		return TRUE;
	}
	else if( ParseCommand(&Cmd, TEXT("SHOWSKELMESHLODS")) )
	{
		debugf(TEXT("============================================================"));
		debugf(TEXT("Verifying SkeleltalMesh : STARTING"));
		debugf(TEXT("============================================================"));

		GShouldLogOutAFrameOfSkelMeshLODs = TRUE;
		return TRUE;
	}
	else if ( ParseCommand(&Cmd, TEXT("SHOWFACEFXBONES")) )
	{
		debugf(TEXT("============================================================"));
		debugf(TEXT("Verifying FaceFX Bones of SkeletalMeshComp : STARTING"));
		debugf(TEXT("============================================================"));

		GShouldLogOutAFrameOfFaceFXBones = TRUE;
		return TRUE;
	}
	else if ( ParseCommand(&Cmd, TEXT("SHOWFACEFXDEBUG")) )
	{
		debugf(TEXT("============================================================"));

		GShouldLogOutAFrameOfFaceFXDebug = TRUE;
		return TRUE;
	}
	else if ( ParseCommand(&Cmd, TEXT("TRACEFACEFX")) )
	{
		GShouldTraceFaceFX = TRUE;
		return TRUE;
	}
#endif
	else if( ParseCommand(&Cmd,TEXT("LISTSKELMESHES")) )
	{
		// Iterate over all skeletal mesh components and create mapping from skeletal mesh to instance.
		TMultiMap<USkeletalMesh*,USkeletalMeshComponent*> SkeletalMeshToInstancesMultiMap;
		for( TObjectIterator<USkeletalMeshComponent> It; It; ++It )
		{
			USkeletalMeshComponent* SkeletalMeshComponent = *It;
			USkeletalMesh* SkeletalMesh = SkeletalMeshComponent->SkeletalMesh;

			if( !SkeletalMeshComponent->IsTemplate() )
			{
				SkeletalMeshToInstancesMultiMap.Add( SkeletalMesh, SkeletalMeshComponent );
			}
		}

		// Retrieve player location for distance checks.
		FVector PlayerLocation = FVector(0,0,0);
		if( Actor && Actor->Pawn )
		{
			PlayerLocation = Actor->Pawn->Location;
		}

		// Iterate over multi-map and dump information sorted by skeletal mesh.
		for( TObjectIterator<USkeletalMesh> It; It; ++It )
		{
			// Look up array of instances associated with this key/ skeletal mesh.
			USkeletalMesh* SkeletalMesh = *It;
			TArray<USkeletalMeshComponent*> SkeletalMeshComponents;
			SkeletalMeshToInstancesMultiMap.MultiFind( SkeletalMesh, SkeletalMeshComponents );

			if( SkeletalMesh && SkeletalMeshComponents.Num() )
			{
				// Dump information about skeletal mesh.
				check(SkeletalMesh->LODModels.Num());
				debugf(TEXT("%5i Vertices for LOD 0 of %s"),SkeletalMesh->LODModels(0).NumVertices,*SkeletalMesh->GetFullName());

				// Dump all instances.
				for( INT InstanceIndex=0; InstanceIndex<SkeletalMeshComponents.Num(); InstanceIndex++ )
				{
					USkeletalMeshComponent* SkeletalMeshComponent = SkeletalMeshComponents(InstanceIndex);
					FLOAT TimeSinceLastRender = GWorld->GetTimeSeconds() - SkeletalMeshComponent->LastRenderTime;

					debugf(TEXT("%s%2i  Component    : %s"),
						(TimeSinceLastRender > 0.5) ? TEXT(" ") : TEXT("*"),
						InstanceIndex,
						*SkeletalMeshComponent->GetFullName() );
					if( SkeletalMeshComponent->GetOwner() )
					{
						debugf(TEXT("     Owner        : %s"),*SkeletalMeshComponent->GetOwner()->GetFullName());
					}
					debugf(TEXT("     LastRender   : %f"), TimeSinceLastRender);
					debugf(TEXT("     CullDistance : %f   Distance: %f   Location: (%7.1f,%7.1f,%7.1f)"),
						SkeletalMeshComponent->CachedMaxDrawDistance,
						FDist( PlayerLocation, SkeletalMeshComponent->Bounds.Origin ),
						SkeletalMeshComponent->Bounds.Origin.X,
						SkeletalMeshComponent->Bounds.Origin.Y,
						SkeletalMeshComponent->Bounds.Origin.Z );
				}
			}
		}
		return TRUE;
	}
	else if ( ParseCommand(&Cmd,TEXT("LISTPAWNCOMPONENTS")) )
	{
		for (APawn *Pawn = GWorld->GetWorldInfo()->PawnList; Pawn != NULL; Pawn = Pawn->NextPawn)
		{
			const FString CollisionName = Pawn->CollisionComponent ? Pawn->CollisionComponent->GetName() : FName(NAME_None).ToString();
			debugf(TEXT("Components for pawn: %s (collision component: %s)"), *Pawn->GetName(), *CollisionName);
			for (INT CompIdx = 0; CompIdx < Pawn->Components.Num(); CompIdx++)
			{
				UActorComponent *Comp = Pawn->Components(CompIdx);
				if (Comp != NULL)
				{
					debugf(TEXT("  %d: %s"),CompIdx,*Comp->GetName());
				}
			}
		}
		return TRUE;
	}
	else if( ParseCommand(&Cmd,TEXT("EXEC")) )
	{
		TCHAR Filename[512];
		if( ParseToken( Cmd, Filename, ARRAY_COUNT(Filename), 0 ) )
		{
			ExecMacro( Filename, Ar );
		}
		return TRUE;
	}
#if !UE3_RETAIL_TD
	else if( ParseCommand(&Cmd,TEXT("RESETRHI")) )
	{
		if (GAllowFullRHIReset )
		{
			// Flush rendering commands as RT is accessing GIsCurrentlyPrecaching
			FlushRenderingCommands();

			// list of resources to restore
			TArray<FRenderResource*> StoredResourceList;

			// clean up the ES2 Resources held onto outside of resourcelist
	#if WITH_ES2_RHI
			void ClearES2PendingResources();
			ClearES2PendingResources();
	#endif

			for(TLinkedList<FRenderResource*>::TIterator ResourceIt(FRenderResource::GetResourceList());ResourceIt;ResourceIt.Next())
			{
				StoredResourceList.AddItem( *ResourceIt );
			}
			for( INT ResourceIter = 0; ResourceIter < StoredResourceList.Num(); ResourceIter++ )
			{
				StoredResourceList( ResourceIter )->ReleaseResource();
			}
			debugf(TEXT("Freed %d GPU Resources"), StoredResourceList.Num());

			for( INT ResourceIter = 0; ResourceIter < StoredResourceList.Num(); ResourceIter++ )
			{
				StoredResourceList( ResourceIter )->InitResource();
			}
			debugf(TEXT("Restored %d GPU Resources"), StoredResourceList.Num());
			StoredResourceList.Empty();
		}
		return TRUE;
	}
#endif
	else if( ParseCommand(&Cmd,TEXT("TOGGLEDRAWEVENTS")) )
	{
#if UE3_RETAIL_TD
		GEmitDrawEvents = !GEmitDrawEvents;
#elif XBOX && !_DEBUG
		debugf(TEXT("Draw events are automatically enabled on Xbox 360 in Release when PIX is attached; no need to use TOGGLEDRAWEVENTS"));
#else
		if( GEmitDrawEvents )
		{
			GEmitDrawEvents = FALSE;
			warnf(TEXT("Draw events are now DISABLED"));
		}
		else
		{
			GEmitDrawEvents = TRUE;
			warnf(TEXT("Draw events are now ENABLED"));
		}
#endif
		return TRUE;
	}
	else if( ParseCommand(&Cmd,TEXT("TOGGLESTREAMINGVOLUMES")) )
	{
		if (ParseCommand(&Cmd, TEXT("ON")))
		{
			GWorld->DelayStreamingVolumeUpdates( 0 );
		}
		else if (ParseCommand(&Cmd, TEXT("OFF")))
		{
			GWorld->DelayStreamingVolumeUpdates( INDEX_NONE );
		}
		else
		{
			if( GWorld->StreamingVolumeUpdateDelay == INDEX_NONE )
			{
				GWorld->DelayStreamingVolumeUpdates( 0 );
			}
			else
			{
				GWorld->DelayStreamingVolumeUpdates( INDEX_NONE );
			}
		}
		return TRUE;
	}
	else if( ParseCommand(&Cmd,TEXT("PUSHVIEW")) )
	{
		if (ParseCommand(&Cmd, TEXT("START")))
		{
			bOverrideView = TRUE;
		}
		else if (ParseCommand(&Cmd, TEXT("STOP")))
		{
			bOverrideView = FALSE;
		}
		else if (ParseCommand(&Cmd, TEXT("SYNC")))
		{
			if (bOverrideView)
			{
				// @todo: with PIE, this maybe be the wrong PlayWorld!
				GWorld->FarMoveActor(Actor->Pawn ? (AActor*)Actor->Pawn : Actor, OverrideLocation, FALSE, TRUE, TRUE);
				Actor->SetRotation(OverrideRotation);
			}
		}
		else
		{
			SetOverrideView(Cmd);
		}
		return TRUE;
	}
#if !UE3_RETAIL_TD
#if !FINAL_RELEASE
	else if( ParseCommand(&Cmd,TEXT("FreezeAt")) )
	{
		// e.g. FreezeAt 2819.5520 416.2633 75.1500 65378 -25879 0
		static IConsoleVariable* RenderTimeFrozenVar = GConsoleManager->FindConsoleVariable(TEXT("RenderTimeFrozen"));
		static IConsoleVariable* FreezeAtPositionVar = GConsoleManager->FindConsoleVariable(TEXT("FreezeAtPosition"));

		FString StartFreezeAtPosition;

		UBOOL bShowHelp = FALSE;

		if(ParseCommand(&Cmd, TEXT("?")))
		{
			bShowHelp = TRUE;
		}
		else if(*Cmd == 0)
		{
			// toggle on / off
			if(bOverrideView)
			{
				// stop
				bOverrideView = FALSE;
				RenderTimeFrozenVar->Set(0);

				// deactivated as pausing right at startup doesn't work
//				Exec(TEXT("Pause"), *GLog);

				Ar.Logf(TEXT("View and time is no longer frozen."));
			}
			else
			{
				// start
				StartFreezeAtPosition = *FreezeAtPositionVar->GetString();

				if(StartFreezeAtPosition.IsEmpty())
				{
					bShowHelp = TRUE;
				}
			}
		}
		else if(ParseCommand(&Cmd, TEXT("Here")))
		{
			if(bOverrideView)
			{
				Ar.Logf(TEXT("View is currently frozen at \"%s\""), *FreezeAtPositionVar->GetString());
			}
			else
			{
				// print out current pos
				FVector ViewLocation = FVector(0.0f, 0.0f, 0.0f);
				FRotator ViewRotation = FRotator(0, 0, 0);

				Actor->eventGetPlayerViewPoint(ViewLocation, ViewRotation);

				StartFreezeAtPosition = FString::Printf(
					TEXT("%g %g %g %d %d %d"),
					ViewLocation.X, ViewLocation.Y, ViewLocation.Z,
					ViewRotation.Pitch, ViewRotation.Yaw, ViewRotation.Roll);

				Ar.Logf(TEXT("\"FreezeAtPosition = %s\"    was copied to the clipboard"), *StartFreezeAtPosition);
				Ar.Logf(TEXT("This line can be put into the file ConsoleVariables.ini to get frozen on startup."), *StartFreezeAtPosition);

				appClipboardCopy(*(FString(TEXT("FreezeAtPosition = ")) + StartFreezeAtPosition));

				FreezeAtPositionVar->Set(*StartFreezeAtPosition);
			}
		}
		else
		{
			// See if the "FreezeAt <location_x> <location_y> <location_z> <orientation_x> <orientation_y> <orientation_z>" syntax was used
			FString FreezeAtParams = FString::Printf(TEXT("%s"), Cmd);
			if (!ParseToken(Cmd, 0).IsEmpty()		// x
				&& !ParseToken(Cmd, 0).IsEmpty()	// y
				&& !ParseToken(Cmd, 0).IsEmpty()	// z
				&& !ParseToken(Cmd, 0).IsEmpty()	// wx
				&& !ParseToken(Cmd, 0).IsEmpty()	// wy
				&& !ParseToken(Cmd, 0).IsEmpty())	// wz
			{
				StartFreezeAtPosition = FreezeAtParams;
				FreezeAtPositionVar->Set(*StartFreezeAtPosition);
			}
		}

		if(bShowHelp)
		{
			Ar.Logf(TEXT("This console command allows to lock the camera in order to provide more deterministic render profiling.\n"));
			Ar.Logf(TEXT("The view position and rotation is stored in the console variable \"FreezeAtPosition\"."));
			Ar.Logf(TEXT("\"FreezeAt\" without parameters toggle between frozen and not frozen."));
			Ar.Logf(TEXT("\"FreezeAt here\" returns the current position to allow to come back to this position.\n"));
			Ar.Logf(TEXT("\"FreezeAt x y z wx wy wz\" directly freezes at the given position.\n"));
			Ar.Logf(TEXT("See also \"FreezeAtPosition\" CONSOLE variable help.\n"));
			Ar.Logf(TEXT("See also \"RenderTimeFrozen\" CONSOLE variable help (this console variable is modified).\n"));
			Ar.Logf(TEXT("Examples:\n"));
			Ar.Logf(TEXT(" FreezeAt\n"));
			Ar.Logf(TEXT(" FreezeAt here\n"));
			Ar.Logf(TEXT(" FreezeAt 2819.5520 416.2633 75.1500 65378 -25879 0"));
		}

		if(!StartFreezeAtPosition.IsEmpty())
		{
			// start
			if(SetOverrideView(*StartFreezeAtPosition))
			{
				bOverrideView = TRUE;
				RenderTimeFrozenVar->Set(1);

				// deactivated as pausing right at startup doesn't work
//				Exec(TEXT("Pause"), *GLog);

				Ar.Logf(TEXT("View and time is now frozen at the position at \"%s\""), *StartFreezeAtPosition);
				Ar.Logf(TEXT("Use \"FreezeAt\" to toggle the feature on/off."));
			}
		}

		return TRUE;
	}
#endif
#endif
	else if (ParseCommand(&Cmd, TEXT("CANCELMATINEE")))
	{
		UBOOL bMatineeSkipped = FALSE;

		// allow optional parameter for initial time in the matinee that this won't work (ie,
		// 'cancelmatinee 5' won't do anything in the first 5 seconds of the matinee)
		FLOAT InitialNoSkipTime = appAtof(Cmd);

		// is the player in cinematic mode?
		if (Actor->bCinematicMode)
		{
			// if so, look for all active matinees that has this Player in a director group
			for (TObjectIterator<USeqAct_Interp> It; It; ++It)
			{

				if (It->bIsPlaying && It->bIsSkippable && (It->bClientSideOnly || GWorld->IsServer()))
				{
					for (INT GroupIndex = 0; GroupIndex < It->GroupInst.Num(); GroupIndex++)
					{
						// is the PC the group actor?
						if (It->GroupInst(GroupIndex)->GetGroupActor() == Actor)
						{
							const FLOAT RightBeforeEndTime = 0.1f;
							// End at the last evaluable frame of the Matinee.
							if ((It->Position < It->InterpData->InterpLength - RightBeforeEndTime) &&
								(It->Position >= InitialNoSkipTime))
							{
									It->SetPosition(It->InterpData->InterpLength - RightBeforeEndTime, TRUE);

								GCallbackEvent->Send(CALLBACK_MatineeCanceled, *It);

								bMatineeSkipped = TRUE;

								extern FLOAT HACK_DelayAfterSkip;
								HACK_DelayAfterSkip = 2.0f;
							}
						}
					}
				}
			}

			if(bMatineeSkipped && GWorld && GWorld->GetGameInfo())
			{
				GWorld->GetGameInfo()->eventMatineeCancelled();
			}
		}
		return TRUE;
	}
	else if(ViewportClient && ViewportClient->Exec(Cmd,Ar))
	{
		return TRUE;
	}
	else if ( Super::Exec( Cmd, Ar ) )
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

void ULocalPlayer::ExecMacro( const TCHAR* Filename, FOutputDevice& Ar )
{
	// make sure Binaries is specified in the filename
	FString FixedFilename;
	if (!appStristr(Filename, TEXT("Binaries")))
	{
		#if UE3_RETAIL_TD
		FixedFilename = FString(TEXT("..\\Binaries\\")) + Filename;
#else
		FixedFilename = FString(TEXT("..\\..\\Binaries\\")) + Filename;
#endif
		Filename = *FixedFilename;
	}

	FString Text;
	if (appLoadFileToString(Text, Filename))
	{
		debugf(TEXT("Execing %s"), Filename);
		const TCHAR* Data = *Text;
		FString Line;
		while( ParseLine(&Data, Line) )
		{
			Exec(*Line, Ar);
		}
	}
	else
	{
		Ar.Logf( NAME_ExecWarning, LocalizeSecure(LocalizeError("FileNotFound",TEXT("Core")), Filename) );
	}
}

#if UE3_RETAIL_TD
namespace
{
	struct FPlayerNative
	{
		const TCHAR* Name;
		Native Function;
	};

	template <SIZE_T Count>
	const Native* FindNative(const TCHAR* Name, const FPlayerNative (&Entries)[Count])
	{
		for (const FPlayerNative& Entry : Entries)
		{
			if (appStrcmp(Name, Entry.Name) == 0)
			{
				return &Entry.Function;
			}
		}
		return NULL;
	}

	const Native* FindLocalPlayerNative(const TCHAR* Name)
	{
		static const FPlayerNative Entries[] =
		{
			{TEXT("intULocalPlayerexecTouchPlayerPostProcessChain"), static_cast<Native>(&ULocalPlayer::execTouchPlayerPostProcessChain)},
			{TEXT("intULocalPlayerexecGetPostProcessChain"), static_cast<Native>(&ULocalPlayer::execGetPostProcessChain)},
			{TEXT("intULocalPlayerexecRemoveAllPostProcessingChains"), static_cast<Native>(&ULocalPlayer::execRemoveAllPostProcessingChains)},
			{TEXT("intULocalPlayerexecRemovePostProcessingChain"), static_cast<Native>(&ULocalPlayer::execRemovePostProcessingChain)},
			{TEXT("intULocalPlayerexecInsertPostProcessingChain"), static_cast<Native>(&ULocalPlayer::execInsertPostProcessingChain)},
			{TEXT("intULocalPlayerexecGetActorVisibility"), static_cast<Native>(&ULocalPlayer::execGetActorVisibility)},
			{TEXT("intULocalPlayerexecSendSplitJoin"), static_cast<Native>(&ULocalPlayer::execSendSplitJoin)},
			{TEXT("intULocalPlayerexecSpawnPlayActor"), static_cast<Native>(&ULocalPlayer::execSpawnPlayActor)},
		};
		return FindNative(Name, Entries);
	}

	const Native* FindPlayerNative(const TCHAR* Name)
	{
		static const FPlayerNative Entries[] =
		{
			{TEXT("intUPlayerexecSwitchController"), static_cast<Native>(&UPlayer::execSwitchController)},
		};
		return FindNative(Name, Entries);
	}
}

void InitializeRetailPlayerRegistrant(INT& Lookup)
{
	UPlayer::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindPlayerNative);
}

void InitializeRetailLocalPlayerRegistrant(INT& Lookup)
{
	ULocalPlayer::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindLocalPlayerNative);
}
#endif
