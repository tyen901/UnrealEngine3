#include "Editor.h"
#include "RetailEditorModes.h"
#include "BSPOps.h"

namespace
{
namespace Retail = UE3::RetailUnrealEd;

FVector ClampBrushScale(ABrush* Brush, const FVector& Delta)
{
	const FLOAT MinBrushExtent = 1.0f;
	const FVector Extent = Brush->GetComponentsBoundingBox(TRUE).GetExtent();
	FVector Clamped = Delta;
	for (INT Axis = 0; Axis != 3; ++Axis)
	{
		if ((Delta[Axis] + 1.0f) * Extent[Axis] < MinBrushExtent)
		{
			Clamped[Axis] = MinBrushExtent / Extent[Axis] - 1.0f;
		}
	}

	if (Retail::GEditorModeTools().GetWidgetMode() == Retail::FEditorModeTools::WM_Scale)
	{
		INT MinAxis = 0;
		for (INT Axis = 1; Axis != 3; ++Axis)
		{
			if (Abs(Clamped[Axis]) < Abs(Clamped[MinAxis]))
			{
				MinAxis = Axis;
			}
		}
		const FLOAT Uniform = Clamped[MinAxis];
		return FVector(Uniform, Uniform, Uniform);
	}
	return Clamped;
}

FVector ScaleBrushPoint(ABrush* Brush, const FVector& Point, const FScaleMatrix& Scale)
{
	FVector WorldPoint = Brush->LocalToWorld().TransformFVector(Point);
	WorldPoint -= Retail::GEditorModeTools().PivotLocation;
	WorldPoint += Scale.TransformFVector(WorldPoint);
	WorldPoint += Retail::GEditorModeTools().PivotLocation;
	return Brush->WorldToLocal().TransformFVector(WorldPoint);
}

void ScaleBrush(ABrush* Brush, const FVector& Delta)
{
	const FScaleMatrix Scale(ClampBrushScale(Brush, Delta));
	UModel* Model = Brush->BrushComponent->Brush;
	if (Model && Model->Polys)
	{
		for (INT PolyIndex = 0; PolyIndex != Model->Polys->Element.Num(); ++PolyIndex)
		{
			FPoly& Poly = Model->Polys->Element(PolyIndex);
			FBox Before(0);
			for (INT Index = 0; Index != Poly.Vertices.Num(); ++Index)
			{
				Before += Brush->LocalToWorld().TransformFVector(Poly.Vertices(Index));
			}

			for (INT Index = 0; Index != Poly.Vertices.Num(); ++Index)
			{
				Poly.Vertices(Index) = ScaleBrushPoint(Brush, Poly.Vertices(Index), Scale);
			}

			FBox After(0);
			for (INT Index = 0; Index != Poly.Vertices.Num(); ++Index)
			{
				After += Brush->LocalToWorld().TransformFVector(Poly.Vertices(Index));
			}

			Poly.Base = ScaleBrushPoint(Brush, Poly.Base, Scale);
			const FVector BeforeExtent = Before.GetExtent();
			const FVector AfterExtent = After.GetExtent();
			for (INT Axis = 0; Axis != 3; ++Axis)
			{
				if (AfterExtent[Axis] != 0.0f)
				{
					const FLOAT Ratio = BeforeExtent[Axis] / AfterExtent[Axis];
					if (Ratio != 0.0f)
					{
						Poly.TextureU[Axis] *= Ratio;
						Poly.TextureV[Axis] *= Ratio;
					}
				}
			}

			Poly.Normal = FVector(0, 0, 0);
			Poly.Finalize(Brush, 0);
		}

		FBSPOps::FinalizeTransformedBrush(Brush);
	}
}
}

void UEditorEngine::ApplyDeltaToActor(AActor* Actor, UBOOL bDelta, const FVector* Translation,
	const FRotator* Rotation, const FVector* Scaling, UBOOL bAltDown, UBOOL bShiftDown, UBOOL bControlDown) const
{
	Actor->Modify(FALSE);

	// Volumes keep their actor transform callbacks rather than directly changing their polygons.
	ABrush* Brush = Actor->IsABrush() && !Actor->IsA(AVolume::StaticClass()) ? static_cast<ABrush*>(Actor) : NULL;
	if (Brush && Brush->BrushComponent && Brush->BrushComponent->Brush)
	{
		Brush->BrushComponent->Brush->Polys->Element.ModifyAllItems();
	}

	if (Rotation && (!bDelta || !Rotation->IsZero()))
	{
		if (Brush)
		{
			FBSPOps::RotateBrushVerts(Brush, *Rotation, TRUE);
		}
		else if (bDelta)
		{
			Actor->EditorApplyRotation(*Rotation, bAltDown, bShiftDown, bControlDown);
		}
		else
		{
			Actor->SetRotation(*Rotation);
		}

		if (bDelta)
		{
			FVector Location = Actor->Location - Retail::GEditorModeTools().PivotLocation;
			Location = FRotationMatrix(*Rotation).TransformFVector(Location);
			Actor->Location = Location + Retail::GEditorModeTools().PivotLocation;
		}
	}

	if (Translation)
	{
		if (bDelta)
		{
			Actor->EditorApplyTranslation(*Translation, bAltDown, bShiftDown, bControlDown);
		}
		else
		{
			Actor->SetLocation(*Translation);
		}
	}

	const FLOAT ScaleTolerance = 0.000001f;
	if (Scaling && (!bDelta || !Scaling->IsNearlyZero(ScaleTolerance)))
	{
		if (Brush)
		{
			ScaleBrush(Brush, *Scaling);
		}
		else if (bDelta)
		{
			const FScaleMatrix Scale(*Scaling);
			Actor->EditorApplyScale(*Scaling, Scale, &Retail::GEditorModeTools().PivotLocation,
				bAltDown, bShiftDown, bControlDown);
		}
		else
		{
			Actor->DrawScale3D = *Scaling;
		}

		Actor->ClearComponents();
	}

	Actor->MarkPackageDirty(TRUE);
	Actor->AActor::InvalidateLightingCache();
	Actor->PostEditMove(FALSE);
	Actor->ForceUpdateComponents(FALSE, TRUE);
}
