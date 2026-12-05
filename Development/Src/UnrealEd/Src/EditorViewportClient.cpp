/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "RetailEditorFrame.h"
#include "RetailEditorModes.h"
#include "RetailUnrealEdEngine.h"
#include "ScopedTransaction.h"
#include "EngineUtils.h"
#include "HModel.h"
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
#if UE3_RETAIL_TD
	if (GCurrentLevelEditingViewportClient == this)
	{
		GCurrentLevelEditingViewportClient = NULL;
	}
	if (GLastKeyLevelEditingViewportClient == this)
	{
		GLastKeyLevelEditingViewportClient = NULL;
	}
#else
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

#if UE3_RETAIL_TD
namespace
{
constexpr FLOAT OrbitDistance = 256.f;
constexpr FLOAT MayaPanSpeed = 0.6f;

FMatrix MakeMayaViewMatrix(const FEditorLevelViewportClient& Client)
{
	return FTranslationMatrix(-Client.MayaLookAt) *
		FRotationMatrix(FRotator(0, Client.MayaRotation.Yaw, 0)) *
		FRotationMatrix(FRotator(0, 0, Client.MayaRotation.Pitch)) *
		FTranslationMatrix(Client.MayaZoom + FVector(0, OrbitDistance, 0)) *
		FInverseRotationMatrix(FRotator(0, 16384, 0));
}
}

FSceneView* FEditorLevelViewportClient::CalcSceneView(FSceneViewFamily* ViewFamily)
{
	UINT SizeX = Viewport->GetSizeX();
	UINT SizeY = Viewport->GetSizeY();
	if (SizeX == 0 || SizeY == 0)
	{
		return NULL;
	}

	INT X = 0;
	INT Y = 0;
	FMatrix ViewMatrix = FTranslationMatrix(-ViewLocation);
	FMatrix ProjectionMatrix;
	UPostProcessChain* Chain = NULL;

	if (IsPerspective())
	{
		Chain = GEngine->GetWorldPostProcessChain();
		SwitchMayaCam();
		if (bUsingMayaCam)
		{
			ViewMatrix = MakeMayaViewMatrix(*this);
			const FMatrix CameraToWorld = ViewMatrix.Inverse();
			ViewRotation = CameraToWorld.Rotator();
			ViewLocation = CameraToWorld.GetOrigin();
		}
		else
		{
			ViewMatrix = ViewMatrix * FInverseRotationMatrix(ViewRotation);
		}
		ViewMatrix = ViewMatrix * FMatrix(
			FPlane(0, 0, 1, 0), FPlane(1, 0, 0, 0),
			FPlane(0, 1, 0, 0), FPlane(0, 0, 0, 1));

		const FLOAT HalfFOV = ViewFOV * PI / 360.f;
		const FLOAT FarPlane = bVariableFarPlane && GEditor->FarClippingPlane > NearPlane
			? GEditor->FarClippingPlane : NearPlane;
		if (bConstrainAspectRatio)
		{
			ProjectionMatrix = FPerspectiveMatrix(HalfFOV, HalfFOV, 1.f, AspectRatio, NearPlane, FarPlane);
			Viewport->CalculateViewExtents(AspectRatio, X, Y, SizeX, SizeY);
		}
		else
		{
			ProjectionMatrix = FPerspectiveMatrix(HalfFOV, HalfFOV, 1.f, static_cast<FLOAT>(SizeX) / SizeY, NearPlane, FarPlane);
		}
	}
	else
	{
		switch (ViewportType)
		{
		case LVT_OrthoXY:
			ViewMatrix = ViewMatrix * FMatrix(
				FPlane(0, 1, 0, 0), FPlane(1, 0, 0, 0),
				FPlane(0, 0, -1, 0), FPlane(0, 0, -ViewLocation.Z, 1));
			break;
		case LVT_OrthoXZ:
			ViewMatrix = ViewMatrix * FMatrix(
				FPlane(1, 0, 0, 0), FPlane(0, 0, -1, 0),
				FPlane(0, 1, 0, 0), FPlane(0, 0, -ViewLocation.Y, 1));
			break;
		case LVT_OrthoYZ:
			ViewMatrix = ViewMatrix * FMatrix(
				FPlane(0, 0, 1, 0), FPlane(1, 0, 0, 0),
				FPlane(0, 1, 0, 0), FPlane(0, 0, ViewLocation.X, 1));
			break;
		default:
			break;
		}

		const FLOAT Zoom = OrthoZoom / CAMERA_ZOOM_DIV;
		ProjectionMatrix = FOrthoMatrix(Zoom * SizeX / 2.f, Zoom * SizeY / 2.f,
			0.5f / HALF_WORLD_MAX, HALF_WORLD_MAX);
	}

	if (GetScene() == GWorld->Scene)
	{
		GWorld->GetWorldInfo()->GetPostProcessSettings(ViewLocation, bPostProcessVolumePrevis, PostProcessSettings);
	}
	else
	{
		PostProcessSettings = GetDefault<AWorldInfo>()->DefaultPostProcessSettings;
	}

	if (OverridePostProcessSettingsAlpha > 0.f)
	{
		OverrideProcessSettings.OverrideSettingsFor(PostProcessSettings, OverridePostProcessSettingsAlpha);
	}

	FLinearColor OverlayColor(0, 0, 0, 0);
	FLinearColor ViewColorScale = FLinearColor::White;
	if (!(ShowFlags & SHOW_LightComplexity))
	{
		if (bEnableFading)
		{
			OverlayColor = FadeColor;
			OverlayColor.A = Clamp(FadeAmount, 0.f, 1.f);
		}
		if (bEnableColorScaling)
		{
			ViewColorScale = FLinearColor(ColorScale.X, ColorScale.Y, ColorScale.Z);
		}
	}

	FSceneView* View = new FSceneView(ViewFamily, ViewState, INDEX_NONE, NULL, NULL, NULL,
		Chain, &PostProcessSettings, this, X, Y, SizeX, SizeY, ViewMatrix,
		ProjectionMatrix, GetBackgroundColor(), OverlayColor, ViewColorScale,
		TArray<FPrimitiveSceneInfo*>());
	ViewFamily->Views.AddItem(View);
	return View;
}

