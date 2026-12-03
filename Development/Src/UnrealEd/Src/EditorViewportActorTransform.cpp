/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "Editor.h"
#include "UnEdViewport.h"
#include "../../Editor/Inc/EditorViewportInput.h"
#else
#include "UnrealEd.h"
#endif

void FEditorLevelViewportClient::ApplyDeltaToActor( AActor* InActor, const FVector& InDeltaDrag, const FRotator& InDeltaRot, const FVector& InDeltaScale )
{
	const UBOOL bAltDown = Input->IsAltPressed();
	const UBOOL	bShiftDown = Input->IsShiftPressed();
	const UBOOL bControlDown = Input->IsCtrlPressed();

	GEditor->ApplyDeltaToActor(
		InActor,
		TRUE,
		&InDeltaDrag,
		&InDeltaRot,
		&InDeltaScale,
		bAltDown,
		bShiftDown,
		bControlDown );
}

