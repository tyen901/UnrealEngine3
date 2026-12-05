/*=============================================================================
	UnEdCsgSurface.cpp: Synchronize edited BSP surfaces with their brush.
=============================================================================*/

#include "../Inc/Editor.h"
#include "RetailEditorMapIO.h"

#if UE3_RETAIL_NATIVE_LOOKUP
class ULightingChannelsObject : public UObject
{
public:
	DECLARE_BASE_CLASS(ULightingChannelsObject, UObject, 0, CASTCLASS_None, Editor)
	DECLARE_SERIALIZER_AND_DTOR(ULightingChannelsObject)
	DECLARE_INTRINSIC_CONSTRUCTOR(ULightingChannelsObject)
	enum { IsIntrinsic = 0 };

	FLightingChannelContainer LightingChannels;
};

IMPLEMENT_CLASS(ULightingChannelsObject)
static_assert(sizeof(ULightingChannelsObject) == 0x40);
static_assert(offsetof(ULightingChannelsObject, LightingChannels) == 0x3c);

namespace UE3::RetailEditor
{
UClass* StaticClassLightingChannelsObject() { return ULightingChannelsObject::StaticClass(); }
}
#endif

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
