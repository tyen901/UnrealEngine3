#include "EnginePrivate.h"
#include "UIScreenObject.h"
#include "UIComponent.h"
#include "UIEvent.h"
#include "UIObject.h"
#include "UIScene.h"
#include "UISequence.h"
#include "UIState.h"

#if UE3_RETAIL_TD
static_assert(sizeof(FUIScreenValue_Bounds) == 0x1c);
static_assert(sizeof(FPlayerInteractionData) == 0x08);
static_assert(sizeof(FUIFocusPropagationData) == 0x14);
static_assert(sizeof(UUIScreenObject) == 0x160);
static_assert(offsetof(UUIScreenObject, Position) == 0x3c);
static_assert(offsetof(FUIScreenValue_Bounds, ScaleType) == 0x10);
static_assert(offsetof(FUIScreenValue_Bounds, bInvalidated) == 0x14);
static_assert(offsetof(UUIObject, TabIndex) == 0x1c4);
static_assert(offsetof(UUIScreenObject, Children) == 0x60);
static_assert(offsetof(UUIScreenObject, InitialState) == 0x78);
static_assert(offsetof(UUIScreenObject, StateStack) == 0x88);
static_assert(offsetof(UUIScreenObject, FocusControls) == 0x94);
static_assert(offsetof(UUIScreenObject, FocusPropagation) == 0xa0);
static_assert(offsetof(UUIScreenObject, PlayerInputMask) == 0xac);
static_assert(offsetof(UUIScreenObject, EventProvider) == 0xb4);
static_assert(offsetof(UUIScreenObject, FocusedCue) == 0xb8);
static_assert(offsetof(UUIScreenObject, __NotifyActiveSkinChanged__Delegate) == 0xe8);
static_assert(offsetof(UUIScreenObject, __OnPreRenderCallBack__Delegate) == 0x154);

IMPLEMENT_CLASS(UUIScreenObject)

namespace
{
template<typename T>
void ResizePlayerTracking(TArrayNoInit<T>& Tracking, INT PlayerCount)
{
	const INT PreviousCount = Tracking.Num();
	if (PreviousCount < PlayerCount)
	{
		Tracking.AddZeroed(PlayerCount - PreviousCount);
	}
	else if (PreviousCount > PlayerCount)
	{
		Tracking.Remove(PlayerCount, PreviousCount - PlayerCount);
	}
}
}

void UUIScreenObject::PreInitialize()
{
	InitializePlayerTracking();
}

INT UUIScreenObject::GetSupportedPlayerCount() const
{
	const INT PlayerCount = GEngine->GamePlayers.Num();
	if (GIsGame)
	{
		UUIScene* Scene = const_cast<UUIScreenObject*>(this)->GetScene();
		if (Scene && Scene->GetSceneInputMode() == INPUTMODE_Free)
		{
			return UCONST_MAX_SUPPORTED_GAMEPADS;
		}
	}
	return PlayerCount;
}

void UUIScreenObject::InitializePlayerTracking()
{
	const INT PlayerCount = GetSupportedPlayerCount();
	ResizePlayerTracking(FocusControls, PlayerCount);
	ResizePlayerTracking(FocusPropagation, PlayerCount);
}

void UUIScreenObject::EnsureDefaultStates()
{
	UClass* EnabledState = UUIState_Enabled::StaticClass();
	if (!InitialState)
	{
		InitialState = EnabledState;
	}

	UBOOL bHasInitialState = FALSE;
	UBOOL bHasEnabledState = FALSE;
	for (INT Index = 0; Index < DefaultStates.Num() && !(bHasInitialState && bHasEnabledState); ++Index)
	{
		UClass* StateClass = DefaultStates(Index);
		if (StateClass)
		{
			bHasInitialState = bHasInitialState || StateClass->IsChildOf(InitialState);
			bHasEnabledState = bHasEnabledState || StateClass->IsChildOf(EnabledState);
		}
	}
	for (INT Index = 0; Index < InactiveStates.Num() && !(bHasInitialState && bHasEnabledState); ++Index)
	{
		UUIState* State = InactiveStates(Index);
		if (State)
		{
			bHasInitialState = bHasInitialState || State->IsA(InitialState);
			bHasEnabledState = bHasEnabledState || State->IsA(EnabledState);
		}
	}

	if (!bHasInitialState)
	{
		DefaultStates.AddUniqueItem(InitialState);
	}
	if (!bHasEnabledState)
	{
		DefaultStates.AddUniqueItem(EnabledState);
	}
}