void FEditorLevelViewportClient::Draw(FViewport* InViewport, FCanvas* Canvas)
{
	FSceneInterface* Scene = GetScene();
	const UBOOL bWorldTime = Scene == GWorld->Scene && !IsRealtime();
	const FLOAT Time = static_cast<FLOAT>(GCurrentTime - GStartTime);
	FSceneViewFamilyContext Family(InViewport, Scene, ShowFlags,
		bWorldTime ? GWorld->GetTimeSeconds() : Time,
		bWorldTime ? GWorld->GetDeltaSeconds() : static_cast<FLOAT>(GDeltaTime),
		bWorldTime ? GWorld->GetRealTimeSeconds() : Time, NULL, TRUE);
	FSceneView* View = CalcSceneView(&Family);
	if (!View)
	{
		return;
	}

	if (IsPerspective() && bConstrainAspectRatio)
	{
		Clear(Canvas, FLinearColor::Black);
	}
	BeginRenderingViewFamily(Canvas, &Family);

	if (!Canvas->IsHitTesting())
	{
		if (IsPerspective() && bDrawAxes)
		{
			DrawAxes(InViewport, Canvas);
		}
		MouseDeltaTracker->RenderDragTool(View, Canvas);
	}
	LastViewLocation = ViewLocation;
}

void FEditorLevelViewportClient::DrawTools(const FSceneView* View, FPrimitiveDrawInterface* PDI)
{
	if (View->Family->ShowFlags & SHOW_ModeWidgets)
	{
		Widget->Render(View, PDI);
	}
}

void FEditorLevelViewportClient::Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI)
{
	DrawTools(View, PDI);
	if (!PDI->IsHitTesting())
	{
		MouseDeltaTracker->Render3DDragTool(View, PDI);
	}
}

void FEditorLevelViewportClient::Invalidate(UBOOL bInvalidateChildViews, UBOOL bInvalidateHitProxies)
{
	if (Viewport)
	{
		if (bInvalidateHitProxies)
		{
			Viewport->Invalidate();
		}
		else
		{
			Viewport->InvalidateDisplay();
		}
		if (bInvalidateChildViews && ViewState->IsViewParent())
		{
			GEditor->InvalidateChildViewports(ViewState, bInvalidateHitProxies);
		}
	}
}

void FEditorLevelViewportClient::GetViewportDimensions(FIntPoint& OutOrigin, FIntPoint& OutSize)
{
	OutOrigin = FIntPoint(0, 0);
	OutSize = Viewport ? FIntPoint(Viewport->GetSizeX(), Viewport->GetSizeY()) : FIntPoint(0, 0);
}

void FEditorLevelViewportClient::SetViewportType(ELevelViewportType InViewportType)
{
	ViewportType = InViewportType;
	Invalidate();
}

void FEditorLevelViewportClient::SetViewLocationForOrbiting(const FVector& Location)
{
	ViewLocation = Location - ViewRotation.Vector() * OrbitDistance;
}

void FEditorLevelViewportClient::SwitchStandardToMaya()
{
	const FMatrix StandardView = FTranslationMatrix(-ViewLocation) * FInverseRotationMatrix(ViewRotation);
	const FMatrix MayaView = StandardView * FRotationMatrix(FRotator(0, 16384, 0)) *
		FTranslationMatrix(FVector(0, -OrbitDistance, 0));
	MayaZoom = FVector(0.f);
	MayaLookAt = ViewLocation + OrbitDistance * ViewRotation.Vector();

	const FMatrix Rotation = (FTranslationMatrix(-MayaLookAt) * MayaView).Inverse();
	const INT Roll = Rotation.Rotator().Roll;
	const INT Yaw = (Rotation * FInverseRotationMatrix(FRotator(0, 0, -Roll))).Inverse().Rotator().Yaw;
	MayaRotation = FRotator(-Roll, -Yaw, 0);
	bUsingMayaCam = TRUE;
}

