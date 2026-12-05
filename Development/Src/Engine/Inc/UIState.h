#pragma once

#if UE3_RETAIL_TD
#include "EngineUserInterfaceClasses.h"
#include "UIEventContainer.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIStateSequence;

class UUIState : public UUIRoot, public IUIEventContainer
{
public:
	UUIStateSequence* StateSequence;
	TArrayNoInit<FInputKeyAction> StateInputActions;
	TArrayNoInit<FInputKeyAction> DisabledInputActions;
	FName MouseCursorName;
	BYTE PlayerIndexMask;
	BYTE StackPriority;

	UBOOL IsActiveForPlayer(INT PlayerIndex) const;
	virtual void AddInputAction(const FInputKeyAction& Action);
	virtual void RemoveInputAction(const FInputKeyAction& Action);
	virtual void InitializeStateSequence();
	virtual void CreateStateSequence(FName SequenceName);
	virtual UBOOL Activate(UUIScreenObject* Target, INT PlayerIndex);
	virtual UBOOL Deactivate(UUIScreenObject* Target, INT PlayerIndex);
	virtual void OnActivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPushedState);
	virtual void OnDeactivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPoppedState);
	virtual void ReorderStateStack(INT PlayerIndex, UBOOL bNotify);
	UObject* GetUObjectInterfaceUIEventContainer() override { return this; }
	void GetUIEvents(TArray<UUIEvent*>& OutEvents, UClass* LimitClass) override;
	UBOOL AddSequenceObject(USequenceObject* NewObject, UBOOL bRecurse) override;
	void RemoveSequenceObject(USequenceObject* ObjectToRemove) override;
	void RemoveSequenceObjects(const TArray<USequenceObject*>& ObjectsToRemove) override;

	DECLARE_FUNCTION(execIsActiveForPlayer);
	DECLARE_FUNCTION(execGetUIEvents);
	DECLARE_FUNCTION(execAddSequenceObject);
	DECLARE_FUNCTION(execRemoveSequenceObject);
	DECLARE_FUNCTION(execRemoveSequenceObjects);

	DECLARE_ABSTRACT_CLASS(UUIState, UUIRoot, 0, Engine)

protected:
	void EnterState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPushedState);
	void RestoreStackPriority();
};

class UUIState_Active : public UUIState
{
public:
	UBOOL Activate(UUIScreenObject* Target, INT PlayerIndex) override;
	UBOOL Deactivate(UUIScreenObject* Target, INT PlayerIndex) override;
	void OnActivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPushedState) override;
	void OnDeactivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPoppedState) override;

	DECLARE_CLASS(UUIState_Active, UUIState, 0, Engine)
};

class UUIState_Pressed : public UUIState
{
public:
	void OnActivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPushedState) override;
	DECLARE_CLASS(UUIState_Pressed, UUIState, 0, Engine)
};

class UUIState_Disabled : public UUIState
{
public:
	DECLARE_CLASS(UUIState_Disabled, UUIState, 0, Engine)
};

class UUIState_Enabled : public UUIState
{
public:
	DECLARE_CLASS(UUIState_Enabled, UUIState, 0, Engine)
};

class UUIState_Focused : public UUIState
{
public:
	void OnActivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPushedState) override;
	void OnDeactivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPoppedState) override;

	DECLARE_CLASS(UUIState_Focused, UUIState, 0, Engine)
};
class UUIState_TargetedTab : public UUIState
{
public:
	DECLARE_CLASS(UUIState_TargetedTab, UUIState, CLASS_EditInlineNew | CLASS_HasInstancedProps, Engine)
};
#endif
