#include "EnginePrivate.h"
#include "UIComponent.h"
#include "UIEvent.h"
#include "UIScene.h"
#include "UIState.h"
#include "UISequence.h"

#if UE3_RETAIL_TD
#include "UnCoreNative.h"
static_assert(sizeof(UUIComponent) == 0x48);
static_assert(sizeof(UUIComp_Event) == 0x68);
static_assert(offsetof(UUIComp_Event, EventContainer) == 0x54);

IMPLEMENT_CLASS(UUIComponent)
IMPLEMENT_CLASS(UUIComp_Event)

UBOOL UUIComp_Event::SelectDefaultEvents(TArray<INT>& EventIndices) const
{
	EventIndices.Empty();
	if (!GIsGame)
	{
		for (INT Index = 0; Index < DefaultEvents.Num(); ++Index)
		{
			EventIndices.AddItem(Index);
		}
		return EventIndices.Num() != 0;
	}

	UUIScreenObject* Owner = GetOuterUUIScreenObject();
	if (!Owner)
	{
		return FALSE;
	}
	for (INT Index = 0; Index < DefaultEvents.Num(); ++Index)
	{
		UUIEvent* Event = DefaultEvents(Index).EventTemplate;
		if (Event)
		{
			UBOOL bAlwaysInstance = FALSE;
			if (Event->HasLinkedOps(FALSE))
			{
				EventIndices.AddItem(Index);
				continue;
			}
			Event->ProcessEvent(Event->FindFunctionChecked(ENGINE_ShouldAlwaysInstance), &bAlwaysInstance);
			if (bAlwaysInstance)
			{
				EventIndices.AddItem(Index);
			}
		}
	}
	return EventIndices.Num() != 0 || Owner->IsA(UUIScene::StaticClass());
}

void UUIComp_Event::EnsureEventContainer()
{
	SetFlags(GetOuterUUIScreenObject()->GetMaskedFlags(RF_ArchetypeObject | RF_Transient) | RF_Transactional);
	if (!EventContainer)
	{
		Modify(TRUE);
		EventContainer = CreateGlobalSequence(NAME_None);
	}
}

UUISequence* UUIComp_Event::CreateGlobalSequence(FName SequenceName)
{
	UUIScreenObject* Widget = GetOuterUUIScreenObject();
	UUISequence* Template = Widget->IsInPrefabInstance()
		? GetArchetype<UUIComp_Event>()->EventContainer : NULL;
	UUISequence* Sequence = UUISequence::ConstructOwnedSequence(
		UUISequence::StaticClass(), this, Widget, SequenceName, Template);
	Sequence->ObjName = TEXT("Global_Sequence");
	return Sequence;
}

void UUIComp_Event::DetachEventContainer()
{
	if (EventContainer && EventContainer->ParentSequence)
	{
		USequence* Parent = EventContainer->ParentSequence;
		Parent->RemoveObject(EventContainer);
		Parent->NestedSequences.RemoveSingleItem(EventContainer);
	}
}

void UUIComp_Event::AttachEventContainer()
{
	UUISequence* ParentSequence = NULL;
	for (UUIScreenObject* Parent = GetOuterUUIScreenObject()->GetParent(); Parent; Parent = Parent->GetParent())
	{
		if (Parent->EventProvider && Parent->EventProvider->EventContainer)
		{
			ParentSequence = Parent->EventProvider->EventContainer;
			break;
		}
	}
	USequence* PreviousParent = EventContainer->ParentSequence;
	if (PreviousParent != ParentSequence)
	{
		if (PreviousParent)
		{
			DetachEventContainer();
		}
		EventContainer->ParentSequence = ParentSequence;
		if (ParentSequence && ParentSequence->AddSequenceObject(EventContainer, FALSE))
		{
			ParentSequence->AddNestedSequence(EventContainer);
		}
	}
}

void UUIComp_Event::CreateInputProcessor()
{
	if (!InputProcessor)
	{
		const EObjectFlags InputFlags = EventContainer->GetMaskedFlags(RF_ArchetypeObject | RF_Public)
			| RF_Transient;
		InputProcessor = ConstructObject<UUIEvent_ProcessInput>(UUIEvent_ProcessInput::StaticClass(),
			EventContainer, NAME_None, InputFlags);
	}
}