UUIState* UUIScreenObject::CreateState(UUIState* StateTemplate)
{
	if (!StateTemplate)
	{
		return NULL;
	}
	const EObjectFlags StateFlags = GetMaskedFlags(RF_ArchetypeObject | RF_Public | RF_Transient)
		| RF_Transactional;
	UUIState* State = ConstructObject<UUIState>(StateTemplate->GetClass(), this, NAME_None,
		StateFlags, StateTemplate);
	if (State)
	{
		Modify(FALSE);
		InactiveStates.AddItem(State);
	}
	return State;
}

void UUIScreenObject::InitializeDefaultStates()
{
	EnsureDefaultStates();
	for (INT ClassIndex = 0; ClassIndex < DefaultStates.Num(); ++ClassIndex)
	{
		UClass* StateClass = DefaultStates(ClassIndex);
		UBOOL bHasState = FALSE;
		for (INT Index = 0; Index < InactiveStates.Num(); ++Index)
		{
			UUIState* State = InactiveStates(Index);
			if (State && State->IsA(StateClass))
			{
				bHasState = TRUE;
				break;
			}
		}
		if (!bHasState)
		{
			CreateState(StateClass->GetDefaultObject<UUIState>());
		}
	}
}


void UUIScreenObject::InvalidatePositionDependencies(EUIWidgetFace)
{
}

void UUIScreenObject::InvalidatePosition(EUIWidgetFace Face)
{
	Position.bInvalidated[Face] = TRUE;
	InvalidatePositionDependencies(Face);
}

void UUIScreenObject::NotifyResolutionChanged(const FVector2D& OldSize, const FVector2D& NewSize)
{
	for (INT Index = 0; Index < UIFACE_MAX; ++Index)
	{
		const EPositionEvalType Scale = Position.ScaleType[Index];
		if (Scale >= EVALPOS_PercentageViewport && Scale <= EVALPOS_PercentageScene)
		{
			InvalidatePosition(static_cast<EUIWidgetFace>(Index));
		}
	}
	NotifyChildrenResolutionChanged(OldSize, NewSize);
}

void UUIScreenObject::NotifyChildrenResolutionChanged(const FVector2D& OldSize, const FVector2D& NewSize)
{
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		if (UUIObject* Child = Children(Index))
		{
			Child->NotifyResolutionChanged(OldSize, NewSize);
			Child->NotifyResolutionChangedDelegate(OldSize, NewSize);
		}
	}
}

UBOOL UUIScreenObject::IsPositionCurrent(EUIWidgetFace Face, const UUIObject* Widget) const
{
	if (Position.bInvalidated[Face])
	{
		return FALSE;
	}
	if (!Widget)
	{
		return TRUE;
	}
	const FUIDockingSet& Dock = Widget->DockTargets;
	if (Dock.TargetFace[Face] >= UIFACE_MAX)
	{
		return TRUE;
	}
	const EUIWidgetFace TargetFace = static_cast<EUIWidgetFace>(Dock.TargetFace[Face]);
	const UUIObject* Target = Dock.TargetWidget[Face];
	if (Target && Target != Dock.OwnerWidget)
	{
		return Target->IsPositionCurrent(TargetFace, Target);
	}
	const UUIScene* Scene = Widget->GetScene();
	return Scene && Scene->IsPositionCurrent(TargetFace);
}

namespace
{
struct FWidgetTabOrder
{
	static INT Compare(const UUIObject* A, const UUIObject* B)
	{
		return static_cast<INT>(static_cast<UINT>(A->TabIndex) - static_cast<UINT>(B->TabIndex));
	}
};
}

