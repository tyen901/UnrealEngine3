/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnNet.h"
#include "EngineSequenceClassesProfile.h"
#include "DemoRecording.h"
#include "EngineAIClasses.h"

#if UE3_RETAIL_NATIVE_LOOKUP
namespace UE3::RetailEngine
{
void FinishMusicForLevelTransition(AWorldInfo* WorldInfo);
}

void UWorld::CleanUpBeforeLevelTransition()
{
	for (INT Index = 0; Index < PersistentLevel->Actors.Num(); ++Index)
	{
		AActor* Actor = PersistentLevel->Actors(Index);
		if (Actor && Actor->bKillDuringLevelTransition)
		{
			DestroyActor(Actor);
		}
	}

	UE3::RetailEngine::FinishMusicForLevelTransition(GetWorldInfo());
}
#endif

//
// Spawn a brush.
//
ABrush* UWorld::SpawnBrush()
{
	ABrush* Result = (ABrush*)SpawnActor( ABrush::StaticClass() );
	check(Result);
	return Result;
}

/**
 * Wrapper for DestroyActor() that should be called in the editor.
 *
 * @param	bShouldModifyLevel		If TRUE, Modify() the level before removing the actor.
 */
UBOOL UWorld::EditorDestroyActor( AActor* ThisActor, UBOOL bShouldModifyLevel )
{
	check(ThisActor);
	check(ThisActor->IsValid());

	if ( ThisActor->IsA(ANavigationPoint::StaticClass()) )
	{
		if ( GetWorldInfo()->bPathsRebuilt )
		{
			debugf(TEXT("EditorDestroyActor Clear paths rebuilt"));
		}
		GetWorldInfo()->bPathsRebuilt = FALSE;
	}

#if USE_MASSIVE_LOD && !UE3_RETAIL_NATIVE_LOOKUP
	// request a reattach later (this is used with LOD parenting so that if we delete a parent, the children will be 
	// reattached properly back into the octree since a frame later the replacement primitive will be definitely NULL)
	// and by delaying it this way, if 1000 actors are deleted, it only reattaches once, and GC can heppen to make
	// sure the ReplacementPrimtive pointer is NULLed out (which the render thread needs to know that it shouldn't
	// be parented)
	if (bEditorHasMassiveLOD)
	{
		GEngine->bHasPendingGlobalReattach = TRUE;
	}
#endif

	return DestroyActor( ThisActor, FALSE, bShouldModifyLevel );
}

/**
 * Removes the actor from its level's actor list and generally cleans up the engine's internal state.
 * What this function does not do, but is handled via garbage collection instead, is remove references
 * to this actor from all other actors, and kill the actor's resources.  This function is set up so that
 * no problems occur even if the actor is being destroyed inside its recursion stack.
 *
 * @param	ThisActor				Actor to remove.
 * @param	bNetForce				[opt] Ignored unless called during play.  Default is FALSE.
 * @param	bShouldModifyLevel		[opt] If TRUE, Modify() the level before removing the actor.  Default is TRUE.
 * @return							TRUE if destroy, FALSE if actor couldn't be destroyed.
 */
