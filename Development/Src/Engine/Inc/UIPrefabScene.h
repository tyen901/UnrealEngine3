#pragma once

#include "UIScene.h"

#if UE3_RETAIL_TD
#include "FCallbackDevice.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIPrefabScene : public UUIScene, public FCallbackEventDevice
{
public:
	INT InsertChild(UUIObject* NewChild, INT InsertIndex = INDEX_NONE, UBOOL bRenameExisting = FALSE) override;

	void ActivateScene(UBOOL bInitialActivation) override;
	void DeactivateScene() override;
	void Send(ECallbackEventType Event) override;

	DECLARE_CLASS(UUIPrefabScene, UUIScene, 0, Engine)
};
#endif
