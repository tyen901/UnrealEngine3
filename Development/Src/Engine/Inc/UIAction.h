#pragma once

#if UE3_RETAIL_TD
#include "EngineSequenceClassesProfile.h"
#include "EngineUserInterfaceClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIScreenObject;
class UUIScene;
struct FUIDataStoreBinding;
class IUIListElementProvider;

class UUIAction : public USequenceAction
{
public:
	INT GamepadID;
	BITFIELD bAutoTargetOwner : 1;

	UUIScreenObject* GetOwner();
	UUIScene* GetOwnerScene();
	const FString GetEdHelperClassName() const override;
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
class UUIAction_DataStore : public UUIAction
{
public:
	INT BindingIndex;

	DECLARE_ABSTRACT_CLASS(UUIAction_DataStore, UUIAction, 0, Engine)
};

class UUIAction_GetCellValue : public UUIAction_DataStore
{
public:
	INT CollectionIndex;
	FName CellFieldName;
	FStringNoInit CellFieldMarkup;
	FStringNoInit CellFieldStringValue;
	USurface* CellFieldImageValue;
	FUIRangeData CellFieldRangeValue;

	void Activated() override;

	DECLARE_CLASS(UUIAction_GetCellValue, UUIAction_DataStore, 0, Engine)

protected:
	UBOOL TryReadCell(const FUIDataStoreBinding& Binding, IUIListElementProvider* Provider,
		INT ElementIndex);
};
#endif
