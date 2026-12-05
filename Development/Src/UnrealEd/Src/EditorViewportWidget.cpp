/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "RetailEditorFrame.h"
#include "RetailEditorModes.h"
#else
#include "UnrealEd.h"
#endif

FWidget::FWidget()
{
	AxisColorX = FColor(255,0,0);
	AxisColorY = FColor(0,255,0);
	AxisColorZ = FColor(0,0,255);
	PlaneColorXY = FColor(255,255,0);
	CurrentColor = FColor(255,255,0);

	AxisMaterialX = (UMaterial*)UObject::StaticLoadObject( UMaterial::StaticClass(),NULL,TEXT("EditorMaterials.WidgetMaterial_X"),NULL,LOAD_None,NULL );
	AxisMaterialY = (UMaterial*)UObject::StaticLoadObject( UMaterial::StaticClass(),NULL,TEXT("EditorMaterials.WidgetMaterial_Y"),NULL,LOAD_None,NULL );
	AxisMaterialZ = (UMaterial*)UObject::StaticLoadObject( UMaterial::StaticClass(),NULL,TEXT("EditorMaterials.WidgetMaterial_Z"),NULL,LOAD_None,NULL );
#if UE3_RETAIL_TD
	PlaneMaterialXY = NULL;
	GridMaterial = NULL;
#else
	PlaneMaterialXY = (UMaterial*)UObject::StaticLoadObject( UMaterial::StaticClass(),NULL,TEXT("EditorMaterials.WidgetVertexColorMaterial"),NULL,LOAD_None,NULL );
	GridMaterial = (UMaterial*)UObject::StaticLoadObject( UMaterial::StaticClass(),NULL,TEXT("EditorMaterials.WidgetGridVertexColorMaterial_Mat"),NULL,LOAD_None,NULL );
	if (!GridMaterial)
	{
		GridMaterial = PlaneMaterialXY;
	}
#endif
	CurrentMaterial = (UMaterial*)UObject::StaticLoadObject( UMaterial::StaticClass(),NULL,TEXT("EditorMaterials.WidgetMaterial_Current"),NULL,LOAD_None,NULL );

	CurrentAxis = AXIS_None;

	CustomCoordSystem = FMatrix::Identity;

	bAbsoluteTranslationInitialOffsetCached = FALSE;
	InitialTranslationOffset = FVector(0,0,0);
	InitialTranslationPosition = FVector(0, 0, 0);

	bDragging = FALSE;
	bSnapEnabled = FALSE;
}

#if UE3_RETAIL_TD

namespace
{
constexpr FLOAT WidgetPlaneHandle = 16.f;
constexpr FLOAT WidgetStemLength = 48.f;
constexpr FLOAT WidgetRotateRadius = 48.f;
constexpr INT WidgetCircleSides = 24;
}