UBOOL UWorld::DestroyActor( AActor* ThisActor, UBOOL bNetForce, UBOOL bShouldModifyLevel )
{
	check(ThisActor);
	check(ThisActor->IsValid());

#if !FINAL_RELEASE && !UE3_RETAIL_TD
	// Check to see if this move is illegal during this tick group
	if (InTick && TickGroup == TG_DuringAsyncWork && ThisActor->bBlockActors)
	{
		debugf(NAME_Error,TEXT("Can't destroy collidable actor (%s) during async work!"),*ThisActor->GetName());
	}
#endif

	// In-game deletion rules.
	if( HasBegunPlay() )
	{
		// Can't kill bStatic and bNoDelete actors during play.
		if( ThisActor->IsStatic() || ThisActor->bNoDelete )
		{
			return FALSE;
		}

		// If already on list to be deleted, pretend the call was successful.
		if( ThisActor->bDeleteMe )
		{
			return TRUE;
		}

		// Can't kill if wrong role.
		if( ThisActor->Role!=ROLE_Authority && !bNetForce && !ThisActor->bNetTemporary )
		{
			return FALSE;
		}

		// Don't destroy player actors.
		APlayerController* PC = ThisActor->GetAPlayerController();
		if ( PC )
		{
			UNetConnection* C = Cast<UNetConnection>(PC->Player);
			if( C )
			{
				if( C->Channels[0] && C->State!=USOCK_Closed )
				{
					PC->bPendingDestroy = true;
					C->Channels[0]->Close();
				}
				return FALSE;
			}
		}
	}
	else
	{
#if UE3_RETAIL_TD
		ThisActor->Modify(FALSE);
#else
		ThisActor->Modify();
#endif
	}
	ThisActor->bPendingDelete = true;

	// check for a destroyed sequence event
	for (INT Idx = 0; Idx < ThisActor->GeneratedEvents.Num(); Idx++)
	{
		USeqEvent_Destroyed *Evt = Cast<USeqEvent_Destroyed>(ThisActor->GeneratedEvents(Idx));
		if (Evt != NULL)
		{
			Evt->CheckActivate(ThisActor,ThisActor);
		}
	}

	// Notify the texture streaming manager about the destruction of this actor.
#if !UE3_RETAIL_TD
	GStreamingManager->NotifyActorDestroyed( ThisActor );
#endif

	// Terminate any physics engine stuff for this actor right away.
	ThisActor->TermRBPhys(NULL);

	// Send EndState notification.
	if( ThisActor->GetStateFrame() && ThisActor->GetStateFrame()->StateNode )
	{
		ThisActor->eventEndState(NAME_None);
		if( ThisActor->bDeleteMe )
		{
			return TRUE;
		}
	}
	// Tell this actor it's about to be destroyed.
	ThisActor->eventDestroyed();
	ThisActor->PostScriptDestroyed();
	// Remove from base.
	if( ThisActor->Base )
	{
		ThisActor->SetBase( NULL );
		if( ThisActor->bDeleteMe )
		{
			return TRUE;
		}
	}

	// Make a copy of the array, as calling SetBase might change the contents of the array.
	TArray<AActor*> AttachedCopy = ThisActor->Attached;
	for( INT AttachmentIndex=0; AttachmentIndex < AttachedCopy.Num(); AttachmentIndex++ )
	{
		AActor* AttachedActor = AttachedCopy(AttachmentIndex);
		if( AttachedActor && AttachedActor->Base == ThisActor && !AttachedActor->bDeleteMe )
		{
			AttachedActor->SetBase( NULL );
		}
	}
	// Then empty the array.
	ThisActor->Attached.Empty();

	if( ThisActor->bDeleteMe )
	{
		return TRUE;
	}

	// Clean up all touching actors.
	INT iTemp = 0;
	for ( INT i=0; i<ThisActor->Touching.Num(); i++ )
	{
		if ( ThisActor->Touching(i) && ThisActor->Touching(i)->Touching.FindItem(ThisActor, iTemp) )
		{
			ThisActor->EndTouch( ThisActor->Touching(i), 1 );
			i--;
			if( ThisActor->bDeleteMe )
			{
				return TRUE;
			}
		}
	}

	// If this actor has an owner, notify it that it has lost a child.
	if( ThisActor->Owner )
	{
		ThisActor->SetOwner(NULL);
		if( ThisActor->bDeleteMe )
		{
			return TRUE;
		}
	}
	// Notify net players that this guy has been destroyed.
	if( NetDriver )
	{
		NetDriver->NotifyActorDestroyed( ThisActor );
	}

	// If demo recording, notify the demo.
	if( DemoRecDriver && !DemoRecDriver->ServerConnection )
	{
		DemoRecDriver->NotifyActorDestroyed( ThisActor );
	}

	// Remove the actor from the actor list.
	RemoveActor( ThisActor, bShouldModifyLevel );

	// Mark the actor and its direct components as pending kill.
	ThisActor->bDeleteMe = 1;
	ThisActor->MarkPackageDirty();
	ThisActor->MarkComponentsAsPendingKill( TRUE );

	// Clean up the actor's components.
	ThisActor->ClearComponents();

	// Invalidate the lighting cache in the Editor.  We need to check for GIsEditor as play has not begun in network game and objects get destroyed on switching levels
	if( GIsEditor && !HasBegunPlay() )
	{
		ThisActor->InvalidateLightingCache();
	}

	// Return success.
	return TRUE;
}

/**
 * Removes the passed in actor from the actor lists. Please note that the code actually doesn't physically remove the
 * index but rather clears it so other indices are still valid and the actors array size doesn't change.
 *
 * @param	Actor					Actor to remove.
 * @param	bShouldModifyLevel		If TRUE, Modify() the level before removing the actor if in the editor.
 */