void UUIScreenObject::RebuildKeyboardNavigation()
{
	for (INT PlayerIndex = 0; PlayerIndex < FocusPropagation.Num(); ++PlayerIndex)
	{
		FocusPropagation(PlayerIndex).FirstFocusTarget = NULL;
		FocusPropagation(PlayerIndex).LastFocusTarget = NULL;
		for (INT ChildIndex = 0; ChildIndex < Children.Num(); ++ChildIndex)
		{
			UUIObject* Child = Children(ChildIndex);
			if (!Child->FocusPropagation.IsValidIndex(PlayerIndex))
			{
				Child->PreInitialize();
			}
			FUIFocusPropagationData& ChildFocus = Child->FocusPropagation(PlayerIndex);
			ChildFocus.NextFocusTarget = NULL;
			ChildFocus.PrevFocusTarget = NULL;
		}
		TArray<UUIObject*> Focusable;
		for (INT ChildIndex = 0; ChildIndex < Children.Num(); ++ChildIndex)
		{
			UUIObject* Child = Children(ChildIndex);
			if (Child && Child->CanAcceptFocus(PlayerIndex))
			{
				Focusable.AddItem(Child);
			}
		}
		Sort<UUIObject*, FWidgetTabOrder>(Focusable.GetData(), Focusable.Num());
		if (Focusable.Num())
		{
			FocusPropagation(PlayerIndex).FirstFocusTarget = Focusable(0);
			FocusPropagation(PlayerIndex).LastFocusTarget = Focusable.Last();
			for (INT ChildIndex = 0; ChildIndex < Focusable.Num(); ++ChildIndex)
			{
				FUIFocusPropagationData& ChildFocus = Focusable(ChildIndex)->FocusPropagation(PlayerIndex);
				ChildFocus.NextFocusTarget = ChildIndex + 1 < Focusable.Num() ? Focusable(ChildIndex + 1) : NULL;
				ChildFocus.PrevFocusTarget = ChildIndex > 0 ? Focusable(ChildIndex - 1) : NULL;
			}
		}
	}
}

UBOOL UUIScreenObject::CanAcceptFocus(INT PlayerIndex)
{
	if (bHidden)
	{
		return FALSE;
	}
	for (UUIScreenObject* Widget = this; Widget; Widget = Widget->GetParent())
	{
		if (!Widget->HasActiveStateOfClass(UUIState_Enabled::StaticClass(), PlayerIndex, NULL))
		{
			return FALSE;
		}
	}
	if (!AcceptsPlayerInput(PlayerIndex))
	{
		return FALSE;
	}
	if (!bNeverFocus)
	{
		for (INT Index = 0; Index < InactiveStates.Num(); ++Index)
		{
			if (InactiveStates(Index) && InactiveStates(Index)->IsA(UUIState_Focused::StaticClass()))
			{
				return TRUE;
			}
		}
	}
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		if (Children(Index)->CanAcceptFocus(PlayerIndex))
			return TRUE;
	}
	return FALSE;
}

void UUIScreenObject::NotifyResolutionChangedDelegate(const FVector2D& OldSize, const FVector2D& NewSize)
{
	if (__NotifyResolutionChanged__Delegate.IsCallable(this))
	{
		struct FResolutionChangedParams
		{
			FVector2D OldViewportSize;
			FVector2D NewViewportSize;
		} Params = { OldSize, NewSize };
		ProcessDelegate(ENGINE_NotifyResolutionChanged, &__NotifyResolutionChanged__Delegate, &Params);
	}
}

UUIScreenObject* UUIScreenObject::GetParent()
{
	return NULL;
}

const UUIScene* UUIScreenObject::GetScene() const
{
	return NULL;
}
UUIScene* UUIScreenObject::GetScene()
{
	return NULL;
}
UBOOL UUIScreenObject::AcceptsPlayerInput(INT PlayerIndex) const
{
	return static_cast<UINT>(PlayerIndex) < UCONST_MAX_SUPPORTED_GAMEPADS &&
		(PlayerInputMask & (1u << PlayerIndex)) != 0;
}

ULocalPlayer* UUIScreenObject::GetPlayerOwner(INT PlayerIndex)
{
	if (PlayerIndex != INDEX_NONE)
	{
		return GEngine && GEngine->GamePlayers.IsValidIndex(PlayerIndex)
			? GEngine->GamePlayers(PlayerIndex) : NULL;
	}

	UUIScene* Scene = GetScene();
	if (!Scene)
	{
		return NULL;
	}
	if (Scene->PlayerOwner)
	{
		return Scene->PlayerOwner;
	}
	return GEngine && GEngine->GamePlayers.Num() > 0 ? GEngine->GamePlayers(0) : NULL;
}

INT UUIScreenObject::GetBestPlayerIndex() const
{
	const UUIScene* Scene = GetScene();
	if (!Scene)
	{
		return 0;
	}
	INT PlayerIndex = Scene->LastPlayerIndex;
	if (PlayerIndex == INDEX_NONE && Scene->PlayerOwner)
	{
		PlayerIndex = GEngine->GamePlayers.FindItemIndex(Scene->PlayerOwner);
	}
	return Max(PlayerIndex, 0);
}