namespace
{
template<class T>
T* InstanceUISequenceObject(UObject& Outer, T& Template, const UObject& FlagOwner)
{
	const EObjectFlags Flags = FlagOwner.GetMaskedFlags(RF_ArchetypeObject | RF_Public | RF_Transient)
		| RF_Transactional;
	T* Object = ConstructObject<T>(Template.GetClass(), &Outer, Template.GetFName(), Flags,
		&Template, INVALID_OBJECT);
	Object->OnCreated();
	return Object;
}

UBOOL RequiresUISequenceInstance(const UObject* Object, const UObject& Outer)
{
	return Object && (Object->IsTemplate(RF_ClassDefaultObject)
		|| (!Outer.IsTemplate(RF_ArchetypeObject) && Object->IsTemplate(RF_ArchetypeObject)));
}

void AddInstancedUISequenceObject(IUIEventContainer& Container, UUIScreenObject& Owner, USequenceObject* Object)
{
	if (!Container.AddSequenceObject(Object, FALSE))
	{
		return;
	}

	USequenceOp* Operation = CastChecked<USequenceOp>(Object);
	if (UUIEvent* Event = Cast<UUIEvent>(Operation))
	{
		Event->EventOwner = &Owner;
	}
	UObject& Outer = *Container.GetUObjectInterfaceUIEventContainer();
	for (INT OutputIndex = 0; OutputIndex < Operation->OutputLinks.Num(); ++OutputIndex)
	{
		TArrayNoInit<FSeqOpOutputInputLink>& Links = Operation->OutputLinks(OutputIndex).Links;
		for (INT LinkIndex = 0; LinkIndex < Links.Num(); ++LinkIndex)
		{
			USequenceOp*& LinkedOp = Links(LinkIndex).LinkedOp;
			if (RequiresUISequenceInstance(LinkedOp, Outer))
			{
				LinkedOp = InstanceUISequenceObject(Outer, *LinkedOp, Outer);
				AddInstancedUISequenceObject(Container, Owner, LinkedOp);
			}
		}
	}
	for (INT LinkIndex = 0; LinkIndex < Operation->VariableLinks.Num(); ++LinkIndex)
	{
		TArrayNoInit<USequenceVariable*>& Variables = Operation->VariableLinks(LinkIndex).LinkedVariables;
		for (INT Index = 0; Index < Variables.Num(); ++Index)
		{
			USequenceVariable*& Variable = Variables(Index);
			if (RequiresUISequenceInstance(Variable, Outer))
			{
				Variable = InstanceUISequenceObject(Outer, *Variable, Outer);
			}
		}
	}
	for (INT LinkIndex = 0; LinkIndex < Operation->EventLinks.Num(); ++LinkIndex)
	{
		TArrayNoInit<USequenceEvent*>& Events = Operation->EventLinks(LinkIndex).LinkedEvents;
		for (INT Index = 0; Index < Events.Num(); ++Index)
		{
			USequenceEvent*& Event = Events(Index);
			if (RequiresUISequenceInstance(Event, Outer))
			{
				Event = InstanceUISequenceObject(Outer, *Event, Outer);
				AddInstancedUISequenceObject(Container, Owner, Event);
			}
		}
	}
}

bool UsesEventTemplate(const UUIEvent& Event, const UUIEvent& Template)
{
	for (const UObject* Archetype = Event.GetArchetype(); Archetype; Archetype = Archetype->GetArchetype())
	{
		if (Archetype == &Template)
		{
			return true;
		}
	}
	return false;
}
}

void UUIComp_Event::InstanceDefaultEvents(const TMap<UClass*, UUIState*>& DefaultStateInstances,
	const TArray<INT>& EventIndices)
{
	TMap<UClass*, TArray<USequenceObject*>> ExistingStateEvents;
	TArray<USequenceObject*> ExistingGlobalEvents;
	EventContainer->FindSeqObjectsByClass(UUIEvent::StaticClass(), ExistingGlobalEvents, FALSE);
	for (INT Index = 0; Index < DefaultEvents.Num(); ++Index)
	{
		UClass* StateClass = DefaultEvents(Index).EventState;
		if (StateClass && !ExistingStateEvents.HasKey(StateClass))
		{
			UUIState* const* State = DefaultStateInstances.Find(StateClass);
			if (State && (*State)->StateSequence)
			{
				(*State)->StateSequence->FindSeqObjectsByClass(UUIEvent::StaticClass(),
					ExistingStateEvents.FindOrAdd(StateClass), FALSE);
			}
		}
	}

	UUIScreenObject& Owner = *GetOuterUUIScreenObject();
	for (INT Index = 0; Index < DefaultEvents.Num(); ++Index)
	{
		const FDefaultEventSpecification& Specification = DefaultEvents(Index);
		UUIEvent* Template = Specification.EventTemplate;
		if (!Template)
		{
			continue;
		}

		IUIEventContainer* Container = EventContainer;
		const TArray<USequenceObject*>* ExistingEvents = &ExistingGlobalEvents;
		if (UClass* StateClass = Specification.EventState)
		{
			UUIState* const* State = DefaultStateInstances.Find(StateClass);
			ExistingEvents = ExistingStateEvents.Find(StateClass);
			if (!State || !ExistingEvents)
			{
				continue;
			}
			Container = *State;
		}

		TArray<USequenceObject*> MatchingEvents;
		for (INT EventIndex = 0; EventIndex < ExistingEvents->Num(); ++EventIndex)
		{
			USequenceObject* Event = (*ExistingEvents)(EventIndex);
			if (Event && Event->GetClass() == Template->GetClass())
			{
				MatchingEvents.AddItem(Event);
			}
		}
		if (Template->IsA(UUIEvent_ProcessInput::StaticClass()))
		{
			Container->RemoveSequenceObjects(MatchingEvents);
		}
		else if (MatchingEvents.Num() != 0)
		{
			for (INT EventIndex = 0; EventIndex < MatchingEvents.Num(); ++EventIndex)
			{
				UUIEvent* Event = CastChecked<UUIEvent>(MatchingEvents(EventIndex));
				if (!UsesEventTemplate(*Event, *Template))
				{
					Event->SetArchetype(Template, TRUE, NULL);
				}
				AddInstancedUISequenceObject(*Container, Owner, Event);
			}
		}
		else if (EventIndices.ContainsItem(Index))
		{
			UUIEvent* Event = InstanceUISequenceObject(
				*Container->GetUObjectInterfaceUIEventContainer(), *Template, *this);
			AddInstancedUISequenceObject(*Container, Owner, Event);
		}
	}
}

