#pragma once

#if UE3_RETAIL_TD
#include "EngineSequenceClassesProfile.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIScreenObject;
class UUIScene;

class UUIAction : public USequenceAction
{
public:
	INT GamepadID;
	BITFIELD bAutoTargetOwner : 1;

	UUIScreenObject* GetOwner();
	UUIScene* GetOwnerScene();
	void InitializeLinkedVariableValues() override;
	void Activated() override;
	void DeActivated() override;

	DECLARE_FUNCTION(execGetOwner);
	DECLARE_FUNCTION(execGetOwnerScene);

	DECLARE_ABSTRACT_CLASS(UUIAction, USequenceAction, 0, Engine)
};

class UUIAction_Scene : public UUIAction
{
public:
	UUIScene* Scene;

	void InitializeLinkedVariableValues() override;

	DECLARE_ABSTRACT_CLASS(UUIAction_Scene, UUIAction, 0, Engine)
};

class UUIAction_GetValue : public UUIAction
{
public:
	DECLARE_ABSTRACT_CLASS(UUIAction_GetValue, UUIAction, 0, Engine)
};
#endif
