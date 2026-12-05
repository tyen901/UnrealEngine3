#include "EnginePrivate.h"
#include "UIObject.h"
#include "UIScene.h"
#include "EngineUIPrivateClasses.h"
#include "UIEvent.h"
#include "UIComponent.h"
#include "UISequence.h"
#include "UIState.h"
#include "UnCoreNative.h"
#include <climits>

#if UE3_RETAIL_TD
static_assert(sizeof(FInputKeyAction) == 0x18);
static_assert(sizeof(UUIEventContainer) == 0x3c);
static_assert(sizeof(IUIEventContainer) == 0x4);
static_assert(sizeof(UUIState) == 0x68);
static_assert(sizeof(UUIState_Active) == 0x68);
static_assert(sizeof(UUIState_Pressed) == 0x68);
static_assert(sizeof(UUIState_Disabled) == 0x68);
static_assert(sizeof(UUIState_Enabled) == 0x68);
static_assert(sizeof(UUIState_Focused) == 0x68);
static_assert(offsetof(UUIState, StateSequence) == 0x40);
static_assert(offsetof(UUIState, StateInputActions) == 0x44);
static_assert(offsetof(UUIState, DisabledInputActions) == 0x50);
static_assert(offsetof(UUIState, MouseCursorName) == 0x5c);
static_assert(offsetof(UUIState, PlayerIndexMask) == 0x64);
static_assert(offsetof(UUIState, StackPriority) == 0x65);
static_assert(sizeof(UUISequence) == 0x124);
static_assert(sizeof(UUIStateSequence) == 0x124);
static_assert(offsetof(UUISequence, UIEvents) == 0x118);

IMPLEMENT_CLASS(UUIEventContainer)
IMPLEMENT_CLASS(UUIState)
IMPLEMENT_CLASS(UUIState_TargetedTab)
IMPLEMENT_CLASS(UUIState_Active)
IMPLEMENT_CLASS(UUIState_Pressed)
IMPLEMENT_CLASS(UUIState_Disabled)
IMPLEMENT_CLASS(UUIState_Enabled)
IMPLEMENT_CLASS(UUIState_Focused)

namespace
{
BYTE StatePlayerBit(INT PlayerIndex)
{
	const DWORD Shift = static_cast<DWORD>(PlayerIndex) % (sizeof(DWORD) * CHAR_BIT);
	return static_cast<BYTE>(DWORD(1) << Shift);
}

BYTE GetArchetypeStackPriority(const UUIState& State)
{
	const UUIState* Template = State.GetArchetype<UUIState>();
	return (Template ? Template : State.GetClass()->GetDefaultObject<UUIState>())->StackPriority;
}

UBOOL DispatchStatePermission(UUIState& State, FName Event, UUIScreenObject* Target, INT PlayerIndex)
{
	struct
	{
		UUIScreenObject* Target;
		INT PlayerIndex;
		UBOOL ReturnValue;
	} Parms = { Target, PlayerIndex, FALSE };
	State.ProcessEvent(State.FindFunctionChecked(Event), &Parms);
	return Parms.ReturnValue;
}

UBOOL IsStateAllowed(UUIState& State, UUIScreenObject* Target, UUIState* NewState, INT PlayerIndex)
{
	struct
	{
		UUIScreenObject* Target;
		UUIState* NewState;
		INT PlayerIndex;
		UBOOL ReturnValue;
	} Parms = { Target, NewState, PlayerIndex, FALSE };
	State.ProcessEvent(State.FindFunctionChecked(ENGINE_IsStateAllowed), &Parms);
	return Parms.ReturnValue;
}

void DispatchStateEvent(UUIState& State, FName Event, UUIScreenObject* Target, INT PlayerIndex, UBOOL bStackChanged)
{
	struct
	{
		UUIScreenObject* Target;
		INT PlayerIndex;
		UBOOL bStackChanged;
	} Parms = { Target, PlayerIndex, bStackChanged };
	State.ProcessEvent(State.FindFunctionChecked(Event), &Parms);
}
}

UBOOL UUIState::IsActiveForPlayer(INT PlayerIndex) const
{
	return (PlayerIndexMask & StatePlayerBit(PlayerIndex)) != 0;
}

void UUIState::AddInputAction(const FInputKeyAction& Action)
{
	if (!StateInputActions.ContainsItem(Action))
	{
		Modify(TRUE);
		StateInputActions.AddItem(Action);
		const INT DisabledIndex = DisabledInputActions.FindItemIndex(Action);
		if (DisabledIndex != INDEX_NONE)
		{
			DisabledInputActions.Remove(DisabledIndex);
		}
	}
}

