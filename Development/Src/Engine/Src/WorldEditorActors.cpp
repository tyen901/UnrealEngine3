/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAIClasses.h"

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