namespace
{
template<class Predicate>
UUIObject* FindMatchingChild(const UUIScreenObject& Parent, UBOOL bRecurse, const Predicate& Matches)
{
	for (INT Index = 0; Index < Parent.Children.Num(); ++Index)
	{
		UUIObject* Child = Parent.Children(Index);
		if (Matches(Child))
		{
			return Child;
		}
	}
	if (bRecurse)
	{
		for (INT Index = 0; Index < Parent.Children.Num(); ++Index)
		{
			if (UUIObject* Child = FindMatchingChild(*Parent.Children(Index), TRUE, Matches))
			{
				return Child;
			}
		}
	}
	return NULL;
}
}

UUIObject* UUIScreenObject::FindChild(FName WidgetName, UBOOL bRecurse) const
{
	return FindMatchingChild(*this, bRecurse,
		[&](const UUIObject* Child) { return Child->WidgetTag == WidgetName; });
}

UUIObject* UUIScreenObject::FindChildUsingID(const FGuid& WidgetID, UBOOL bRecurse) const
{
	return FindMatchingChild(*this, bRecurse,
		[&](const UUIObject* Child) { return Child->WidgetID == WidgetID; });
}

INT UUIScreenObject::FindChildIndex(FName WidgetName) const
{
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		if (Children(Index)->WidgetTag == WidgetName)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

UBOOL UUIScreenObject::ContainsChild(const UUIObject* Child, UBOOL bRecurse) const
{
	return Child && FindMatchingChild(*this, bRecurse, [&](const UUIObject* Candidate) { return Candidate == Child; });
}

UBOOL UUIScreenObject::ContainsChildOfClass(UClass* SearchClass, UBOOL bRecurse) const
{
	return SearchClass && FindMatchingChild(*this, bRecurse,
		[&](const UUIObject* Child) { return Child->IsA(SearchClass); });
}

TArray<UUIObject*> UUIScreenObject::GetChildren(UBOOL bRecurse, const TArray<UUIObject*>* ExclusionSet) const
{
	TArray<UUIObject*> ChildList;
	AppendChildren(ChildList, bRecurse, ExclusionSet);
	return ChildList;
}

void UUIScreenObject::AppendChildren(TArray<UUIObject*>& OutChildren, UBOOL bRecurse,
	const TArray<UUIObject*>* ExclusionSet) const
{
	const INT FirstChild = OutChildren.Num();
	if (!ExclusionSet)
	{
		OutChildren.Append(Children);
	}
	else
	{
		for (INT Index = 0; Index < Children.Num(); ++Index)
		{
			UUIObject* Child = Children(Index);
			if (!ExclusionSet->ContainsItem(Child))
			{
				OutChildren.AddItem(Child);
			}
		}
	}
	if (bRecurse)
	{
		const INT EndChild = OutChildren.Num();
		for (INT Index = FirstChild; Index < EndChild; ++Index)
		{
			OutChildren(Index)->AppendChildren(OutChildren, TRUE, ExclusionSet);
		}
	}
}

INT UUIScreenObject::GetObjectCount() const
{
	INT Count = 1;
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		Count += Children(Index)->GetObjectCount();
	}
	return Count;
}

void UUIScreenObject::FindEventsOfClass(UClass* EventClass, TArray<UUIEvent*>& OutEvents,
	UUIState* LimitScope, UBOOL bExactClass) const
{
	const INT FirstEvent = OutEvents.Num();
	if (!LimitScope && EventProvider && EventProvider->EventContainer)
	{
		EventProvider->EventContainer->GetUIEvents(OutEvents, EventClass);
	}
	for (INT Index = 0; Index < StateStack.Num(); ++Index)
	{
		UUIState* State = StateStack(Index);
		if ((!LimitScope || State == LimitScope) && State->StateSequence)
		{
			State->StateSequence->GetUIEvents(OutEvents, EventClass);
		}
	}
	if (bExactClass)
	{
		for (INT Index = OutEvents.Num() - 1; Index >= FirstEvent; --Index)
		{
			if (OutEvents(Index)->GetClass() != EventClass)
			{
				OutEvents.Remove(Index);
			}
		}
	}
}