void FEditorLevelViewportClient::SwitchMayaToStandard()
{
	const FMatrix CameraToWorld = MakeMayaViewMatrix(*this).Inverse();
	ViewRotation = CameraToWorld.Rotator();
	ViewLocation = CameraToWorld.GetOrigin();
	bUsingMayaCam = FALSE;
}

void FEditorLevelViewportClient::SwitchMayaCam()
{
	const UBOOL bMaya = bAllowMayaCam && GEditor->bUseMayaCameraControls;
	if (bMaya && !bUsingMayaCam)
	{
		SwitchStandardToMaya();
	}
	else if (!bMaya && bUsingMayaCam)
	{
		SwitchMayaToStandard();
	}
}

void FEditorLevelViewportClient::InputAxisMayaCam(FViewport* InViewport, const FVector& Delta,
	FVector& Drag, FRotator& Rot)
{
	Drag = FVector(Delta.X, 0.f, 0.f);
	Rot = FRotator(0, 0, 0);
	if (InViewport->KeyState(KEY_LeftMouseButton))
	{
		Rot = FRotator(Delta.Y * CAMERA_ROTATION_SPEED, Delta.X * CAMERA_ROTATION_SPEED, 0);
		MayaRotation += FRotator(Rot.Pitch, -Rot.Yaw, Rot.Roll);
	}
	else if (InViewport->KeyState(KEY_MiddleMouseButton))
	{
		Drag.Z = Delta.Y;
		const FMatrix OrbitRotation = FRotationMatrix(FRotator(0, MayaRotation.Yaw, 0)) *
			FRotationMatrix(FRotator(0, 0, MayaRotation.Pitch));
		MayaLookAt += OrbitRotation.Inverse().TransformNormal(FVector(Drag.X, 0.f, -Drag.Z) * MayaPanSpeed);
	}
	else if (InViewport->KeyState(KEY_RightMouseButton))
	{
		Drag.Y = Delta.Y;
		MayaZoom.Y -= Drag.Y;
	}
}

FVector FEditorLevelViewportClient::TranslateDelta(FName Key, FLOAT Delta, UBOOL bNudge)
{
	const FLOAT X = Key == KEY_MouseX ? Delta : 0.f;
	const FLOAT Y = Key == KEY_MouseY ? Delta : 0.f;
	if (!IsOrtho())
	{
		return FVector(X, Y, 0.f);
	}

	if (Viewport->KeyState(KEY_LeftMouseButton) && Viewport->KeyState(KEY_RightMouseButton) && Y != 0.f)
	{
		return FVector(0.f, 0.f, Y);
	}

	const FLOAT Scale = bNudge ? 1.f : OrthoZoom / CAMERA_ZOOM_DIV;
	if (Widget->GetCurrentAxis() != AXIS_None)
	{
		return FVector(X * Scale, Y * Scale, 0.f);
	}

	switch (ViewportType)
	{
	case LVT_OrthoXY:
		return FVector(-X * Scale, Y * Scale, 0.f);
	case LVT_OrthoXZ:
		return FVector(X * Scale, 0.f, Y * Scale);
	case LVT_OrthoYZ:
		return FVector(0.f, X * Scale, Y * Scale);
	default:
		return FVector(X, Y, 0.f);
	}
}

void FEditorLevelViewportClient::ConvertMovementToDragRot(const FVector& Delta, FVector& Drag, FRotator& Rot)
{
	Drag = FVector(0.f);
	Rot = FRotator(0, 0, 0);
	const UBOOL bLeft = Viewport->KeyState(KEY_LeftMouseButton);
	const UBOOL bRight = Viewport->KeyState(KEY_RightMouseButton);

	if (IsOrtho())
	{
		if (bLeft || bRight)
		{
			Drag = bLeft && bRight ? FVector(0.f, 0.f, Delta.Z) : Delta;
		}
	}
	else if (IsPerspective())
	{
		const FLOAT Sin = GMath.SinTab(ViewRotation.Yaw);
		const FLOAT Cos = GMath.CosTab(ViewRotation.Yaw);
		if (bLeft && bRight)
		{
			Drag = FVector(-Delta.X * Sin, Delta.X * Cos, Delta.Y);
		}
		else if (bLeft)
		{
			Drag = FVector(Delta.Y * Cos, Delta.Y * Sin, 0.f);
			Rot.Yaw = Delta.X * CAMERA_ROTATION_SPEED;
		}
		else if (bRight)
		{
			Rot = FRotator(Delta.Y * CAMERA_ROTATION_SPEED, Delta.X * CAMERA_ROTATION_SPEED, 0);
		}
	}
}