void UUIComp_Event::InitializeEventProvider(UBOOL bRuntime)
{
	TArray<INT> DefaultEventIndices;
	if (SelectDefaultEvents(DefaultEventIndices) && !EventContainer)
	{
		EnsureEventContainer();
	}

	UUIScreenObject* Owner = GetOuterUUIScreenObject();
	if (!Owner || !EventContainer)
	{
		return;
	}

	AttachEventContainer();
	TMap<UClass*, UUIState*> DefaultStateInstances;
	for (INT Index = 0; Index < Owner->InactiveStates.Num(); ++Index)
	{
		UUIState* State = Owner->InactiveStates(Index);
		if (State && State->GetArchetype() == State->GetClass()->GetDefaultObject()
			&& Owner->DefaultStates.ContainsItem(State->GetClass()))
		{
			DefaultStateInstances.Set(State->GetClass(), State);
		}
	}

	for (INT Index = 0; Index < Owner->InactiveStates.Num(); ++Index)
	{
		UUIState* State = Owner->InactiveStates(Index);
		if (!State || State->StateSequence)
		{
			continue;
		}

		UBOOL bNeedsSequence = !GIsGame || !DefaultStateInstances.HasKey(State->GetClass());
		for (INT EventIndex = 0; !bNeedsSequence && EventIndex < DefaultEventIndices.Num(); ++EventIndex)
		{
			bNeedsSequence = DefaultEvents(DefaultEventIndices(EventIndex)).EventState == State->GetClass();
		}
		if (bNeedsSequence)
		{
			State->InitializeStateSequence();
		}
	}
	InstanceDefaultEvents(DefaultStateInstances, DefaultEventIndices);

	if (bRuntime)
	{
		CreateInputProcessor();
		EventContainer->InitializeSequence();
		for (INT Index = 0; Index < Owner->InactiveStates.Num(); ++Index)
		{
			UUIState* State = Owner->InactiveStates(Index);
			if (State && State->StateSequence)
			{
				State->StateSequence->InitializeSequence();
			}
		}
	}
}

UBOOL UUIComp_Event::RegisterSequence(UUIStateSequence* Sequence)
{
	return Sequence ? EventContainer->AddNestedSequence(Sequence) : GIsGame;
}

UBOOL UUIComp_Event::UnregisterSequence(UUIStateSequence* Sequence)
{
	return Sequence ? EventContainer->RemoveNestedSequence(Sequence) : GIsGame;
}

