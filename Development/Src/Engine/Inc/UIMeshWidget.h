#pragma once

#if UE3_RETAIL_TD
#include "UIObject.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIMeshWidget : public UUIObject
{
public:
	class UStaticMeshComponent* Mesh;

	void InitializeScenePrimitives(FSceneInterface* PrimitiveScene) override;
	void UpdateWidgetPrimitives(FSceneInterface* PrimitiveScene) override;

	DECLARE_CLASS(UUIMeshWidget, UUIObject, CLASS_Placeable | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)
};
#endif