void FEditorLevelViewportClient::MoveViewportCamera(const FVector& Drag, const FRotator& Rot, UBOOL bUnlitMovement)
{
	if (IsOrtho())
	{
		if (Viewport->KeyState(KEY_LeftMouseButton) && Viewport->KeyState(KEY_RightMouseButton))
		{
			OrthoZoom = Clamp<FLOAT>(OrthoZoom + OrthoZoom / CAMERA_ZOOM_DAMPEN * Drag.Z, MIN_ORTHOZOOM, MAX_ORTHOZOOM);
		}
		else
		{
			ViewLocation.AddBounded(Drag, HALF_WORLD_MAX1);
		}
	}
	else if (IsPerspective())
	{
		ViewRotation += Rot;
		if (ViewRotation.Pitch > 49151 && ViewRotation.Pitch <= 65535)
		{
			ViewRotation.Pitch -= 65535;
		}
		ViewRotation.Pitch = Clamp(ViewRotation.Pitch, -16384, 16384);
		ViewLocation.AddBounded(Drag, HALF_WORLD_MAX1);
	}

	if (bUnlitMovement && bMoveUnlit && !CachedShowFlags)
	{
		CachedShowFlags = ShowFlags;
		ShowFlags &= ~SHOW_Lighting;
	}
}

FViewportCursorLocation::FViewportCursorLocation( const FSceneView* View, FEditorLevelViewportClient* ViewportClient, INT X, INT Y )
:	Origin(EC_EventParm), Direction(EC_EventParm), CursorPos(X, Y)
{

	FVector4 ScreenPos = View->PixelToScreen(X, Y, 0);

	const FMatrix InvViewMatrix = View->ViewMatrix.Inverse();
	const FMatrix InvProjMatrix = View->InvProjectionMatrix;

	const FLOAT ScreenX = ScreenPos.X;
	const FLOAT ScreenY = ScreenPos.Y;

	ViewportType = ViewportClient->ViewportType;

	if(ViewportType == LVT_Perspective)
	{
		Origin = View->ViewOrigin;
		Direction = InvViewMatrix.TransformNormal(FVector(InvProjMatrix.TransformFVector4(FVector4(ScreenX * GNearClippingPlane,ScreenY * GNearClippingPlane,0.0f,GNearClippingPlane)))).SafeNormal();
	}
	else
	{
		Origin = InvViewMatrix.TransformFVector4(InvProjMatrix.TransformFVector4(FVector4(ScreenX,ScreenY,0.0f,1.0f)));
		Direction = InvViewMatrix.TransformNormal(FVector(0,0,1)).SafeNormal();
	}
}

FViewportClick::FViewportClick(const FSceneView* View,FEditorLevelViewportClient* ViewportClient,FName InKey,EInputEvent InEvent,INT X,INT Y)
:	FViewportCursorLocation(View, ViewportClient, X, Y)
,	Key(InKey), Event(InEvent)
{
	ControlDown = ViewportClient->Viewport->KeyState(KEY_LeftControl) || ViewportClient->Viewport->KeyState(KEY_RightControl);
	ShiftDown = ViewportClient->Viewport->KeyState(KEY_LeftShift) || ViewportClient->Viewport->KeyState(KEY_RightShift);
	AltDown = ViewportClient->Viewport->KeyState(KEY_LeftAlt) || ViewportClient->Viewport->KeyState(KEY_RightAlt);
}

void FEditorLevelViewportClient::DrawAxes(FViewport* Viewport, FCanvas* Canvas, const FRotator* InRotation)
{
	FRotationMatrix ViewTM( this->ViewRotation );

	if( InRotation )
	{
		ViewTM = FRotationMatrix( *InRotation );
	}

	const INT SizeY = Viewport->GetSizeY();

	const FIntPoint AxisOrigin( 30, SizeY - 30 );
	const FLOAT AxisSize = 25.f;

	INT XL, YL;
	StringSize(GEngine->SmallFont, XL, YL, TEXT("Z"));

	FVector AxisVec = AxisSize * ViewTM.InverseTransformNormal( FVector(1,0,0) );
	FIntPoint AxisEnd = AxisOrigin + FIntPoint( AxisVec.Y, -AxisVec.Z );
	DrawLine2D(Canvas, AxisOrigin, AxisEnd, FColor(255,0,0) );
	DrawString(Canvas, AxisEnd.X + 2, AxisEnd.Y - 0.5*YL, TEXT("X"), GEngine->SmallFont, FColor(255,0,0) );

	AxisVec = AxisSize * ViewTM.InverseTransformNormal( FVector(0,1,0) );
	AxisEnd = AxisOrigin + FIntPoint( AxisVec.Y, -AxisVec.Z );
	DrawLine2D(Canvas, AxisOrigin, AxisEnd, FColor(0,255,0) );
	DrawString(Canvas, AxisEnd.X + 2, AxisEnd.Y - 0.5*YL, TEXT("Y"), GEngine->SmallFont, FColor(0,255,0) );

	AxisVec = AxisSize * ViewTM.InverseTransformNormal( FVector(0,0,1) );
	AxisEnd = AxisOrigin + FIntPoint( AxisVec.Y, -AxisVec.Z );
	DrawLine2D(Canvas, AxisOrigin, AxisEnd, FColor(0,0,255) );
	DrawString(Canvas, AxisEnd.X + 2, AxisEnd.Y - 0.5*YL, TEXT("Z"), GEngine->SmallFont, FColor(0,0,255) );
}