void UUIState::RemoveInputAction(const FInputKeyAction& Action)
{
	const INT Index = StateInputActions.FindItemIndex(Action);
	if (Index != INDEX_NONE)
	{
		Modify(TRUE);
		StateInputActions.Remove(Index);
	}
}

void UUIState::InitializeStateSequence()
{
	if (!StateSequence)
	{
		CreateStateSequence(NAME_None);
	}
}

void UUIState::CreateStateSequence(FName SequenceName)
{
	UUIScreenObject* Widget = GetTypedOuter<UUIScreenObject>();
	if (Widget->EventProvider)
	{
		Modify(FALSE);
		UUIStateSequence* Template = Widget->IsInPrefabInstance()
			? GetArchetype<UUIState>()->StateSequence : NULL;
		StateSequence = CastChecked<UUIStateSequence>(UUISequence::ConstructOwnedSequence(
			UUIStateSequence::StaticClass(), this, Widget, SequenceName, Template));
		StateSequence->ObjName = GetName() + TEXT("_Sequence");
	}
}

void UUIState::RestoreStackPriority()
{
	StackPriority = GetArchetypeStackPriority(*this);
}

UBOOL UUIState::Activate(UUIScreenObject* Target, INT PlayerIndex)
{
	const INT StackIndex = Target->StateStack.FindItemIndex(this);
	if (StackIndex != INDEX_NONE && IsActiveForPlayer(PlayerIndex))
	{
		RestoreStackPriority();
		ReorderStateStack(PlayerIndex, FALSE);
		return TRUE;
	}

	for (INT Index = 0; Index < Target->StateStack.Num(); ++Index)
	{
		if (!IsStateAllowed(*Target->StateStack(Index), Target, this, PlayerIndex))
		{
			return FALSE;
		}
	}
	if (!DispatchStatePermission(*this, ENGINE_ActivateState, Target, PlayerIndex))
	{
		return FALSE;
	}

	const UBOOL bPushedState = PlayerIndexMask == 0 || StackIndex == INDEX_NONE;
	PlayerIndexMask |= StatePlayerBit(PlayerIndex);
	UUIState* PreviousState = Target->GetCurrentState(INDEX_NONE);
	OnActivateState(Target, PlayerIndex, bPushedState);
	Target->NotifyStateChange(PlayerIndex, this, PreviousState);
	DispatchStateEvent(*this, ENGINE_OnActivate, Target, PlayerIndex, bPushedState);
	return TRUE;
}

UBOOL UUIState::Deactivate(UUIScreenObject* Target, INT PlayerIndex)
{
	if (!Target->StateStack.ContainsItem(this) ||
		!DispatchStatePermission(*this, ENGINE_DeactivateState, Target, PlayerIndex))
	{
		return FALSE;
	}

	PlayerIndexMask &= ~StatePlayerBit(PlayerIndex);
	UUIState* PreviousState = Target->GetCurrentState(INDEX_NONE);
	const UBOOL bPoppedState = PlayerIndexMask == 0;
	RestoreStackPriority();
	ReorderStateStack(PlayerIndex, FALSE);
	OnDeactivateState(Target, PlayerIndex, bPoppedState);
	UUIState* NewState = Target->GetCurrentState(INDEX_NONE);
	if (NewState != PreviousState)
	{
		Target->NotifyStateChange(PlayerIndex, NewState, PreviousState);
	}
	DispatchStateEvent(*this, ENGINE_OnDeactivate, Target, PlayerIndex, bPoppedState);
	return TRUE;
}

void UUIState::EnterState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPushedState)
{
	if (bPushedState)
	{
		INT Index = 0;
		while (Index < Target->StateStack.Num() && Target->StateStack(Index)->StackPriority <= StackPriority)
		{
			++Index;
		}
		Target->StateStack.InsertItem(this, Index);
	}
	Target->ActivateEventByClass(PlayerIndex, UUIEvent_OnEnterState::StaticClass(), this, FALSE, NULL, NULL);
	if (GIsGame && Target->EventProvider && bPushedState)
	{
		Target->EventProvider->RegisterSequence(StateSequence);
	}
}

void UUIState::OnActivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPushedState)
{
	EnterState(Target, PlayerIndex, bPushedState);
	if (GIsGame && Target->EventProvider)
	{
		Target->EventProvider->RegisterInputEvents(this, PlayerIndex);
	}
}