void FWidget::Render(const FSceneView* View, FPrimitiveDrawInterface* PDI)
{
	const UE3::RetailUnrealEd::FEditorModeTools& Tools = UE3::RetailUnrealEd::GEditorModeTools();
	if (!Tools.GetShowWidget() || !Tools.PivotShown || Tools.GetWidgetMode() == UE3::RetailUnrealEd::FEditorModeTools::WM_None)
	{
		return;
	}

	const FVector& Pivot = Tools.PivotLocation;
	const FVector4 ScreenPivot = View->WorldToScreen(Pivot);
	if (!View->ScreenToPixel(ScreenPivot, Origin))
	{
		return;
	}

	CustomCoordSystem = FMatrix::Identity;
	if (Tools.CoordSystem == COORD_Local)
	{
		if (const AActor* Actor = GEditor->GetSelectedActors()->GetTop<AActor>())
		{
			CustomCoordSystem = FRotationMatrix(Actor->Rotation);
		}
	}

	const FLOAT Scale = ScreenPivot.W * (4.f / View->SizeX / View->ProjectionMatrix.M[0][0]);
	const FVector Axis[] = {CustomCoordSystem.GetAxis(0), CustomCoordSystem.GetAxis(1), CustomCoordSystem.GetAxis(2)};
	const EAxis Mask[] = {AXIS_X, AXIS_Y, AXIS_Z};
	const FColor Colors[] = {AxisColorX, AxisColorY, AxisColorZ};
	FVector2D* Endpoints[] = {&XAxisEnd, &YAxisEnd, &ZAxisEnd};
	UBOOL VisibleAxis[] = {FALSE, FALSE, FALSE};
	const INT Mode = Tools.GetWidgetMode();

	for (INT Index = 0; Index < 3; ++Index)
	{
		const INT Next = (Index + 1) % 3;
		const INT Last = (Index + 2) % 3;
		const FVector End = Pivot + Axis[Index] * (WidgetStemLength * Scale);
		FVector2D& ScreenEnd = *Endpoints[Index];
		ScreenEnd = Origin;
		View->ScreenToPixel(View->WorldToScreen(End), ScreenEnd);
		VisibleAxis[Index] = (ScreenEnd - Origin).SizeSquared() > KINDA_SMALL_NUMBER;

		if (Mode != WM_Rotate && !VisibleAxis[Index])
		{
			continue;
		}

		const FColor Color = CurrentAxis & Mask[Index] ? CurrentColor : Colors[Index];
		PDI->SetHitProxy(new HWidgetAxis(Mask[Index]));
		if (Mode == WM_Rotate)
		{
			DrawCircle(PDI, Pivot, Axis[Next], Axis[Last], Color, WidgetRotateRadius * Scale,
				WidgetCircleSides, SDPG_UnrealEdForeground);
		}
		else if (Mode == WM_Scale || Mode == WM_ScaleNonUniform)
		{
			PDI->DrawLine(Pivot, End, Color, SDPG_UnrealEdForeground);
			const FVector Extent(4.f * Scale);
			DrawWireBox(PDI, FBox(End - Extent, End + Extent), Color, SDPG_UnrealEdForeground);
		}
		else
		{
			const FMatrix Arrow(Axis[Index], Axis[Next], Axis[Last], Pivot);
			DrawDirectionalArrow(PDI, Arrow, Color, WidgetStemLength * Scale, 4.f * Scale, SDPG_UnrealEdForeground);
		}
		PDI->SetHitProxy(NULL);
	}

	if (Mode == WM_Translate || Mode == WM_ScaleNonUniform)
	{
		for (INT Index = 0; Index < 3; ++Index)
		{
			const INT Next = (Index + 1) % 3;
			if (VisibleAxis[Index] && VisibleAxis[Next])
			{
				const FVector First = Axis[Index] * (WidgetPlaneHandle * Scale);
				const FVector Second = Axis[Next] * (WidgetPlaneHandle * Scale);
				PDI->SetHitProxy(new HWidgetAxis(static_cast<EAxis>(Mask[Index] | Mask[Next])));
				PDI->DrawLine(Pivot + First, Pivot + First + Second, Colors[Index], SDPG_UnrealEdForeground);
				PDI->DrawLine(Pivot + First + Second, Pivot + Second, Colors[Next], SDPG_UnrealEdForeground);
				PDI->SetHitProxy(NULL);
			}
		}
	}
}
#endif