void FEditorLevelViewportClient::InputTakeScreenshot(FViewport* Viewport, FName Key, EInputEvent Event)
{
	const UBOOL F9Down = Viewport->KeyState(KEY_F9);
	if ( F9Down )
	{
		if ( Key == KEY_LeftMouseButton )
		{
			if( Event == IE_Pressed )
			{
				// We need to invalidate the viewport in order to generate the correct pixel buffer for picking.
				Invalidate( FALSE, TRUE );
			}
			else if( Event == IE_Released )
			{
				// Redraw the viewport so we don't end up with clobbered data from other viewports using the same frame buffer.
				Viewport->Draw();
				// Read the contents of the viewport into an array.
				TArray<FColor> Bitmap;
				if( Viewport->ReadPixels(Bitmap) )
				{
					check(Bitmap.Num() == Viewport->GetSizeX() * Viewport->GetSizeY());

					// Create screenshot folder if not already present.
					GFileManager->MakeDirectory( *appScreenShotDir(), TRUE );

					// Save the contents of the array to a bitmap file.
					appCreateBitmap(*(appScreenShotDir() * TEXT("ScreenShot")),Viewport->GetSizeX(),Viewport->GetSizeY(),&Bitmap(0),GFileManager);
				}
			}
		}
	}
}

UBOOL FEditorLevelViewportClient::CheckForShowFlagInput(FName Key, UBOOL bControlDown, UBOOL bAltDown, UBOOL bShiftDown)
{
	if (bControlDown || bShiftDown)
	{
		return FALSE;
	}

	if (Key == KEY_G && !bAltDown)
	{
		if (bInGameViewMode)
		{
			ShowFlags = LastShowFlags;
		}
		else
		{
			LastShowFlags = ShowFlags;
			ShowFlags = (SHOW_DefaultGame & ~SHOW_ViewMode_Mask) | (ShowFlags & SHOW_ViewMode_Mask);
		}
		bInGameViewMode = !bInGameViewMode;
		return TRUE;
	}

	if (Key == KEY_B && !bAltDown)
	{
		const EShowFlags BrushFlag = (ShowFlags & SHOW_BuilderBrush) ? EShowFlags(0) : SHOW_BuilderBrush;
		for (INT Index = 0; Index < GEditor->ViewportClients.Num(); ++Index)
		{
			FEditorLevelViewportClient* Client = GEditor->ViewportClients(Index);
			Client->ShowFlags = (Client->ShowFlags & ~SHOW_BuilderBrush) | BrushFlag;
			Client->Invalidate();
		}
		return TRUE;
	}

	const struct
	{
		FName Key;
		EShowFlags Flag;
		UBOOL bAllowAlt;
	} Bindings[] = {
		{KEY_O, SHOW_Volumes, FALSE},
		{KEY_Q, SHOW_BSP, TRUE},
		{KEY_W, SHOW_StaticMeshes, TRUE},
		{KEY_P, SHOW_Paths, FALSE},
		{KEY_N, SHOW_NavigationNodes, FALSE},
		{KEY_T, SHOW_Terrain, FALSE},
		{KEY_K, SHOW_KismetRefs, FALSE},
		{KEY_C, SHOW_Collision, TRUE},
		{KEY_E, SHOW_Decals, TRUE},
		{KEY_F, SHOW_Fog, FALSE},
		{KEY_R, SHOW_LightRadius, FALSE},
		{KEY_I, SHOW_LevelColoration, FALSE},
	};
	for (INT Index = 0; Index < ARRAY_COUNT(Bindings); ++Index)
	{
		if (Key == Bindings[Index].Key && (!bAltDown || Bindings[Index].bAllowAlt))
		{
			ShowFlags ^= Bindings[Index].Flag;
			return TRUE;
		}
	}
	return FALSE;
}

