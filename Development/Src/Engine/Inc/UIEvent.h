#pragma once

#if UE3_RETAIL_TD
#include "EngineSequenceClassesProfile.h"
#include "EngineUserInterfaceClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIScreenObject;
class UUIScene;

class UUIEvent : public USequenceEvent
{
public:
	UUIScreenObject* EventOwner;
	UObject* EventActivator;
	FStringNoInit Description;
	BITFIELD bShouldRegisterEvent:1;
	BITFIELD bPropagateEvent:1;
	FScriptDelegate __AllowEventActivation__Delegate;

	UUIScreenObject* GetOwner();
	UUIScene* GetOwnerScene();
	const FString GetEdHelperClassName() const override;
	void InitializeLinkedVariableValues() override;
	virtual UBOOL CanBeActivated(INT ControllerIndex, UUIScreenObject* InEventOwner, UObject* InEventActivator,
		UBOOL bActivateImmediately, const TArray<INT>* IndicesToActivate);
	virtual UBOOL ConditionalActivateUIEvent(INT ControllerIndex, UUIScreenObject* InEventOwner, UObject* InEventActivator,
		UBOOL bActivateImmediately, const TArray<INT>* IndicesToActivate);
	virtual UBOOL ActivateUIEvent(INT ControllerIndex, UUIScreenObject* InEventOwner, UObject* InEventActivator,
		UBOOL bActivateImmediately, const TArray<INT>* IndicesToActivate);

	DECLARE_FUNCTION(execGetOwner);
	DECLARE_FUNCTION(execGetOwnerScene);
	DECLARE_FUNCTION(execCanBeActivated);
	DECLARE_FUNCTION(execConditionalActivateUIEvent);
	DECLARE_FUNCTION(execActivateUIEvent);

	DECLARE_ABSTRACT_CLASS(UUIEvent, USequenceEvent, 0, Engine)
};

class UUIState;

class UUIEvent_MetaObject : public UUIEvent, public FCallbackEventDevice
{
	DECLARE_BASE_CLASS(UUIEvent_MetaObject, UUIEvent, CLASS_Transient, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(UUIEvent_MetaObject)
	DECLARE_INTRINSIC_CONSTRUCTOR(UUIEvent_MetaObject)
	enum { IsIntrinsic = 0 };

	const FString GetEdHelperClassName() const override;
	void InitializeIntrinsicPropertyValues();
	void FinishDestroy() override;
	void Send(ECallbackEventType Event) override;

	UUIState* GetOwnerState() const;
	UBOOL SaveInputActions();
	void RebuildOutputLinks();
};

class UUIEvent_OnClick : public UUIEvent
{
public:
	DECLARE_CLASS(UUIEvent_OnClick, UUIEvent, CLASS_Localized | CLASS_Placeable, Engine)
};

class UUIEvent_OnDoubleClick : public UUIEvent
{
public:
	DECLARE_CLASS(UUIEvent_OnDoubleClick, UUIEvent, CLASS_Localized | CLASS_Placeable, Engine)
};

class UUITabControl;

class UUIEvent_TabControl : public UUIEvent
{
public:
	UUITabControl* OwnerTabControl;

	void InitializeLinkedVariableValues() override;

	DECLARE_ABSTRACT_CLASS(UUIEvent_TabControl, UUIEvent, CLASS_Placeable, Engine)
};

class UUIEvent_ValueChanged : public UUIEvent
{
public:
	DECLARE_ABSTRACT_CLASS(UUIEvent_ValueChanged, UUIEvent, 0, Engine)
};

class UUIEvent_CheckValueChanged : public UUIEvent_ValueChanged
{
public:
	DECLARE_CLASS(UUIEvent_CheckValueChanged, UUIEvent_ValueChanged, CLASS_Localized | CLASS_Placeable, Engine)
};

class UUIEvent_ComboboxValueChanged : public UUIEvent_ValueChanged
{
public:
	DECLARE_CLASS(UUIEvent_ComboboxValueChanged, UUIEvent_ValueChanged, CLASS_Localized | CLASS_Placeable, Engine)
};

class UUIEvent_ListIndexChanged : public UUIEvent_ValueChanged
{
public:
	INT PreviousIndex;
	INT CurrentIndex;

	DECLARE_CLASS(UUIEvent_ListIndexChanged, UUIEvent_ValueChanged, 0, Engine)
};

class UUIEvent_SubmitData : public UUIEvent
{
public:
	DECLARE_ABSTRACT_CLASS(UUIEvent_SubmitData, UUIEvent, CLASS_Localized | CLASS_Placeable, Engine)
};

class UUIEvent_SubmitTextData : public UUIEvent_SubmitData
{
public:
	FStringNoInit Value;
	BITFIELD bClearValue:1;

	DECLARE_CLASS(UUIEvent_SubmitTextData, UUIEvent_SubmitData, 0, Engine)
};

class UUIEvent_SliderValueChanged : public UUIEvent_ValueChanged
{
public:
	DECLARE_CLASS(UUIEvent_SliderValueChanged, UUIEvent_ValueChanged, 0, Engine)
};

class UUIEvent_NumericOptionListValueChanged : public UUIEvent_ValueChanged
{
public:
	DECLARE_CLASS(UUIEvent_NumericOptionListValueChanged, UUIEvent_ValueChanged, 0, Engine)
};

class UUIEvent_OptionListValueChanged : public UUIEvent_ValueChanged
{
public:
	DECLARE_CLASS(UUIEvent_OptionListValueChanged, UUIEvent_ValueChanged, 0, Engine)
};

class UUIEvent_ProgressBarValueChanged : public UUIEvent_ValueChanged
{
public:
	DECLARE_CLASS(UUIEvent_ProgressBarValueChanged, UUIEvent_ValueChanged, 0, Engine)
};

class UUIEvent_TextValueChanged : public UUIEvent_ValueChanged
{
public:
	DECLARE_CLASS(UUIEvent_TextValueChanged, UUIEvent_ValueChanged, 0, Engine)
};

class UUIEvent_SubmitListData : public UUIEvent_SubmitData
{
public:
	INT SelectedItem;
	DECLARE_CLASS(UUIEvent_SubmitListData, UUIEvent_SubmitData, CLASS_Localized | CLASS_Placeable, Engine)
};

class UUIEvent_Scene : public UUIEvent
{
public:
	DECLARE_ABSTRACT_CLASS(UUIEvent_Scene, UUIEvent, CLASS_Localized | CLASS_Placeable, Engine)
};

class UUIEvent_State : public UUIEvent
{
public:
	void InitializeLinkedVariableValues() override;

	DECLARE_ABSTRACT_CLASS(UUIEvent_State, UUIEvent, CLASS_Localized | CLASS_Placeable, Engine)
};

class UUIEvent_OnEnterState : public UUIEvent_State
{
public:
	DECLARE_CLASS(UUIEvent_OnEnterState, UUIEvent_State, CLASS_Localized | CLASS_Placeable, Engine)
};

class UUIEvent_OnLeaveState : public UUIEvent_State
{
public:
	DECLARE_CLASS(UUIEvent_OnLeaveState, UUIEvent_State, CLASS_Localized | CLASS_Placeable, Engine)
};

class UUIEvent_ProcessInput : public UUIEvent
{
public:
	TMultiMap<FName, FInputKeyAction> ActionMap;

	DECLARE_CLASS(UUIEvent_ProcessInput, UUIEvent, CLASS_Transient | CLASS_Localized | CLASS_Placeable, Engine)
};
#endif