void UWorld::RemoveActor(AActor* Actor, UBOOL bShouldModifyLevel)
{
	UBOOL	bSuccessfulRemoval	= FALSE;
	ULevel* CheckLevel			= Actor->GetLevel();

	if (HasBegunPlay())
	{
		// If we're in game, then only search dynamic actors.
		for (INT ActorIdx = CheckLevel->iFirstDynamicActor; ActorIdx < CheckLevel->Actors.Num(); ActorIdx++)
		{
			if (CheckLevel->Actors(ActorIdx) == Actor)
			{
				CheckLevel->Actors(ActorIdx)	= NULL;
				bSuccessfulRemoval				= TRUE;
				break;
			}
		}
	}
	else
	{
		// Otherwise search the entire list.
		for (INT ActorIdx = 0; ActorIdx < CheckLevel->Actors.Num(); ActorIdx++)
		{
			if (CheckLevel->Actors(ActorIdx) == Actor)
			{
				if ( bShouldModifyLevel && GUndo )
				{
					ModifyLevel( CheckLevel );
				}
				CheckLevel->Actors.ModifyItem(ActorIdx);
				CheckLevel->Actors(ActorIdx)	= NULL;
				bSuccessfulRemoval				= TRUE;
				break;
			}
		}
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// remove from tickable list if necessary
	if (Actor->WantsTick() || CheckLevel->PendingUntickableActors.RemoveItem(Actor) > 0)
	{
		for (INT ActorIdx = 0; ActorIdx < CheckLevel->TickableActors.Num(); ActorIdx++)
		{
			if (CheckLevel->TickableActors(ActorIdx) == Actor)
			{
				CheckLevel->TickableActors(ActorIdx) = NULL;
				break;
			}
		}
	}
#endif

	check(bSuccessfulRemoval);
}

void AActor::SetZone( UBOOL bTest, UBOOL bForceRefresh )
{
	if( bDeleteMe )
	{
		return;
	}

	// update physics volume
	APhysicsVolume *NewVolume = GWorld->GetWorldInfo()->GetPhysicsVolume(Location,this,bCollideActors && !bTest && !bForceRefresh);
	if( !bTest )
	{
		if( NewVolume != PhysicsVolume )
		{
			if( PhysicsVolume )
			{
				PhysicsVolume->eventActorLeavingVolume(this);
				eventPhysicsVolumeChange(NewVolume);
			}
			PhysicsVolume = NewVolume;
			PhysicsVolume->eventActorEnteredVolume(this);
		}
	}
	else
	{
		PhysicsVolume = NewVolume;
	}
}

void APawn::SetZone( UBOOL bTest, UBOOL bForceRefresh )
{
	if( bDeleteMe )
	{
		return;
	}

	// update physics volume
	APhysicsVolume *NewVolume = GWorld->GetWorldInfo()->GetPhysicsVolume(Location,this,bCollideActors && !bTest && !bForceRefresh);
	APhysicsVolume *NewHeadVolume = GWorld->GetWorldInfo()->GetPhysicsVolume(Location + FVector(0,0,BaseEyeHeight),this,bCollideActors && !bTest && !bForceRefresh);
	if ( NewVolume != PhysicsVolume )
	{
		if ( !bTest )
		{
			if ( PhysicsVolume )
			{
				PhysicsVolume->eventPawnLeavingVolume(this);
				eventPhysicsVolumeChange(NewVolume);
			}
			if ( Controller )
				Controller->eventNotifyPhysicsVolumeChange( NewVolume );
		}
		PhysicsVolume = NewVolume;
		if ( !bTest )
			PhysicsVolume->eventPawnEnteredVolume(this);
	}
	if ( NewHeadVolume != HeadVolume )
	{
		if ( !bTest && (!Controller || !Controller->eventNotifyHeadVolumeChange(NewHeadVolume)) )
		{
			eventHeadVolumeChange(NewHeadVolume);
		}
		HeadVolume = NewHeadVolume;
	}
	checkSlow(PhysicsVolume);
}

namespace
{
void ApplyInitialVolume(AActor& Actor, AVolume* Volume)
{
	if (!Volume
#if !UE3_RETAIL_NATIVE_LOOKUP
		|| Volume->bBlockActors
#endif
	)
	{
		return;
	}

	APhysicsVolume* PhysicsVolume = Cast<APhysicsVolume>(Volume);
	if (!((Actor.bCollideActors && Volume->bCollideActors) || PhysicsVolume || Volume->bProcessAllActors)
		|| !Volume->Encompasses(Actor.Location))
	{
		return;
	}

	if (Actor.bCollideActors && Volume->bCollideActors)
	{
		Volume->Touching.AddItem(&Actor);
		Actor.Touching.AddItem(Volume);
	}
	if (PhysicsVolume && PhysicsVolume->Priority > Actor.PhysicsVolume->Priority)
	{
		Actor.PhysicsVolume = PhysicsVolume;
	}
	if (Volume->bProcessAllActors)
	{
		Volume->eventProcessActorSetVolume(&Actor);
	}
}
}

void AActor::SetVolumes(const TArray<AVolume*>& Volumes)
{
	for (INT Index = 0; Index < Volumes.Num(); ++Index)
	{
		ApplyInitialVolume(*this, Volumes(Index));
	}
}

void AActor::SetVolumes()
{
	for (FActorIterator It; It; ++It)
	{
		ApplyInitialVolume(*this, (*It)->GetAVolume());
	}
}