void UUIScreenObject::ActivateEventByClass(INT PlayerIndex, UClass* EventClass, UObject* EventActivator,
	UBOOL bActivateImmediately, const TArray<INT>* IndicesToActivate, TArray<UUIEvent*>* OutActivatedEvents)
{
	if (!GIsGame)
	{
		return;
	}

	TArray<UUIEvent*> LocalEvents;
	TArray<UUIEvent*>& Events = OutActivatedEvents ? *OutActivatedEvents : LocalEvents;
	Events.Empty();
	FindEventsOfClass(EventClass, Events, NULL, FALSE);
	for (INT Index = 0; Index < Events.Num(); ++Index)
	{
		Events(Index)->ConditionalActivateUIEvent(PlayerIndex, this, EventActivator, bActivateImmediately,
			IndicesToActivate);
	}

	if (UUIScreenObject* Parent = GetParent())
	{
		Parent->PropagateEventByClass(PlayerIndex, EventClass, EventActivator, bActivateImmediately,
			IndicesToActivate, OutActivatedEvents);
	}
}

void UUIScreenObject::PropagateEventByClass(INT PlayerIndex, UClass* EventClass, UObject* EventActivator,
	UBOOL bActivateImmediately, const TArray<INT>* IndicesToActivate, TArray<UUIEvent*>* OutActivatedEvents)
{
	if (!GIsGame)
	{
		return;
	}

	TArray<UUIEvent*> LocalEvents;
	TArray<UUIEvent*>& Events = OutActivatedEvents ? *OutActivatedEvents : LocalEvents;
	const INT FirstNewEvent = Events.Num();
	FindEventsOfClass(EventClass, Events, NULL, FALSE);
	for (INT Index = FirstNewEvent; Index < Events.Num(); ++Index)
	{
		UUIEvent* Event = Events(Index);
		if (Event->bPropagateEvent)
		{
			Event->ConditionalActivateUIEvent(PlayerIndex, this, EventActivator, bActivateImmediately,
				IndicesToActivate);
		}
		else
		{
			Events.Remove(Index--);
		}
	}

	if (UUIScreenObject* Parent = GetParent())
	{
		Parent->PropagateEventByClass(PlayerIndex, EventClass, EventActivator, bActivateImmediately,
			IndicesToActivate, OutActivatedEvents);
	}
}

UUIState* UUIScreenObject::GetCurrentState(INT PlayerIndex) const
{
	for (INT Index = StateStack.Num() - 1; Index >= 0; --Index)
	{
		UUIState* State = StateStack(Index);
		if (State && (!GIsGame || PlayerIndex == INDEX_NONE || State->IsActiveForPlayer(PlayerIndex)))
		{
			return State;
		}
	}
	return NULL;
}

UBOOL UUIScreenObject::HasActiveStateOfClass(UClass* StateClass, INT PlayerIndex, INT* StateIndex) const
{
	for (INT Index = 0; Index < StateStack.Num(); ++Index)
	{
		UUIState* State = StateStack(Index);
		if ((!StateClass || State->IsA(StateClass)) && State->IsActiveForPlayer(PlayerIndex))
		{
			if (StateIndex)
			{
				*StateIndex = Index;
			}
			return TRUE;
		}
	}
	return FALSE;
}

UUIObject* UUIScreenObject::GetFocusControl(UBOOL bRecurse, INT PlayerIndex,
	UUIObject* FPlayerInteractionData::*FocusField) const
{
	if (!FocusControls.IsValidIndex(PlayerIndex))
	{
		return NULL;
	}
	UUIObject* Focused = FocusControls(PlayerIndex).*FocusField;
	if (Focused && bRecurse)
	{
		if (UUIObject* Descendant = Focused->GetFocusControl(TRUE, PlayerIndex, FocusField))
		{
			return Descendant;
		}
	}
	return Focused;
}

UUIObject* UUIScreenObject::GetFocusedControl(UBOOL bRecurse, INT PlayerIndex) const
{
	return GetFocusControl(bRecurse, PlayerIndex, &FPlayerInteractionData::FocusedControl);
}

UUIObject* UUIScreenObject::GetLastFocusedControl(UBOOL bRecurse, INT PlayerIndex) const
{
	return GetFocusControl(bRecurse, PlayerIndex, &FPlayerInteractionData::LastFocusedControl);
}

void UUIScreenObject::OverrideLastFocusedControl(INT PlayerIndex, UUIObject* ChildToFocus)
{
	if (FocusControls.IsValidIndex(PlayerIndex))
	{
		FocusControls(PlayerIndex).LastFocusedControl = ChildToFocus;
	}
}

void UUIScreenObject::execIsInitialized(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsInitialized();
}