void UUIState::OnDeactivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPoppedState)
{
	Target->ActivateEventByClass(PlayerIndex, UUIEvent_OnLeaveState::StaticClass(), this, FALSE, NULL, NULL);
	if (bPoppedState)
	{
		Target->StateStack.RemoveItem(this);
	}
	if (GIsGame && Target->EventProvider)
	{
		if (bPoppedState)
		{
			Target->EventProvider->UnregisterSequence(StateSequence);
		}
		Target->EventProvider->UnregisterInputEvents(this, PlayerIndex);
	}
}

void UUIState::ReorderStateStack(INT PlayerIndex, UBOOL bNotify)
{
	UUIScreenObject* Target = GetTypedOuter<UUIScreenObject>();
	if (!Target)
	{
		return;
	}

	INT Index = Target->StateStack.FindItemIndex(this);
	if (Index == INDEX_NONE)
	{
		return;
	}

	UUIState* PreviousState = Target->StateStack.Last();
	for (INT Next = Index + 1; Next < Target->StateStack.Num(); ++Next)
	{
		if (Target->StateStack(Next)->StackPriority < StackPriority)
		{
			Target->StateStack.SwapItems(Index, Next);
			Index = Next;
		}
	}
	for (INT Previous = Index - 1; Previous >= 0; --Previous)
	{
		if (Target->StateStack(Previous)->StackPriority > StackPriority)
		{
			Target->StateStack.SwapItems(Index, Previous);
			Index = Previous;
		}
	}
	if (bNotify && PreviousState && PreviousState != Target->StateStack.Last())
	{
		Target->NotifyStateChange(PlayerIndex, this, PreviousState);
		if (UUIObject* Widget = Cast<UUIObject>(Target))
		{
			Widget->ResolveStyles(FALSE, NAME_None, NULL);
		}
	}
}


UBOOL UUIState_Active::Activate(UUIScreenObject* Target, INT PlayerIndex)
{
	if (!Super::Activate(Target, PlayerIndex))
	{
		return FALSE;
	}
	if (Target)
	{
		if (UUIState* Pressed = Target->FindActiveState(UUIState_Pressed::StaticClass(), PlayerIndex))
		{
			Target->ActivateState(Pressed, PlayerIndex);
		}
		const UUIInteraction* Controller = UUIRoot::GetCurrentUIController();
		if (!Controller)
		{
			Controller = UUIRoot::GetDefaultUIController();
		}
		if (Controller && Controller->bFocusOnActive && Target->CanAcceptFocus(PlayerIndex))
		{
			Target->SetFocus(NULL, 0);
		}
	}
	return TRUE;
}

UBOOL UUIState_Active::Deactivate(UUIScreenObject* Target, INT PlayerIndex)
{
	UUIState* Pressed = Target ? Target->FindActiveState(UUIState_Pressed::StaticClass(), PlayerIndex) : NULL;
	UUIScene* Scene = Target ? Target->GetScene() : NULL;
	if (Pressed && Scene)
	{
		if (Scene->IsSceneActive(TRUE))
		{
			const BYTE EnabledPriority = UUIState_Enabled::StaticClass()->GetDefaultObject<UUIState>()->StackPriority;
			Pressed->StackPriority = EnabledPriority - 1;
			Pressed->ReorderStateStack(PlayerIndex, FALSE);
			StackPriority = EnabledPriority - 2;
			ReorderStateStack(PlayerIndex, TRUE);
			return FALSE;
		}

		Target->DeactivateState(Pressed, PlayerIndex);
		Pressed->StackPriority = GetArchetypeStackPriority(*Pressed);
		Pressed->ReorderStateStack(PlayerIndex, FALSE);
		RestoreStackPriority();
		ReorderStateStack(PlayerIndex, TRUE);
	}
	return Super::Deactivate(Target, PlayerIndex);
}

void UUIState_Active::OnActivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPushedState)
{
	if (UUIScene* Scene = Target ? Target->GetScene() : NULL)
	{
		if (UGameUISceneClient* Client = Cast<UGameUISceneClient>(Scene->SceneClient))
		{
			Client->SetActiveControl(Cast<UUIObject>(Target));
		}
	}
	Super::OnActivateState(Target, PlayerIndex, bPushedState);
}

void UUIState_Active::OnDeactivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPoppedState)
{
	Super::OnDeactivateState(Target, PlayerIndex, bPoppedState);
	if (bPoppedState && Target && !Target->FindActiveState(UUIState_Pressed::StaticClass(), PlayerIndex))
	{
		if (UUIScene* Scene = Target->GetScene())
		{
			if (UGameUISceneClient* Client = Cast<UGameUISceneClient>(Scene->SceneClient))
			{
				Client->SetActiveControl(NULL);
			}
		}
	}
}