void FEditorLevelViewportClient::ProcessClick(FSceneView* View, HHitProxy* HitProxy, FName Key,
	EInputEvent Event, UINT X, UINT Y)
{
	const FViewportClick Click(View, this, Key, Event, X, Y);
	if (HitProxy && HitProxy->IsA(HWidgetAxis::StaticGetType()))
	{
		return;
	}

	if (Key != KEY_LeftMouseButton || GEdSelectionLock)
	{
		return;
	}

	const UBOOL bToggle = Click.IsControlDown();
	const FScopedTransaction Transaction(*LocalizeUnrealEd("ClickingOnActors"));
	GEditor->GetSelectedActors()->Modify();
	if (!bToggle)
	{
		GEditor->SelectNone(FALSE, TRUE);
	}
	if (HitProxy && HitProxy->IsA(HActor::StaticGetType()))
	{
		AActor* Actor = static_cast<HActor*>(HitProxy)->Actor;
		GEditor->SelectActor(Actor, !bToggle || !Actor->IsSelected(), this, FALSE);
	}
	else if (HitProxy && HitProxy->IsA(HModel::StaticGetType()))
	{
		HModel* ModelProxy = static_cast<HModel*>(HitProxy);
		UINT SurfaceIndex;
		if (ModelProxy->ResolveSurface(View, X, Y, SurfaceIndex))
		{
			const FBspSurf& Surface = ModelProxy->Model->Surfs(SurfaceIndex);
			GUnrealEd->SelectBSPSurf(ModelProxy->Model, SurfaceIndex, !bToggle || !(Surface.PolyFlags & PF_Selected), FALSE);
		}
	}
	GEditor->NoteSelectionChange();
}

UBOOL FEditorLevelViewportClient::InputKey(FViewport* InViewport, INT ControllerId, FName Key, EInputEvent Event,
	FLOAT AmountDepressed, UBOOL bGamepad)
{
	if (bDisableInput)
	{
		return TRUE;
	}

	GLastKeyLevelEditingViewportClient = this;
	GCurrentLevelEditingViewportClient = this;

	if (Input->InputKey(ControllerId, Key, Event, AmountDepressed, bGamepad))
	{
		return TRUE;
	}

	if (UE3::RetailUnrealEd::FEdMode* Mode = UE3::RetailUnrealEd::GEditorModeTools().GetCurrentMode())
	{
		if (Mode->InputKey(this, InViewport, Key, Event))
		{
			return TRUE;
		}
	}

	InputTakeScreenshot(InViewport, Key, Event);
	if (Event == IE_Pressed && CheckForShowFlagInput(Key, Input->IsCtrlPressed(), Input->IsAltPressed(), Input->IsShiftPressed()))
	{
		Invalidate();
		return TRUE;
	}

	const UBOOL bMouseButton = Key == KEY_LeftMouseButton || Key == KEY_RightMouseButton || Key == KEY_MiddleMouseButton;
	if (!bMouseButton || InViewport->GetSizeX() == 0 || InViewport->GetSizeY() == 0)
	{
		return FALSE;
	}

	const INT X = InViewport->GetMouseX();
	const INT Y = InViewport->GetMouseY();
	const UBOOL bButtonHeld = InViewport->KeyState(KEY_LeftMouseButton) ||
		InViewport->KeyState(KEY_RightMouseButton) || InViewport->KeyState(KEY_MiddleMouseButton);
	InViewport->CaptureMouse(bButtonHeld);

	if (Event == IE_Pressed || Event == IE_DoubleClick)
	{
		FSceneViewFamilyContext Family(InViewport, GetScene(), ShowFlags,
			GWorld->GetTimeSeconds(), GWorld->GetDeltaSeconds(), GWorld->GetRealTimeSeconds());
		FSceneView* View = CalcSceneView(&Family);
		GEditor->ClickLocation = View->ScreenToWorld(View->PixelToScreen(X, Y, 0.5f));
		if (!bIsTracking)
		{
			GEditor->MouseMovement = FVector(0.f);
			MouseDeltaTracker->StartTracking(this, X, Y);
			bIsTracking = TRUE;
		}
		if (Event == IE_DoubleClick)
		{
			ProcessClick(View, InViewport->GetHitProxy(X, Y), Key, Event, X, Y);
		}
	}
	else if (Event == IE_Released && bIsTracking && !bButtonHeld)
	{
		UpdateMouseDelta();
		const UBOOL bCanClick = MouseDeltaTracker->EndTracking(this);
		bIsTracking = FALSE;
		bWidgetAxisControlledByDrag = FALSE;
		Widget->SetCurrentAxis(AXIS_None);
		if (CachedShowFlags)
		{
			ShowFlags = CachedShowFlags;
			CachedShowFlags = 0;
		}
		if (bCanClick && GEditor->MouseMovement.Size() < MOUSE_CLICK_DRAG_DELTA)
		{
			FSceneViewFamilyContext Family(InViewport, GetScene(), ShowFlags,
				GWorld->GetTimeSeconds(), GWorld->GetDeltaSeconds(), GWorld->GetRealTimeSeconds());
			FSceneView* View = CalcSceneView(&Family);
			ProcessClick(View, InViewport->GetHitProxy(X, Y), Key, Event, X, Y);
		}
		Invalidate();
	}
	return TRUE;
}

