#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "UIEvent.h"
#include "UITabControl.h"
#include "UIScreenObject.h"
#include "UISequence.h"
#include "UIState.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD
static_assert(sizeof(UUIEvent) == 0x118);
static_assert(offsetof(UUIEvent, EventOwner) == 0xf4);
static_assert(offsetof(UUIEvent, EventActivator) == 0xf8);
static_assert(offsetof(UUIEvent, Description) == 0xfc);
static_assert(offsetof(UUIEvent, __AllowEventActivation__Delegate) == 0x10c);

static_assert(sizeof(FInputKeyAction) == 0x18);
static_assert(offsetof(FInputKeyAction, InputKeyState) == 0x08);
static_assert(sizeof(UUIEvent_ProcessInput) == 0x154);
static_assert(offsetof(UUIEvent_ProcessInput, ActionMap) == 0x118);

IMPLEMENT_CLASS(UUIEvent)
IMPLEMENT_CLASS(UUIEvent_MetaObject)
static_assert(sizeof(UUIEvent_MetaObject) == 0x11c);
IMPLEMENT_CLASS(UUIEvent_OnClick)
IMPLEMENT_CLASS(UUIEvent_OnDoubleClick)
IMPLEMENT_CLASS(UUIEvent_TabControl)
IMPLEMENT_CLASS(UUIEvent_ProcessInput)
IMPLEMENT_CLASS(UUIEvent_ValueChanged)
IMPLEMENT_CLASS(UUIEvent_ListIndexChanged)
IMPLEMENT_CLASS(UUIEvent_State)
IMPLEMENT_CLASS(UUIEvent_Scene)
IMPLEMENT_CLASS(UUIEvent_SubmitData)
IMPLEMENT_CLASS(UUIEvent_SubmitListData)
IMPLEMENT_CLASS(UUIEvent_SubmitTextData)
IMPLEMENT_CLASS(UUIEvent_TextValueChanged)
IMPLEMENT_CLASS(UUIEvent_SliderValueChanged)
IMPLEMENT_CLASS(UUIEvent_NumericOptionListValueChanged)
static_assert(sizeof(UUIEvent_NumericOptionListValueChanged) == 0x118);
IMPLEMENT_CLASS(UUIEvent_OptionListValueChanged)
static_assert(sizeof(UUIEvent_OptionListValueChanged) == 0x118);
IMPLEMENT_CLASS(UUIEvent_ProgressBarValueChanged)
static_assert(sizeof(UUIEvent_ProgressBarValueChanged) == 0x118);
static_assert(sizeof(UUIEvent_SliderValueChanged) == 0x118);
static_assert(sizeof(UUIEvent_SubmitTextData) == 0x128);
static_assert(offsetof(UUIEvent_SubmitTextData, Value) == 0x118);
static_assert(sizeof(UUIEvent_TextValueChanged) == 0x118);
static_assert(offsetof(UUIEvent_SubmitListData, SelectedItem) == 0x118);
static_assert(sizeof(UUIEvent_ValueChanged) == 0x118);
static_assert(sizeof(UUIEvent_ListIndexChanged) == 0x120);
static_assert(offsetof(UUIEvent_ListIndexChanged, PreviousIndex) == 0x118);
static_assert(offsetof(UUIEvent_ListIndexChanged, CurrentIndex) == 0x11c);
IMPLEMENT_CLASS(UUIEvent_OnEnterState)
IMPLEMENT_CLASS(UUIEvent_OnLeaveState)

static_assert(sizeof(UUIEvent_State) == 0x118);
static_assert(sizeof(UUIEvent_Scene) == 0x118);
static_assert(sizeof(UUIEvent_OnEnterState) == 0x118);
static_assert(sizeof(UUIEvent_OnLeaveState) == 0x118);

static_assert(sizeof(UUIEvent_TabControl) == 0x11c);
static_assert(offsetof(UUIEvent_TabControl, OwnerTabControl) == 0x118);

FString UUIRoot::GetInputEventText(BYTE Event)
{
	static UEnum* InputEventEnum = FindObject<UEnum>(UObject::StaticClass(), TEXT("EInputEvent"), TRUE);
	return InputEventEnum && Event <= IE_MAX ? InputEventEnum->GetEnum(Event).ToString() : FString(TEXT("Unknown"));
}

const FString UUIEvent::GetEdHelperClassName() const
{
	return TEXT("UnrealEd.UISequenceObjectHelper");
}

const FString UUIEvent_MetaObject::GetEdHelperClassName() const
{
	return TEXT("UnrealEd.UIEvent_MetaObjectHelper");
}

void UUIEvent_MetaObject::InitializeIntrinsicPropertyValues()
{
	ObjName = TEXT("State Input Events");
	bDeletable = FALSE;
}