void UUIState_Focused::OnActivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPushedState)
{
	EnterState(Target, PlayerIndex, bPushedState);
}

void UUIState_Focused::OnDeactivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPoppedState)
{
	Super::OnDeactivateState(Target, PlayerIndex, bPoppedState);
	Target->DeactivateStateByClass(UUIState_Pressed::StaticClass(), PlayerIndex);
}

void UUIState_Pressed::OnActivateState(UUIScreenObject* Target, INT PlayerIndex, UBOOL bPushedState)
{
	Target->SetFocus(NULL, PlayerIndex);
	Super::OnActivateState(Target, PlayerIndex, bPushedState);
}

void UUIState::GetUIEvents(TArray<UUIEvent*>& OutEvents, UClass* LimitClass)
{
	if (StateSequence)
	{
		StateSequence->GetUIEvents(OutEvents, LimitClass);
	}
}

UBOOL UUIState::AddSequenceObject(USequenceObject* NewObject, UBOOL)
{
	return NewObject && StateSequence ? StateSequence->AddSequenceObject(NewObject, FALSE) : FALSE;
}

void UUIState::RemoveSequenceObject(USequenceObject* ObjectToRemove)
{
	if (StateSequence)
	{
		StateSequence->RemoveObject(ObjectToRemove);
	}
}

void UUIState::RemoveSequenceObjects(const TArray<USequenceObject*>& ObjectsToRemove)
{
	if (StateSequence)
	{
		StateSequence->RemoveObjects(ObjectsToRemove);
	}
}

void UUIState::execIsActiveForPlayer(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(PlayerIndex);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsActiveForPlayer(PlayerIndex);
}

void UUIState::execGetUIEvents(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIEvent*, OutEvents);
	P_GET_OBJECT_OPTX(UClass, LimitClass, NULL);
	P_FINISH;
	GetUIEvents(OutEvents, LimitClass);
}

void UUIState::execAddSequenceObject(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(USequenceObject, NewObject);
	P_GET_UBOOL_OPTX(bRecurse, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = AddSequenceObject(NewObject, bRecurse);
}

void UUIState::execRemoveSequenceObject(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(USequenceObject, ObjectToRemove);
	P_FINISH;
	RemoveSequenceObject(ObjectToRemove);
}

void UUIState::execRemoveSequenceObjects(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(USequenceObject*, ObjectsToRemove);
	P_FINISH;
	RemoveSequenceObjects(ObjectsToRemove);
}

namespace
{
const Native* FindUIStateNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Pointer;
	} Entries[] =
	{
		{ TEXT("intUUIStateexecRemoveSequenceObjects"), static_cast<Native>(&UUIState::execRemoveSequenceObjects) },
		{ TEXT("intUUIStateexecRemoveSequenceObject"), static_cast<Native>(&UUIState::execRemoveSequenceObject) },
		{ TEXT("intUUIStateexecAddSequenceObject"), static_cast<Native>(&UUIState::execAddSequenceObject) },
		{ TEXT("intUUIStateexecGetUIEvents"), static_cast<Native>(&UUIState::execGetUIEvents) },
		{ TEXT("intUUIStateexecIsActiveForPlayer"), static_cast<Native>(&UUIState::execIsActiveForPlayer) },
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

namespace UE3::RetailEngine
{
UClass* StaticClassUIState()
{
	return UUIState::StaticClass();
}

UClass* StaticClassUIEventContainer()
{
	return UUIEventContainer::StaticClass();
}

UClass* StaticClassUIState_Active()
{
	return UUIState_Active::StaticClass();
}

UClass* StaticClassUIState_Pressed()
{
	return UUIState_Pressed::StaticClass();
}

UClass* StaticClassUIState_Disabled()
{
	return UUIState_Disabled::StaticClass();
}

UClass* StaticClassUIState_Enabled()
{
	return UUIState_Enabled::StaticClass();
}

UClass* StaticClassUIState_TargetedTab()
{
	return UUIState_TargetedTab::StaticClass();
}

UClass* StaticClassUIState_Focused()
{
	return UUIState_Focused::StaticClass();
}
}

void InitializeRetailUIStateRegistrant(INT& Lookup)
{
	UE3::RetailEngine::StaticClassUIState();
	RegisterRetailNativeLookupProvider(Lookup, FindUIStateNative);
}
#endif