UBOOL FEditorLevelViewportClient::InputAxis(FViewport*, INT ControllerId, FName Key, FLOAT Delta,
	FLOAT DeltaTime, UBOOL bGamepad)
{
	if (bDisableInput)
	{
		return TRUE;
	}
	GCurrentLevelEditingViewportClient = this;
	if (Input->InputAxis(ControllerId, Key, Delta, DeltaTime, bGamepad))
	{
		return TRUE;
	}
	if (bIsTracking && (Key == KEY_MouseX || Key == KEY_MouseY))
	{
		MouseDeltaTracker->AddDelta(this, Key, appTrunc(Delta), FALSE);
		if (MouseDeltaTracker->UsingDragTool())
		{
			Invalidate(FALSE, FALSE);
		}
		return TRUE;
	}
	return FALSE;
}

void FEditorLevelViewportClient::UpdateMouseDelta()
{
	const FVector Raw = MouseDeltaTracker->GetDelta();
	if (Raw.IsZero() || MouseDeltaTracker->UsingDragTool())
	{
		return;
	}

	GEditor->MouseMovement += FVector(Abs(Raw.X), Abs(Raw.Y), Abs(Raw.Z));

	FVector Drag(0.f);
	FRotator Rotation(0, 0, 0);
	FVector Scale(0.f);
	if (Widget->GetCurrentAxis() != AXIS_None)
	{
		MouseDeltaTracker->ConvertMovementDeltaToDragRot(this, MouseDeltaTracker->GetDeltaSnapped(), Drag, Rotation, Scale);
		if (!Drag.IsZero() || Rotation != FRotator(0, 0, 0) || !Scale.IsZero())
		{
			UE3::RetailUnrealEd::FEditorModeTools& ModeTools = UE3::RetailUnrealEd::GEditorModeTools();
			UE3::RetailUnrealEd::FEdMode* Mode = ModeTools.GetCurrentMode();
			if (!Mode || !Mode->InputDelta(this, Viewport, Drag, Rotation, Scale))
			{
				for (FSelectionIterator It(*GEditor->GetSelectedActors()); It; ++It)
				{
					ApplyDeltaToActor(static_cast<AActor*>(*It), Drag, Rotation, Scale);
				}
			}
			ModeTools.PivotLocation += Drag;
			ModeTools.SnappedLocation += Drag;
		}
	}
	else if (bUsingMayaCam && Input->IsAltPressed())
	{
		InputAxisMayaCam(Viewport, Raw, Drag, Rotation);
	}
	else
	{
		ConvertMovementToDragRot(Raw, Drag, Rotation);
		MoveViewportCamera(Drag * CameraSpeed, Rotation);
	}
	MouseDeltaTracker->ReduceBy(Raw);
	Invalidate(FALSE, FALSE);
}

void FEditorLevelViewportClient::Tick(FLOAT DeltaSeconds)
{
	if (bIsTracking)
	{
		UpdateMouseDelta();
	}
	Input->Tick(DeltaSeconds);
}

void FEditorLevelViewportClient::MouseMove(FViewport* InViewport, INT X, INT Y)
{
	CurrentMousePos = FIntPoint(X, Y);
	if (IsOrtho() && !bIsTracking && InViewport->GetSizeX() && InViewport->GetSizeY())
	{
		FSceneViewFamilyContext Family(InViewport, GetScene(), ShowFlags,
			GWorld->GetTimeSeconds(), GWorld->GetDeltaSeconds(), GWorld->GetRealTimeSeconds());
		FSceneView* View = CalcSceneView(&Family);
		MouseWorldSpacePos = View->ScreenToWorld(View->PixelToScreen(X, Y, 0.5f));
	}
}

EMouseCursor FEditorLevelViewportClient::GetCursor(FViewport* InViewport, INT X, INT Y)
{
	if (bIsTracking)
	{
		return Widget->GetCurrentAxis() != AXIS_None ? MC_SizeAll : MC_Arrow;
	}
	HHitProxy* Hit = InViewport->GetHitProxy(X, Y);
	const EAxis Axis = Hit && Hit->IsA(HWidgetAxis::StaticGetType())
		? static_cast<HWidgetAxis*>(Hit)->Axis : AXIS_None;
	if (Axis != Widget->GetCurrentAxis())
	{
		Widget->SetCurrentAxis(Axis);
		Invalidate(FALSE, FALSE);
	}
	return Hit ? Hit->GetMouseCursor() : MC_Arrow;
}

