/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "RetailEditorFrame.h"
#include "../../Editor/Inc/EditorViewportInput.h"
#else
#include "UnrealEd.h"
#include "CameraController.h"
#include "LayerUtils.h"
#endif
#include "MouseDeltaTracker.h"

FEditorLevelViewportClient::FEditorLevelViewportClient( UClass* ViewportInputClass ):
	Viewport(NULL),
	ViewLocation( 0.0f, 0.0f, 0.0f ),
	LastViewLocation( 0.0f, 0.0f, 0.0f ),
	ViewRotation( 0.0f, 0.0f, 0.0f ),
	ViewFOV(GEditor->FOVAngle),
	ViewportType(LVT_Perspective),

	OrthoZoom(DEFAULT_ORTHOZOOM),
	
	ViewState(AllocateViewState()),

#if UE3_RETAIL_TD
	ShowFlags(SHOW_DefaultEditor),
	LastShowFlags(SHOW_DefaultEditor & ~(SHOW_BSPTriangles | SHOW_Lighting | SHOW_Materials)),
#else
	ShowFlags(SHOW_ViewMode_Lit|(SHOW_DefaultEditor&~SHOW_ViewMode_Mask)),
	LastShowFlags(SHOW_DefaultEditor),
#endif
	CachedShowFlags(0),
	bForcedUnlitShowFlags(FALSE),
	bInGameViewMode(FALSE),
	bMoveUnlit(FALSE),
	bLevelStreamingVolumePrevis(FALSE),
	bPostProcessVolumePrevis(TRUE),
	bLockSelectedToCamera(FALSE),
	bViewportLocked(FALSE),
	bVariableFarPlane(FALSE),

	bAllowMayaCam(FALSE),
	bUsingMayaCam(FALSE),
	MayaRotation(0,0,0),
	MayaLookAt(0,0,0),
	MayaZoom(0,0,0),
	MayaActor(NULL),

	bDrawAxes(TRUE),
	bDrawVertices(FALSE),
	bDuplicateActorsOnNextDrag( FALSE ),
	bDuplicateActorsInProgress( FALSE ),
	bIsTracking( FALSE ),
	bIsTrackingBrushModification( FALSE ),
	bDraggingByHandle( FALSE ),
	bDisableInput( FALSE ),
    
	bConstrainAspectRatio(FALSE),
	AspectRatio(1.777777f),

	NearPlane(GNearClippingPlane),

	bAllowAmbientOcclusion(FALSE),
	OverridePostProcessSettingsAlpha(0.f),
	OverrideProcessSettings(0),

	FramesSinceLastDraw(0),
	bNeedsLinkedRedraw(FALSE),

	bEditorFrameClient(FALSE),
	
	RenderingOverrides(FRenderingPerformanceOverrides(E_ForceInit)),
	bEnableFading(FALSE),
	FadeAmount(0.f),
	FadeColor( FColor(0,0,0) ),

	bEnableColorScaling(FALSE),
	ColorScale( FVector(1,1,1) ),

	bOverrideDiffuseAndSpecular(FALSE),
	bShowReflectionsOnly(FALSE),

	bAudioRealtimeOverride(FALSE),
	bWantAudioRealtime(FALSE),

	bSetListenerPosition(FALSE),

	NumPendingRedraws(0),

	CameraSpeed(MOVEMENTSPEED_SLOW),

	bIsRealtime(FALSE),
	bStoredRealtime(FALSE),
	bShowFPS(FALSE),
	bShowStats(FALSE),
	bUseSquintMode(FALSE),

	bIsFloatingViewport(FALSE),
	bAllowMatineePreview(FALSE),
	bAllowAlignViewport(TRUE),

	CameraController( NULL ),
	CameraUserImpulseData( NULL ),
	FlightCameraSpeedScale( 1.0f ),
	RealTimeFlightCameraSpeedScaleChanged( -10000.0 ),
	RecordingInterpEd(NULL),
	bAllowPlayInViewport(TRUE),

	MouseOverSocketOwner(NULL),
	MouseOverSocketIndex(INDEX_NONE),

	bWasControlledByOtherViewport(FALSE),
	TimeForForceRedraw( 0.0 )
{
	if ( ViewportInputClass == NULL )
	{
		ViewportInputClass = UEditorViewportInput::StaticClass();
	}
	else
	{
		checkSlow(ViewportInputClass->IsChildOf(UEditorViewportInput::StaticClass()));

		// ensure that this class is fully loaded
		LoadClass<UEditorViewportInput>(ViewportInputClass->GetOuter(), *ViewportInputClass->GetName(), NULL, LOAD_None, NULL);
	}

	
#if !UE3_RETAIL_TD
	// Register for editor cleanse events so we can release references to hovered actors
	GCallbackEvent->Register( CALLBACK_CleanseEditor, this );


	CameraController = new FEditorCameraController();
	CameraUserImpulseData = new FCameraControllerUserImpulseData();
#endif

	Input = ConstructObject<UEditorViewportInput>(ViewportInputClass);
	Input->Editor = GEditor;
	Widget = new FWidget;
	MouseDeltaTracker = new FMouseDeltaTracker;
	
#if UE3_RETAIL_TD
	GEditor->ViewportClients.AddItem(this);
#else
	// add this client to list of views, and remember the index
	ViewIndex = GEditor->ViewportClients.AddItem(this);

	// make sure all actors know about this view for per-view layer vis
	FLayerUtils::UpdatePerViewVisibility(ViewIndex);

	// by default, this viewport should not draw the base attachment volume
	bDrawBaseInfo = FALSE;

	//used to know if the mouse has moved since the mouse was clicked
	bHasMouseMovedSinceClick = FALSE;

	// Get the number of volume classes so we can initialize our bit array
	TArray<UClass*> VolumeClasses;
	GApp->EditorFrame->GetSortedVolumeClasses( &VolumeClasses );
	VolumeActorVisibility.Init(TRUE, VolumeClasses.Num() );

	// Initialize all sprite categories to visible
	SpriteCategoryVisibility.Init( TRUE, GUnrealEd->SortedSpriteCategories.Num() );
#endif
}

