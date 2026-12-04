#include "EnginePrivate.h"
#include "BSPOps.h"
#include "../../UnrealEd/Inc/Editor.h"
#include "../../UnrealEd/Inc/UnEdViewport.h"
#include "../../UnrealEd/Inc/ScopedTransaction.h"
#include "../Inc/RetailGeometryMode.h"

namespace UE3::RetailUnrealEd
{
namespace
{
constexpr FLOAT OrthoMarkerDepth = 64.0f;

void ReadMarkers(TArray<AClipMarker*>& Markers)
{
	for (FActorIterator It; It; ++It)
	{
		if (AClipMarker* Marker = Cast<AClipMarker>(*It))
		{
			Markers.AddItem(Marker);
		}
	}
}

void DestroyMarkers(const TArray<AClipMarker*>& Markers)
{
	for (INT Index = 0; Index < Markers.Num(); ++Index)
	{
		GWorld->EditorDestroyActor(Markers(Index), TRUE);
	}
}

void BuildClippingBrush(ABrush& Brush, const FPlane& Plane)
{
	Brush.Location = FVector(0, 0, 0);
	Brush.PrePivot = FVector(0, 0, 0);
	Brush.Brush->Polys->Element.Empty();

	const FPoly Front = FPoly::BuildInfiniteFPoly(Plane.Flip());
	const FPoly Back = FPoly::BuildInfiniteFPoly(Plane);
	FVector Vertices[8];
	for (INT Index = 0; Index < 4; ++Index)
	{
		Vertices[Index] = Front.Vertices(Index);
		Vertices[Index + 4] = Back.Vertices(Index) - Back.Normal * WORLD_MAX;
	}

	static const BYTE FaceIndices[][4] =
	{
		{0, 1, 2, 3}, {4, 5, 6, 7},
		{1, 0, 7, 6}, {2, 1, 6, 5}, {3, 2, 5, 4}, {0, 3, 4, 7},
	};
	for (const auto& Face : FaceIndices)
	{
		FPoly* Poly = new(Brush.Brush->Polys->Element) FPoly;
		Poly->Base = Vertices[Face[0]];
		for (BYTE VertexIndex : Face)
		{
			Poly->Vertices.AddItem(Vertices[VertexIndex]);
		}
		Poly->Finalize(&Brush, FALSE);
	}
	Brush.Brush->BuildBound();
}

ABrush* ClipBrush(ABrush& Source, const FPlane& Plane)
{
	TGuardValue<ULevel*> Level(GWorld->CurrentLevel, Source.GetLevel());
	ABrush* Result = GWorld->SpawnBrush();
	Result->Brush = new(Source.GetOuter(), NAME_None, RF_NotForClient | RF_NotForServer) UModel(NULL, TRUE);
	Result->BrushComponent->Brush = Result->Brush;
	BuildClippingBrush(*Result, Plane);

	FBSPOps::bspBuild(Source.Brush, FBSPOps::BSP_Optimal, 15, 70, TRUE, 0);
	FBSPOps::bspRefresh(Source.Brush, TRUE);
	FBSPOps::bspBuildBounds(Source.Brush);
	GEditor->bspBrushCSG(Result, Source.Brush, 0, CSG_Intersect, FALSE, FALSE, TRUE);
	FBSPOps::bspUnlinkPolys(Result->Brush);

	if (Result->Brush->Polys->Element.Num() < 4)
	{
		GWorld->EditorDestroyActor(Result, TRUE);
		return NULL;
	}

	Result->CopyPosRotScaleFrom(&Source);
	Result->CsgOper = Source.CsgOper;
	Result->PolyFlags = Source.PolyFlags;

	if (Source.IsABuilderBrush())
	{
		Source.Modify();
		FBSPOps::csgCopyBrush(&Source, Result, 0, 0, FALSE, TRUE);
		GWorld->EditorDestroyActor(Result, FALSE);
		return &Source;
	}

	TArray<AActor*>& Actors = GWorld->CurrentLevel->Actors;
	const INT OldBrushIndex = Actors.FindItemIndex(&Source);
	check(OldBrushIndex != INDEX_NONE);
	Actors.RemoveItem(Result);
	Actors.InsertItem(Result, OldBrushIndex + 1);
	return Result;
}

ELevelViewportType GetClipViewportType()
{
	return GLastKeyLevelEditingViewportClient ? GLastKeyLevelEditingViewportClient->ViewportType : LVT_Perspective;
}

bool GetClipPlaneVertices(const TArray<AClipMarker*>& Markers, ELevelViewportType Viewport, FVector (&Vertices)[3])
{
	const bool bOrtho = Viewport == LVT_OrthoXY || Viewport == LVT_OrthoXZ || Viewport == LVT_OrthoYZ;
	if (Markers.Num() < (bOrtho ? 2 : 3))
	{
		return false;
	}

	Vertices[0] = Markers(0)->Location;
	Vertices[1] = Markers(1)->Location;
	if (Markers.Num() >= 3)
	{
		Vertices[2] = Markers(2)->Location;
	}
	else
	{
		Vertices[2] = Vertices[0];
		switch (Viewport)
		{
		case LVT_OrthoXY: Vertices[2].Z -= OrthoMarkerDepth; break;
		case LVT_OrthoXZ: Vertices[2].Y -= OrthoMarkerDepth; break;
		case LVT_OrthoYZ: Vertices[2].X -= OrthoMarkerDepth; break;
		default: check(FALSE);
		}
	}
	return true;
}
}

UBOOL UGeomModifier_Clip::Supports(INT SelectionType)
{
	return SelectionType == GST_Object;
}

UBOOL UGeomModifier_Clip::InputKey(FEditorLevelViewportClient* ViewportClient, FViewport* Viewport, FName Key, EInputEvent Event)
{
	if (!ViewportClient->IsOrtho() || Event != IE_Pressed || Key != KEY_RightMouseButton)
	{
		return FALSE;
	}
	const UBOOL bCtrl = Viewport->KeyState(KEY_LeftControl) || Viewport->KeyState(KEY_RightControl);
	const UBOOL bShift = Viewport->KeyState(KEY_LeftShift) || Viewport->KeyState(KEY_RightShift);
	const UBOOL bAlt = Viewport->KeyState(KEY_LeftAlt) || Viewport->KeyState(KEY_RightAlt);
	if (!bCtrl || bShift || bAlt)
	{
		return FALSE;
	}

	TArray<AClipMarker*> Markers;
	ReadMarkers(Markers);
	if (Markers.Num() == 2)
	{
		DestroyMarkers(Markers);
	}
	GEditor->Exec(TEXT("ACTOR ADD CLASS=CLIPMARKER SNAP=1"), *GLog);
	return TRUE;
}

UBOOL UGeomModifier_Clip::OnApply()
{
	FEdModeGeometry* Mode = GetActiveGeometryMode();
	check(Mode);
	USelection* Selection = GEditor->GetSelectedActors();
	TArray<ABrush*> Brushes;
	for (FSelectionIterator It(*Selection); It; ++It)
	{
		if (ABrush* Brush = Cast<ABrush>(*It))
		{
			Brushes.AddItem(Brush);
		}
	}
	if (!Brushes.Num() || !GLastKeyLevelEditingViewportClient)
	{
		return FALSE;
	}

	TArray<AClipMarker*> Markers;
	ReadMarkers(Markers);
	FVector Vertices[3];
	if (!GetClipPlaneVertices(Markers, GetClipViewportType(), Vertices))
	{
		GeomError(LocalizeUnrealEd(TEXT("Error_NotEnoughClipMarkers")));
		DestroyMarkers(Markers);
		return FALSE;
	}

	const TGuardValue<ECoordSystem> CoordSystem(GEditorModeTools().CoordSystem, COORD_Local);
	const FScopedTransaction Transaction(*LocalizeUnrealEd(TEXT("BrushClip")));
	TArray<ABrush*> Results;
	for (INT Index = 0; Index < Brushes.Num(); ++Index)
	{
		ABrush& Source = *Brushes(Index);
		const FMatrix Local = Source.WorldToLocal();
		const FVector First = Local.TransformFVector(Vertices[0]);
		const FVector Second = Local.TransformFVector(Vertices[1]);
		const FVector Third = Local.TransformFVector(Vertices[2]);
		FVector Normal = (Second - First) ^ (Third - First);
		if (!Normal.Normalize())
		{
			GeomError(LocalizeUnrealEd(TEXT("Error_ClipUnableToComputeNormal")));
			DestroyMarkers(Markers);
			return FALSE;
		}

		FPlane Plane(First, bFlipNormal ? -Normal : Normal);
		const UBOOL bBuilder = Source.IsABuilderBrush();
		ABrush* Result = ClipBrush(Source, Plane);
		if (Result)
		{
			Results.AddItem(Result);
		}
		if (bSplit && (!bBuilder || !Result))
		{
			ClipBrush(Source, Plane.Flip());
		}
		if (!bBuilder)
		{
			GWorld->EditorDestroyActor(&Source, TRUE);
		}
	}

	Selection->DeselectAll();
	for (INT Index = 0; Index < Results.Num(); ++Index)
	{
		Selection->Select(Results(Index));
	}
	DestroyMarkers(Markers);
	Mode->GetFromSource();
	if (Mode->FinalizeSourceData())
	{
		Mode->GetFromSource();
	}
	return TRUE;
}
}
