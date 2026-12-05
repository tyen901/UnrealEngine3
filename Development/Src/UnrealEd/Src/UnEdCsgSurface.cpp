/*=============================================================================
	UnEdCsgSurface.cpp: Synchronize edited BSP surfaces with their brush.
=============================================================================*/

#include "../Inc/Editor.h"
#include "RetailEditorMapIO.h"

void UE3::RetailUnrealEd::UpdateBrushPolyFromSurface(UModel* Model, INT iSurf, INT UpdateTexCoords)
{
	const FBspSurf& Surf = Model->Surfs(iSurf);
	if (!Surf.Actor)
		return;

	ABrush* Brush = Surf.Actor;
	TTransArray<FPoly>& Polys = Brush->Brush->Polys->Element;
	const DWORD NoEditFlags = PF_Memorized | PF_Selected | PF_EdProcessed | PF_EdCut;
	for (INT Index = Surf.iBrushPoly; Index < Polys.Num(); ++Index)
	{
		FPoly& Poly = Polys(Index);
		if (Index != Surf.iBrushPoly && Poly.iLink != Surf.iBrushPoly)
			continue;

		Polys.ModifyItem(Index);
		Poly.Material = Surf.Material;
		Poly.PolyFlags = Surf.PolyFlags & ~NoEditFlags;
		if (UpdateTexCoords)
		{
			Poly.Base = (Model->Points(Surf.pBase) - Brush->Location) + Brush->PrePivot;
			Poly.TextureU = Model->Vectors(Surf.vTextureU);
			Poly.TextureV = Model->Vectors(Surf.vTextureV);
		}
	}

	Model->InvalidSurfaces = TRUE;
}