void UEditorEngine::InvalidateChildViewports(FSceneViewStateInterface* ParentView, UBOOL bInvalidateHitProxies)
{
	for (INT Index = 0; Index < ViewportClients.Num(); ++Index)
	{
		FEditorLevelViewportClient* Client = ViewportClients(Index);
		if (Client->ViewState && Client->ViewState->GetViewParent() == ParentView &&
			!Client->ViewState->IsViewParent())
		{
			Client->Invalidate(FALSE, bInvalidateHitProxies);
		}
	}
}

UBOOL FEditorLevelViewportClient::ComponentIsTouchingSelectionBox(AActor* Actor, UPrimitiveComponent* Component,
	const FBox& Box, UBOOL bConsiderOnlyBSP, UBOOL bMustEncompassEntireComponent)
{
	const FMatrix& Transform = Component->LocalToWorld;
	UBOOL bFoundVertex = FALSE;
	auto CheckVertex = [&](const FVector& Position)
	{
		bFoundVertex = TRUE;
		const UBOOL bInside = FPointBoxIntersection(Transform.TransformFVector(Position), Box);
		return bInside != bMustEncompassEntireComponent;
	};

	if (UBrushComponent* Brush = Cast<UBrushComponent>(Component))
	{
		const EShowFlags Flag = Actor->IsAVolume() ? SHOW_Volumes : SHOW_BSP;
		if ((ShowFlags & Flag) && Brush->Brush && Brush->Brush->Polys)
		{
			const TTransArray<FPoly>& Polygons = Brush->Brush->Polys->Element;
			for (INT PolyIndex = 0; PolyIndex < Polygons.Num(); ++PolyIndex)
			{
				const FPoly& Poly = Polygons(PolyIndex);
				for (INT VertexIndex = 0; VertexIndex < Poly.Vertices.Num(); ++VertexIndex)
				{
					if (CheckVertex(Poly.Vertices(VertexIndex)))
					{
						return !bMustEncompassEntireComponent;
					}
				}
			}
		}
	}
	else if (!bConsiderOnlyBSP && (ShowFlags & SHOW_StaticMeshes) && Component->IsA(UStaticMeshComponent::StaticClass()))
	{
		const UStaticMesh* Mesh = static_cast<UStaticMeshComponent*>(Component)->StaticMesh;
		if (Mesh && Mesh->LODModels.Num())
		{
			const FPositionVertexBuffer& Positions = Mesh->LODModels(0).PositionVertexBuffer;
			for (UINT VertexIndex = 0; VertexIndex < Positions.GetNumVertices(); ++VertexIndex)
			{
				if (CheckVertex(Positions.VertexPosition(VertexIndex)))
				{
					return !bMustEncompassEntireComponent;
				}
			}
		}
	}
	else if (!bConsiderOnlyBSP && (ShowFlags & SHOW_SkeletalMeshes) && Component->IsA(USkeletalMeshComponent::StaticClass()))
	{
		const USkeletalMesh* Mesh = static_cast<USkeletalMeshComponent*>(Component)->SkeletalMesh;
		if (Mesh && Mesh->LODModels.Num())
		{
			const FStaticLODModel& LOD = Mesh->LODModels(0);
			for (INT ChunkIndex = 0; ChunkIndex < LOD.Chunks.Num(); ++ChunkIndex)
			{
				const FSkelMeshChunk& Chunk = LOD.Chunks(ChunkIndex);
				for (INT VertexIndex = 0; VertexIndex < Chunk.RigidVertices.Num(); ++VertexIndex)
				{
					if (CheckVertex(Chunk.RigidVertices(VertexIndex).Position)) return !bMustEncompassEntireComponent;
				}
				for (INT VertexIndex = 0; VertexIndex < Chunk.SoftVertices.Num(); ++VertexIndex)
				{
					if (CheckVertex(Chunk.SoftVertices(VertexIndex).Position)) return !bMustEncompassEntireComponent;
				}
			}
		}
	}
	else if (!bConsiderOnlyBSP && (ShowFlags & SHOW_Sprites) && Component->IsA(USpriteComponent::StaticClass()))
	{
		const USpriteComponent* Sprite = static_cast<USpriteComponent*>(Component);
		if (Sprite->Sprite && ((ShowFlags & SHOW_NavigationNodes) || !Actor->IsA(ANavigationPoint::StaticClass())))
		{
			const FVector Extent(Actor->DrawScale * Sprite->Scale * Max(Sprite->Sprite->SizeX, Sprite->Sprite->SizeY));
			const FBox SpriteBox(Actor->Location - Extent, Actor->Location + Extent);
			return bMustEncompassEntireComponent
				? Box.IsInside(SpriteBox.Min) && Box.IsInside(SpriteBox.Max) : Box.Intersect(SpriteBox);
		}
	}
	return bMustEncompassEntireComponent && bFoundVertex;
}

#endif
