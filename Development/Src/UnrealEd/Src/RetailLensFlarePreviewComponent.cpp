#include "EnginePrivate.h"
#include "RetailLensFlarePreviewComponent.h"

IMPLEMENT_CLASS(ULensFlarePreviewComponent);
static_assert(sizeof(ULensFlarePreviewComponent) == 0x1c0);
static_assert(offsetof(ULensFlarePreviewComponent, LensFlareEditorPtr) == 0x1bc);

void ULensFlarePreviewComponent::Render(const FSceneView*, FPrimitiveDrawInterface*)
{
}

namespace UE3::RetailUnrealEd
{
UClass* StaticClassLensFlarePreviewComponent()
{
	return ULensFlarePreviewComponent::StaticClass();
}
}
