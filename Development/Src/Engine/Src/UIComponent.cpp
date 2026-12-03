#include "EnginePrivate.h"
#include "UIComponent.h"
#include "UIEvent.h"
#include "UIScene.h"
#include "UIState.h"
#include "UISequence.h"

#if UE3_RETAIL_TD
static_assert(sizeof(UUIComponent) == 0x48);
static_assert(sizeof(UUIComp_Event) == 0x68);
static_assert(offsetof(UUIComp_Event, EventContainer) == 0x54);

IMPLEMENT_CLASS(UUIComponent)
IMPLEMENT_CLASS(UUIComp_Event)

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

namespace UE3::RetailEngine
{
UClass* StaticClassUIComponent()
{
	return UUIComponent::StaticClass();
}
}
#endif