void UUIEvent_MetaObject::FinishDestroy()
{
	if (GCallbackEvent)
	{
		GCallbackEvent->UnregisterAll(this);
	}
	Super::FinishDestroy();
}

void UUIEvent_MetaObject::Send(ECallbackEventType Event)
{
	if (Event == CALLBACK_Undo)
	{
		RebuildOutputLinks();
	}
}

UUIState* UUIEvent_MetaObject::GetOwnerState() const
{
	UUIStateSequence* Sequence = Cast<UUIStateSequence>(GetOuter());
	return Sequence ? Sequence->GetOwnerState() : NULL;
}

UBOOL UUIEvent_MetaObject::SaveInputActions()
{
	UUIState* State = GetOwnerState();
	if (!State)
	{
		return FALSE;
	}

	UBOOL bChanged = FALSE;
	const INT Count = Min(State->StateInputActions.Num(), OutputLinks.Num());
	for (INT Index = 0; Index < Count; ++Index)
	{
		const TArray<FSeqOpOutputInputLink>& Links = OutputLinks(Index).Links;
		if (!Links.Num())
		{
			continue;
		}

		Modify(FALSE);
		TArray<USequenceAction*> Actions;
		for (INT LinkIndex = 0; LinkIndex < Links.Num(); ++LinkIndex)
		{
			Actions.AddItem(Cast<USequenceAction>(Links(LinkIndex).LinkedOp));
		}
		FInputKeyAction& Action = State->StateInputActions(Index);
		bChanged = bChanged || Action.ActionsToExecute != Actions;
		Action.ActionsToExecute = Actions;
	}
	return bChanged;
}

void UUIEvent_MetaObject::RebuildOutputLinks()
{
	if (UUIState* State = GetOwnerState())
	{
		OutputLinks.Empty(State->StateInputActions.Num());
		for (INT Index = 0; Index < State->StateInputActions.Num(); ++Index)
		{
			const FInputKeyAction& Action = State->StateInputActions(Index);
			FSeqOpOutputLink& Output = *new (OutputLinks) FSeqOpOutputLink(EC_EventParm);
			Output.LinkDesc = FString::Printf(TEXT("%s (%s)"), *Action.InputKeyName.ToString(),
				*UUIRoot::GetInputEventText(Action.InputKeyState));
			for (INT LinkIndex = 0; LinkIndex < Action.ActionsToExecute.Num(); ++LinkIndex)
			{
				Output.Links.AddItem(FSeqOpOutputInputLink(Action.ActionsToExecute(LinkIndex), 0));
			}
		}
	}
}

void UUIEvent_TabControl::InitializeLinkedVariableValues()
{
	Super::InitializeLinkedVariableValues();
	UUITabPage* Page = Cast<UUITabPage>(EventActivator);
	if (!Page)
	{
		if (UUITabButton* Button = Cast<UUITabButton>(EventActivator))
		{
			Page = Button->TabPage;
		}
	}
	if (Page)
	{
		TArray<UObject**> Variables;
		GetObjectVars(Variables, TEXT("Tab Page"));
		for (INT Index = 0; Index < Variables.Num(); ++Index)
		{
			*Variables(Index) = Page;
		}
		if (UUITabControl* Owner = Page->GetOwnerTabControl())
		{
			OwnerTabControl = Owner;
		}
	}
}

void UUIEvent_State::InitializeLinkedVariableValues()
{
	Super::InitializeLinkedVariableValues();

	if (EventOwner)
	{
		if (UUIState* State = Cast<UUIState>(EventActivator))
		{
			TArray<UObject**> Variables;
			GetObjectVars(Variables, TEXT("State"));
			for (INT Index = 0; Index < Variables.Num(); ++Index)
			{
				*Variables(Index) = State;
			}
		}
	}
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIEvent_SubmitData() { return UUIEvent_SubmitData::StaticClass(); }
UClass* StaticClassUIEvent_SubmitListData() { return UUIEvent_SubmitListData::StaticClass(); }
UClass* StaticClassUIEvent_SubmitTextData() { return UUIEvent_SubmitTextData::StaticClass(); }
UClass* StaticClassUIEvent_SliderValueChanged() { return UUIEvent_SliderValueChanged::StaticClass(); }
UClass* StaticClassUIEvent_TextValueChanged() { return UUIEvent_TextValueChanged::StaticClass(); }

UClass* StaticClassUIEvent_TabControl()
{
	return UUIEvent_TabControl::StaticClass();
}

UClass* StaticClassUIEvent_ValueChanged()
{
	return UUIEvent_ValueChanged::StaticClass();
}

UClass* StaticClassUIEvent_ListIndexChanged()
{
	return UUIEvent_ListIndexChanged::StaticClass();
}

UClass* StaticClassUIEvent_OnClick()
{
	return UUIEvent_OnClick::StaticClass();
}

UClass* StaticClassUIEvent_OnDoubleClick()
{
	return UUIEvent_OnDoubleClick::StaticClass();
}

UClass* StaticClassUIEvent_Scene()
{
	return UUIEvent_Scene::StaticClass();
}

UClass* StaticClassUIEvent_State()
{
	return UUIEvent_State::StaticClass();
}

UClass* StaticClassUIEvent_OnEnterState()
{
	return UUIEvent_OnEnterState::StaticClass();
}

UClass* StaticClassUIEvent_OnLeaveState()
{
	return UUIEvent_OnLeaveState::StaticClass();
}
}