//
//	FEditorLevelViewportClient::~FEditorLevelViewportClient
//

FEditorLevelViewportClient::~FEditorLevelViewportClient()
{
	ViewState->Destroy();
	ViewState = NULL;

	delete Widget;
	delete MouseDeltaTracker;

#if !UE3_RETAIL_TD
	delete CameraController;
	CameraController = NULL;

	delete CameraUserImpulseData;
	CameraUserImpulseData = NULL;

	// Unregister for all global callbacks to this object
	GCallbackEvent->UnregisterAll( this );

	if(Viewport)
	{
		appErrorf(*LocalizeUnrealEd("Error_ViewportNotNULL"));
	}

	// make sure all actors have this view removed from their visibility bits
	FLayerUtils::RemoveViewFromActorViewVisibility(ViewIndex);
#endif

	GEditor->ViewportClients.RemoveItem(this);
#if !UE3_RETAIL_TD
	//make to clean up the global "current" client when we delete the active one.
	if (GCurrentLevelEditingViewportClient == this)
	{
		GCurrentLevelEditingViewportClient = NULL;
	}

	// fix up the other viewport indices
	for (INT ViewportIndex = ViewIndex; ViewportIndex < GEditor->ViewportClients.Num(); ViewportIndex++)
	{
		GEditor->ViewportClients(ViewportIndex)->ViewIndex = ViewportIndex;
	}
#endif
}

void FEditorLevelViewportClient::RedrawRequested(FViewport* InViewport)
{
#if UE3_RETAIL_TD
	NumPendingRedraws = 2;
#else
	if (ShowFlags & SHOW_Wireframe)
	{
		// wire frame won't benefit from occlusion queries.  Only invalidate once.
		NumPendingRedraws = 1;
	}
	else
	{
		// Whenever a redraw is needed, redraw at least twice to account for occlusion queries being a frame behind.
		NumPendingRedraws = 2;
	}
#endif
}

//
//	FEditorLevelViewportClient::GetScene
//

FSceneInterface* FEditorLevelViewportClient::GetScene()
{
	return GWorld->Scene;
}

//
//	FEditorLevelViewportClient::GetBackgroundColor
//

FLinearColor FEditorLevelViewportClient::GetBackgroundColor()
{
	return (ViewportType == LVT_Perspective) ? GEditor->C_WireBackground : GEditor->C_OrthoBackground;
}
