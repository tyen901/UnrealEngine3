#pragma once

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class WxLensFlareEditor;

#pragma pack(push, 4)
class ULensFlarePreviewComponent : public UPrimitiveComponent
{
	DECLARE_CLASS(ULensFlarePreviewComponent,UPrimitiveComponent,0,UnrealEd)
	WxLensFlareEditor* LensFlareEditorPtr;
	virtual void Render(const FSceneView* View, FPrimitiveDrawInterface* PDI);
};
#pragma pack(pop)