UUIScreenObject* UUIEvent::GetOwner()
{
	UUISequence* UISequence = Cast<UUISequence>(ParentSequence);
	return UISequence ? UISequence->GetOwner() : NULL;
}

void UUIEvent::execGetOwner(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIScreenObject**>(Result) = GetOwner();
}

UUIScene* UUIEvent::GetOwnerScene()
{
	UUIScreenObject* Owner = GetOwner();
	return Owner ? Owner->GetScene() : NULL;
}

void UUIEvent::execGetOwnerScene(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UUIScene**>(Result) = GetOwnerScene();
}

void UUIEvent::InitializeLinkedVariableValues()
{
	Super::InitializeLinkedVariableValues();

	TArray<UObject**> Activators;
	GetObjectVars(Activators, TEXT("Activator"));
	for (INT Index = 0; Index < Activators.Num(); ++Index)
	{
		*Activators(Index) = EventActivator;
	}

	TArray<INT*> PlayerValues;
	GetIntVars(PlayerValues, TEXT("Player Index"));
	for (INT Index = 0; Index < PlayerValues.Num(); ++Index)
	{
		*PlayerValues(Index) = PlayerIndex;
	}

	const INT GamepadId = UUIInteraction::GetPlayerControllerId(PlayerIndex);
	PlayerValues.Empty();
	GetIntVars(PlayerValues, TEXT("Gamepad Id"));
	for (INT Index = 0; Index < PlayerValues.Num(); ++Index)
	{
		*PlayerValues(Index) = GamepadId;
	}
}

UBOOL UUIEvent::CanBeActivated(INT ControllerIndex, UUIScreenObject* InEventOwner, UObject* InEventActivator,
	UBOOL bActivateImmediately, const TArray<INT>* IndicesToActivate)
{
	if (GWorld && (bClientSideOnly ? !GWorld->IsClient() : (!GWorld->IsServer() && GWorld->GetNetMode() != NM_Standalone)))
	{
		return FALSE;
	}
	if (IsPendingKill() || !GIsGame || !InEventOwner ||
		(MaxTriggerCount != 0 && TriggerCount >= MaxTriggerCount))
	{
		return FALSE;
	}
	if (TriggerCount != 0 && ReTriggerDelay != 0.f && GWorld &&
		!(static_cast<DOUBLE>(GWorld->GetTimeSeconds()) - ActivationTime > ReTriggerDelay))
	{
		return FALSE;
	}
	if (!__AllowEventActivation__Delegate.IsCallable(this))
	{
		return TRUE;
	}

	struct
	{
		INT ControllerIndex;
		UUIScreenObject* InEventOwner;
		UObject* InEventActivator;
		UBOOL bActivateImmediately;
		TArray<INT> IndicesToActivate;
		UBOOL ReturnValue;
	} Parms = { ControllerIndex, InEventOwner, InEventActivator, bActivateImmediately != FALSE, {}, FALSE };
	if (IndicesToActivate)
	{
		Parms.IndicesToActivate = *IndicesToActivate;
	}
	ProcessDelegate(ENGINE_AllowEventActivation, &__AllowEventActivation__Delegate, &Parms);
	return Parms.ReturnValue != FALSE;
}

UBOOL UUIEvent::ConditionalActivateUIEvent(INT ControllerIndex, UUIScreenObject* InEventOwner,
	UObject* InEventActivator, UBOOL bActivateImmediately, const TArray<INT>* IndicesToActivate)
{
	return CanBeActivated(ControllerIndex, InEventOwner, InEventActivator, bActivateImmediately, IndicesToActivate)
		? ActivateUIEvent(ControllerIndex, InEventOwner, InEventActivator, bActivateImmediately, IndicesToActivate)
		: FALSE;
}