void UUIComp_Event::RegisterInputEvents(UUIState* InputEventOwner, INT PlayerIndex)
{
	UUIScreenObject* Widget = GetOuterUUIScreenObject();
	if (!InputEventOwner || !Widget)
	{
		return;
	}

	UUIScene* Scene = Widget->GetScene();
	for (INT Index = 0; Index < InputEventOwner->StateInputActions.Num(); ++Index)
	{
		const FInputKeyAction& Action = InputEventOwner->StateInputActions(Index);
		if (InputProcessor)
		{
			InputProcessor->ActionMap.Add(Action.InputKeyName, Action);
		}
		Scene->SubscribeInputEvent(Action.InputKeyName, Widget, PlayerIndex);
	}

	const FUIInputAliasClassMap* Aliases =
		UUIRoot::GetCurrentUIController()->FindInputAliasMap(Widget->GetClass());
	if (Aliases)
	{
		const TArray<FUIInputAliasStateMap*>* States =
			Aliases->StateReverseLookupTable.Find(InputEventOwner->GetClass());
		if (States)
		{
			for (INT StateIndex = 0; StateIndex < States->Num(); ++StateIndex)
			{
				const FUIInputAliasStateMap* State = (*States)(StateIndex);
				for (INT AliasIndex = 0; AliasIndex < State->StateInputAliases.Num(); ++AliasIndex)
				{
					const FUIInputActionAlias& Alias = State->StateInputAliases(AliasIndex);
					if (!DisabledEventAliases.ContainsItem(Alias.InputAliasName))
					{
						for (INT KeyIndex = 0; KeyIndex < Alias.LinkedInputKeys.Num(); ++KeyIndex)
						{
							Scene->SubscribeInputEvent(Alias.LinkedInputKeys(KeyIndex).InputKeyName, Widget, PlayerIndex);
						}
					}
				}
			}
		}
	}
}

void UUIComp_Event::UnregisterInputEvents(UUIState* InputEventOwner, INT PlayerIndex)
{
	UUIScreenObject* Widget = GetOuterUUIScreenObject();
	if (!InputEventOwner || !Widget)
	{
		return;
	}

	UUIScene* Scene = Widget->GetScene();
	for (INT Index = 0; Index < InputEventOwner->StateInputActions.Num(); ++Index)
	{
		const FInputKeyAction& Action = InputEventOwner->StateInputActions(Index);
		if (InputProcessor)
		{
			InputProcessor->ActionMap.RemovePair(Action.InputKeyName, Action);
			if (InputProcessor->ActionMap.HasKey(Action.InputKeyName))
			{
				continue;
			}
		}
		Scene->UnsubscribeInputEvent(Action.InputKeyName, Widget, PlayerIndex);
	}

	const FUIInputAliasClassMap* Aliases =
		UUIRoot::GetCurrentUIController()->FindInputAliasMap(Widget->GetClass());
	if (!Aliases)
	{
		return;
	}

	const FUIInputAliasMap* StateAliases = Aliases->StateLookupTable.Find(InputEventOwner->GetClass());
	if (!StateAliases)
	{
		return;
	}

	TLookupMap<FName> Keys;
	StateAliases->InputAliasLookupTable.GetKeys(Keys);
	INT StateIndex = Widget->StateStack.FindItemIndex(InputEventOwner);
	if (StateIndex == INDEX_NONE)
	{
		StateIndex = Widget->StateStack.Num();
	}
	for (INT KeyIndex = 0; KeyIndex < Keys.Num(); ++KeyIndex)
	{
		const FName KeyName = Keys(KeyIndex);
		UBOOL bOtherStateUsesKey = FALSE;
		for (INT Index = StateIndex - 1; Index >= 0; --Index)
		{
			const FUIInputAliasMap* OtherState =
				Aliases->StateLookupTable.Find(Widget->StateStack(Index)->GetClass());
			if (OtherState && OtherState->InputAliasLookupTable.HasKey(KeyName))
			{
				bOtherStateUsesKey = TRUE;
				break;
			}
		}
		if (!bOtherStateUsesKey)
		{
			Scene->UnsubscribeInputEvent(KeyName, Widget, PlayerIndex);
		}
	}
}

void UUIComp_Event::execRegisterInputEvents(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIState, InputEventOwner);
	P_GET_INT(PlayerIndex);
	P_FINISH;
	RegisterInputEvents(InputEventOwner, PlayerIndex);
}

void UUIComp_Event::execUnregisterInputEvents(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIState, InputEventOwner);
	P_GET_INT(PlayerIndex);
	P_FINISH;
	UnregisterInputEvents(InputEventOwner, PlayerIndex);
}


static const Native* FindUIComp_EventNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Callback; } Bindings[] = {
		{ TEXT("intUUIComp_EventexecUnregisterInputEvents"), static_cast<Native>(&UUIComp_Event::execUnregisterInputEvents) },
		{ TEXT("intUUIComp_EventexecRegisterInputEvents"), static_cast<Native>(&UUIComp_Event::execRegisterInputEvents) }
	};
	for (const auto& Binding : Bindings)
	{
		if (appStrcmp(Name, Binding.Name) == 0)
		{
			return &Binding.Callback;
		}
	}
	return NULL;
}

void InitializeRetailUIComp_EventRegistrant(INT& Lookup)
{
	UUIComp_Event::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIComp_EventNative);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIComponent()
{
	return UUIComponent::StaticClass();
}
}
#endif
