#include "EnginePrivate.h"
#include "UIMeshWidget.h"
#include "UnStaticMesh.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIMeshWidget)

static_assert(sizeof(UUIMeshWidget) == 0x3e0);
static_assert(offsetof(UUIMeshWidget, Mesh) == 0x3dc);

void UUIMeshWidget::InitializeScenePrimitives(FSceneInterface* PrimitiveScene)
{
	if (Mesh)
	{
		Mesh->ConditionalDetach(FALSE);
		Mesh->ConditionalAttach(PrimitiveScene, NULL, GetRenderTransform());
	}
	Super::InitializeScenePrimitives(PrimitiveScene);
}

void UUIMeshWidget::UpdateWidgetPrimitives(FSceneInterface*)
{
	if (Mesh)
	{
		const FMatrix Transform = GetPrimitiveTransform(this, FALSE, TRUE, TRUE);
		Mesh->SetHiddenGame(bHidden);
		Mesh->SetHiddenEditor(bHidden);
		Mesh->ConditionalUpdateTransform(Transform);
	}
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIMeshWidget()
{
	return UUIMeshWidget::StaticClass();
}
}
#endif