UBOOL UUIEvent::ActivateUIEvent(INT ControllerIndex, UUIScreenObject* InEventOwner, UObject* InEventActivator,
	UBOOL bActivateImmediately, const TArray<INT>* IndicesToActivate)
{
	EventOwner = InEventOwner;
	EventActivator = InEventActivator;
	PlayerIndex = ControllerIndex;
	ActivationTime = GWorld ? GWorld->GetTimeSeconds() : 0.f;
	++TriggerCount;
	bActive = TRUE;
	Activated();
	eventActivated();
	InitializeLinkedVariableValues();

	if (IndicesToActivate && IndicesToActivate->Num() > 0)
	{
		for (INT Index = 0; Index < IndicesToActivate->Num(); ++Index)
		{
			const INT OutputIndex = (*IndicesToActivate)(Index);
			if (OutputLinks.IsValidIndex(OutputIndex))
			{
				OutputLinks(OutputIndex).ActivateOutputLink();
			}
		}
	}
	else
	{
		for (INT Index = 0; Index < OutputLinks.Num(); ++Index)
		{
			OutputLinks(Index).ActivateOutputLink();
		}
	}

	DisplayObjectComment();
	if (!bActivateImmediately)
	{
		return ParentSequence->QueueSequenceOp(this, FALSE);
	}

	USequence* ActiveSequence = ParentSequence;
	while (Cast<UUIStateSequence>(ActiveSequence))
	{
		ActiveSequence = ActiveSequence->ParentSequence;
	}
	TArray<USequenceOp*> PreviousOps = ActiveSequence->ActiveSequenceOps;
	ActiveSequence->ActiveSequenceOps.Empty();
	const UBOOL bQueued = ActiveSequence->QueueSequenceOp(this, FALSE);
	if (bQueued)
	{
		ActiveSequence->ExecuteActiveOps(0.f, 0);
	}
	ActiveSequence->ActiveSequenceOps.Append(PreviousOps);
	return bQueued != FALSE;
}

void UUIEvent::execCanBeActivated(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(ControllerIndex);
	P_GET_OBJECT(UUIScreenObject, InEventOwner);
	P_GET_OBJECT_OPTX(UObject, InEventActivator, NULL);
	P_GET_UBOOL_OPTX(bActivateImmediately, FALSE);
	P_GET_TARRAY_OPTX_REF(INT, IndicesToActivate, TArray<INT>());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = CanBeActivated(ControllerIndex, InEventOwner, InEventActivator,
		bActivateImmediately, pIndicesToActivate);
}

void UUIEvent::execConditionalActivateUIEvent(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(ControllerIndex);
	P_GET_OBJECT(UUIScreenObject, InEventOwner);
	P_GET_OBJECT_OPTX(UObject, InEventActivator, NULL);
	P_GET_UBOOL_OPTX(bActivateImmediately, FALSE);
	P_GET_TARRAY_OPTX_REF(INT, IndicesToActivate, TArray<INT>());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ConditionalActivateUIEvent(ControllerIndex, InEventOwner, InEventActivator,
		bActivateImmediately, pIndicesToActivate);
}

void UUIEvent::execActivateUIEvent(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(ControllerIndex);
	P_GET_OBJECT(UUIScreenObject, InEventOwner);
	P_GET_OBJECT_OPTX(UObject, InEventActivator, NULL);
	P_GET_UBOOL_OPTX(bActivateImmediately, FALSE);
	P_GET_TARRAY_OPTX_REF(INT, IndicesToActivate, TArray<INT>());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ActivateUIEvent(ControllerIndex, InEventOwner, InEventActivator,
		bActivateImmediately, pIndicesToActivate);
}
namespace
{
const Native* FindUIEventNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Pointer;
	} Entries[] =
	{
		{ TEXT("intUUIEventexecActivateUIEvent"), static_cast<Native>(&UUIEvent::execActivateUIEvent) },
		{ TEXT("intUUIEventexecConditionalActivateUIEvent"), static_cast<Native>(&UUIEvent::execConditionalActivateUIEvent) },
		{ TEXT("intUUIEventexecCanBeActivated"), static_cast<Native>(&UUIEvent::execCanBeActivated) },
		{ TEXT("intUUIEventexecGetOwnerScene"), static_cast<Native>(&UUIEvent::execGetOwnerScene) },
		{ TEXT("intUUIEventexecGetOwner"), static_cast<Native>(&UUIEvent::execGetOwner) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Pointer;
		}
	}
	return NULL;
}
}

void InitializeRetailUIEventRegistrant(INT& Lookup)
{
	UUIEvent::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIEventNative);
}
#endif

#if UE3_RETAIL_TD
namespace UE3::RetailEngine
{
UClass* StaticClassUIEvent_ProcessInput() { return UUIEvent_ProcessInput::StaticClass(); }
UClass* StaticClassUIEvent_MetaObject() { return UUIEvent_MetaObject::StaticClass(); }
}
#endif