void UUIScreenObject::execIsNeverFocused(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsNeverFocused();
}

void UUIScreenObject::execAcceptsPlayerInput(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(PlayerIndex);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = AcceptsPlayerInput(PlayerIndex);
}

void UUIScreenObject::execGetPlayerOwner(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(PlayerIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<ULocalPlayer**>(Result) = GetPlayerOwner(PlayerIndex);
}

void UUIScreenObject::execGetBestPlayerIndex(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<INT*>(Result) = GetBestPlayerIndex();
}

void UUIScreenObject::execFindChild(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(WidgetName);
	P_GET_UBOOL_OPTX(bRecurse, FALSE);
	P_FINISH;
	*static_cast<UUIObject**>(Result) = FindChild(WidgetName, bRecurse);
}

void UUIScreenObject::execFindChildUsingID(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT(FGuid, WidgetID);
	P_GET_UBOOL_OPTX(bRecurse, FALSE);
	P_FINISH;
	*static_cast<UUIObject**>(Result) = FindChildUsingID(WidgetID, bRecurse);
}

void UUIScreenObject::execFindChildIndex(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(WidgetName);
	P_FINISH;
	*static_cast<INT*>(Result) = FindChildIndex(WidgetName);
}

void UUIScreenObject::execContainsChild(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIObject, Child);
	P_GET_UBOOL_OPTX(bRecurse, TRUE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ContainsChild(Child, bRecurse);
}

void UUIScreenObject::execContainsChildOfClass(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UClass, SearchClass);
	P_GET_UBOOL_OPTX(bRecurse, TRUE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ContainsChildOfClass(SearchClass, bRecurse);
}

void UUIScreenObject::execGetChildren(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bRecurse, FALSE);
	P_GET_TARRAY_OPTX(UUIObject*, ExclusionSet, TArray<UUIObject*>());
	const UBOOL bHasExclusion = (GRuntimeUCFlags & RUC_SkippedOptionalParm) == 0;
	P_FINISH;
	*static_cast<TArray<UUIObject*>*>(Result) = GetChildren(bRecurse, bHasExclusion ? &ExclusionSet : NULL);
}

void UUIScreenObject::execGetObjectCount(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<INT*>(Result) = GetObjectCount();
}

void UUIScreenObject::execFindEventsOfClass(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UClass, EventClass);
	P_GET_TARRAY_REF(UUIEvent*, OutEvents);
	P_GET_OBJECT_OPTX(UUIState, LimitScope, NULL);
	P_GET_UBOOL_OPTX(bExactClass, FALSE);
	P_FINISH;
	FindEventsOfClass(EventClass, OutEvents, LimitScope, bExactClass);
}

void UUIScreenObject::execActivateEventByClass(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(PlayerIndex);
	P_GET_OBJECT(UClass, EventClass);
	P_GET_OBJECT_OPTX(UObject, EventActivator, NULL);
	P_GET_UBOOL_OPTX(bActivateImmediately, FALSE);
	P_GET_TARRAY_OPTX(INT, IndicesToActivate, TArray<INT>());
	P_GET_TARRAY_OPTX_REF(UUIEvent*, OutActivatedEvents, TArray<UUIEvent*>());
	P_FINISH;
	ActivateEventByClass(PlayerIndex, EventClass, EventActivator, bActivateImmediately,
		&IndicesToActivate, pOutActivatedEvents);
}

void UUIScreenObject::execGetCurrentState(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(PlayerIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UUIState**>(Result) = GetCurrentState(PlayerIndex);
}

void UUIScreenObject::execHasActiveStateOfClass(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UClass, StateClass);
	P_GET_INT(PlayerIndex);
	P_GET_INT_OPTX_REF(StateIndex, 0);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = HasActiveStateOfClass(StateClass, PlayerIndex, pStateIndex);
}

void UUIScreenObject::execGetFocusedControl(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bRecurse, FALSE);
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UUIObject**>(Result) = GetFocusedControl(bRecurse, PlayerIndex);
}

void UUIScreenObject::execGetLastFocusedControl(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bRecurse, FALSE);
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UUIObject**>(Result) = GetLastFocusedControl(bRecurse, PlayerIndex);
}

void UUIScreenObject::execOverrideLastFocusedControl(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(PlayerIndex);
	P_GET_OBJECT(UUIObject, ChildToFocus);
	P_FINISH;
	OverrideLastFocusedControl(PlayerIndex, ChildToFocus);
}
#endif