#if UE3_RETAIL_TD
void FWidget::ConvertMouseMovementToAxisMovement( FEditorLevelViewportClient*, const FVector&, const FVector& InDiff, FVector& InDrag, FRotator& InRotation, FVector& InScale )
{
	FVector2D AxisEnd = Origin;
	FVector Diff = InDiff;

	InDrag = FVector(0,0,0);
	InRotation = FRotator(0,0,0);
	InScale = FVector(0,0,0);

	// Get the end of the axis (in screen space) based on which axis is being pulled

	switch( CurrentAxis )
	{
		case AXIS_X:	AxisEnd = XAxisEnd;		break;
		case AXIS_Y:	AxisEnd = YAxisEnd;		break;
		case AXIS_Z:	AxisEnd = ZAxisEnd;		break;
		case AXIS_XY:	AxisEnd = Diff.X != 0 ? XAxisEnd : YAxisEnd;		break;
		case AXIS_XZ:	AxisEnd = Diff.X != 0 ? XAxisEnd : ZAxisEnd;		break;
		case AXIS_YZ:	AxisEnd = Diff.X != 0 ? YAxisEnd : ZAxisEnd;		break;
		case AXIS_XYZ:	AxisEnd = Diff.X != 0 ? YAxisEnd : ZAxisEnd;		break;
		default:
			break;
	}

	// Screen space Y axis is inverted

	Diff.Y *= -1;

	// Get the directions of the axis (on the screen) and the mouse drag direction (in screen space also).

	FVector2D AxisDir = AxisEnd - Origin;
	AxisDir.Normalize();

	// Use the most dominant axis the mouse is being dragged along

	INT idx = 0;
	if( Abs(Diff.X) < Abs(Diff.Y) )
		idx = 1;

	FLOAT Val = Diff[idx];

	// If the axis dir is negative, it is pointing in the negative screen direction.  In this situation, the mouse
	// drag must be inverted so that you are still dragging in the right logical direction.
	//
	// For example, if the X axis is pointing left and you drag left, this will ensure that the widget moves left.

	if( AxisDir[idx] < 0 )
		Val *= -1;

	// Honor INI option to invert Z axis movement on the widget

	if( idx == 1 && (CurrentAxis&AXIS_Z) && GEditor->InvertwidgetZAxis )
	{
		Val *= -1;
	}

	const FMatrix& InputCoordSystem = CustomCoordSystem;

	switch( static_cast<INT>(UE3::RetailUnrealEd::GEditorModeTools().GetWidgetMode()) )
	{
		case WM_Translate:
			switch( CurrentAxis )
			{
				case AXIS_X:	InDrag = FVector( Val, 0, 0 );	break;
				case AXIS_Y:	InDrag = FVector( 0, Val, 0 );	break;
				case AXIS_Z:	InDrag = FVector( 0, 0, -Val );	break;
				case AXIS_XY:	InDrag = ( InDiff.X != 0 ? FVector( Val, 0, 0 ) : FVector( 0, Val, 0 ) );	break;
				case AXIS_XZ:	InDrag = ( InDiff.X != 0 ? FVector( Val, 0, 0 ) : FVector( 0, 0, -Val ) );	break;
				case AXIS_YZ:	InDrag = ( InDiff.X != 0 ? FVector( 0, Val, 0 ) : FVector( 0, 0, -Val ) );	break;
			}

			InDrag = InputCoordSystem.TransformNormal( InDrag );
			break;

		case WM_Rotate:
			{
				FVector Axis(0.f);
				switch( CurrentAxis )
				{
					case AXIS_X:	Axis = FVector( 1, 0, 0 );	break;
					case AXIS_Y:	Axis = FVector( 0, 1, 0 );	break;
					case AXIS_Z:	Axis = FVector( 0, 0, 1 );	break;
				}

				Axis = CustomCoordSystem.TransformNormal( Axis );

				FLOAT RotationSpeed = (2.f*(FLOAT)PI)/65535.f;
				FQuat DeltaQ = FQuat(Axis, Val*RotationSpeed);

				InRotation = FRotator(DeltaQ);
			}
			break;

		case WM_Scale:
			InScale = FVector( Val, Val, Val );
			break;

		case WM_ScaleNonUniform:
		{
			FVector Axis(0.f);
			switch( CurrentAxis )
			{
				case AXIS_X:	Axis = FVector( 1, 0, 0 );	break;
				case AXIS_Y:	Axis = FVector( 0, 1, 0 );	break;
				case AXIS_Z:	Axis = FVector( 0, 0, 1 );	break;
				case AXIS_XY:	Axis = ( InDiff.X != 0 ? FVector( 1, 0, 0 ) : FVector( 0, 1, 0 ) );	break;
				case AXIS_XZ:	Axis = ( InDiff.X != 0 ? FVector( 1, 0, 0 ) : FVector( 0, 0, 1 ) );	break;
				case AXIS_YZ:	Axis = ( InDiff.X != 0 ? FVector( 0, 1, 0 ) : FVector( 0, 0, 1 ) );	break;
				case AXIS_XYZ:	Axis = FVector( 1, 1, 1 ); break;
			}

			InScale = Axis * Val;
		}
		break;

		default:
			break;
	}

}
#endif
