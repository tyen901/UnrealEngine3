#include "EnginePrivate.h"
#include "UIScreenObject.h"
#include "EngineUIPrivateClasses.h"
#include "UIComponent.h"
#include "UIEvent.h"
#include "UIObject.h"
#include "UIContextMenu.h"
#include "UIScene.h"
#include "UISequence.h"
#include "UIState.h"
#include "UnCoreNative.h"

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

static_assert(sizeof(FInputEventParameters) == 0x20);
static_assert(offsetof(FInputEventParameters, EventType) == 0x10);
static_assert(offsetof(FInputEventParameters, InputDelta) == 0x14);
static_assert(sizeof(FSubscribedInputEventParameters) == 0x28);
static_assert(offsetof(FSubscribedInputEventParameters, InputAliasName) == 0x20);
static_assert(offsetof(UUIScreenObject, __OnRawInputKey__Delegate) == 0xf4);
static_assert(offsetof(UUIScreenObject, __OnProcessInputKey__Delegate) == 0x10c);
static_assert(offsetof(UUIScreenObject, __OnProcessInputAxis__Delegate) == 0x118);
static_assert(offsetof(USequenceOp, PlayerIndex) == 0xb8);

IMPLEMENT_CLASS(UUIScreenObject)

namespace
{
const Native* FindScreenObjectNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Callback;
	} Table[] =
	{
		{ TEXT("intUUIScreenObjectexecGetWidgetPathName"), static_cast<Native>(&UUIScreenObject::execGetWidgetPathName) },
		{ TEXT("intUUIScreenObjectexecGetAspectRatioAutoScaleFactor"), static_cast<Native>(&UUIScreenObject::execGetAspectRatioAutoScaleFactor) },
		{ TEXT("intUUIScreenObjectexecGetInverseCanvasToScreen"), static_cast<Native>(&UUIScreenObject::execGetInverseCanvasToScreen) },
		{ TEXT("intUUIScreenObjectexecGetCanvasToScreen"), static_cast<Native>(&UUIScreenObject::execGetCanvasToScreen) },
		{ TEXT("intUUIScreenObjectexecPixelToCanvas"), static_cast<Native>(&UUIScreenObject::execPixelToCanvas) },
		{ TEXT("intUUIScreenObjectexecScreenToCanvas"), static_cast<Native>(&UUIScreenObject::execScreenToCanvas) },
		{ TEXT("intUUIScreenObjectexecPixelToScreen"), static_cast<Native>(&UUIScreenObject::execPixelToScreen) },
		{ TEXT("intUUIScreenObjectexecScreenToPixel"), static_cast<Native>(&UUIScreenObject::execScreenToPixel) },
		{ TEXT("intUUIScreenObjectexecCanvasToScreen"), static_cast<Native>(&UUIScreenObject::execCanvasToScreen) },
		{ TEXT("intUUIScreenObjectexecDeProject"), static_cast<Native>(&UUIScreenObject::execDeProject) },
		{ TEXT("intUUIScreenObjectexecProject"), static_cast<Native>(&UUIScreenObject::execProject) },
		{ TEXT("intUUIScreenObjectexecGetDockedWidgets"), static_cast<Native>(&UUIScreenObject::execGetDockedWidgets) },
		{ TEXT("intUUIScreenObjectexecGetPositionVector"), static_cast<Native>(&UUIScreenObject::execGetPositionVector) },
		{ TEXT("intUUIScreenObjectexecGetBounds"), static_cast<Native>(&UUIScreenObject::execGetBounds) },
		{ TEXT("intUUIScreenObjectexecGetPosition"), static_cast<Native>(&UUIScreenObject::execGetPosition) },
		{ TEXT("intUUIScreenObjectexecSetPosition"), static_cast<Native>(&UUIScreenObject::execSetPosition) },
		{ TEXT("intUUIScreenObjectexecGetBestPlayerIndex"), static_cast<Native>(&UUIScreenObject::execGetBestPlayerIndex) },
		{ TEXT("intUUIScreenObjectexecGetSupportedPlayerCount"), static_cast<Native>(&UUIScreenObject::execGetSupportedPlayerCount) },
		{ TEXT("intUUIScreenObjectexecGetActivePlayerCount"), static_cast<Native>(&UUIScreenObject::execGetActivePlayerCount) },
		{ TEXT("intUUIScreenObjectexecAcceptsPlayerInput"), static_cast<Native>(&UUIScreenObject::execAcceptsPlayerInput) },
		{ TEXT("intUUIScreenObjectexecIsPressed"), static_cast<Native>(&UUIScreenObject::execIsPressed) },
		{ TEXT("intUUIScreenObjectexecIsActive"), static_cast<Native>(&UUIScreenObject::execIsActive) },
		{ TEXT("intUUIScreenObjectexecIsFocused"), static_cast<Native>(&UUIScreenObject::execIsFocused) },
		{ TEXT("intUUIScreenObjectexecIsEnabled"), static_cast<Native>(&UUIScreenObject::execIsEnabled) },
		{ TEXT("intUUIScreenObjectexecOverrideLastFocusedControl"), static_cast<Native>(&UUIScreenObject::execOverrideLastFocusedControl) },
		{ TEXT("intUUIScreenObjectexecGetLastFocusedControl"), static_cast<Native>(&UUIScreenObject::execGetLastFocusedControl) },
		{ TEXT("intUUIScreenObjectexecGetFocusedControl"), static_cast<Native>(&UUIScreenObject::execGetFocusedControl) },
		{ TEXT("intUUIScreenObjectexecKillFocus"), static_cast<Native>(&UUIScreenObject::execKillFocus) },
		{ TEXT("intUUIScreenObjectexecSetFocusToChild"), static_cast<Native>(&UUIScreenObject::execSetFocusToChild) },
		{ TEXT("intUUIScreenObjectexecSetFocus"), static_cast<Native>(&UUIScreenObject::execSetFocus) },
		{ TEXT("intUUIScreenObjectexecCanPropagateFocusFor"), static_cast<Native>(&UUIScreenObject::execCanPropagateFocusFor) },
		{ TEXT("intUUIScreenObjectexecCanAcceptFocus"), static_cast<Native>(&UUIScreenObject::execCanAcceptFocus) },
		{ TEXT("intUUIScreenObjectexecIsNeverFocused"), static_cast<Native>(&UUIScreenObject::execIsNeverFocused) },
		{ TEXT("intUUIScreenObjectexecNavigateFocus"), static_cast<Native>(&UUIScreenObject::execNavigateFocus) },
		{ TEXT("intUUIScreenObjectexecPrevControl"), static_cast<Native>(&UUIScreenObject::execPrevControl) },
		{ TEXT("intUUIScreenObjectexecNextControl"), static_cast<Native>(&UUIScreenObject::execNextControl) },
		{ TEXT("intUUIScreenObjectexecFocusLastControl"), static_cast<Native>(&UUIScreenObject::execFocusLastControl) },
		{ TEXT("intUUIScreenObjectexecFocusFirstControl"), static_cast<Native>(&UUIScreenObject::execFocusFirstControl) },
		{ TEXT("intUUIScreenObjectexecIsHoldingShift"), static_cast<Native>(&UUIScreenObject::execIsHoldingShift) },
		{ TEXT("intUUIScreenObjectexecIsHoldingAlt"), static_cast<Native>(&UUIScreenObject::execIsHoldingAlt) },
		{ TEXT("intUUIScreenObjectexecIsHoldingCtrl"), static_cast<Native>(&UUIScreenObject::execIsHoldingCtrl) },
		{ TEXT("intUUIScreenObjectexecConditionalPropagateEnabledState"), static_cast<Native>(&UUIScreenObject::execConditionalPropagateEnabledState) },
		{ TEXT("intUUIScreenObjectexecDeactivateStateByClass"), static_cast<Native>(&UUIScreenObject::execDeactivateStateByClass) },
		{ TEXT("intUUIScreenObjectexecDeactivateState"), static_cast<Native>(&UUIScreenObject::execDeactivateState) },
		{ TEXT("intUUIScreenObjectexecActivateStateByClass"), static_cast<Native>(&UUIScreenObject::execActivateStateByClass) },
		{ TEXT("intUUIScreenObjectexecActivateState"), static_cast<Native>(&UUIScreenObject::execActivateState) },
		{ TEXT("intUUIScreenObjectexecHasActiveStateOfClass"), static_cast<Native>(&UUIScreenObject::execHasActiveStateOfClass) },
		{ TEXT("intUUIScreenObjectexecGetCurrentState"), static_cast<Native>(&UUIScreenObject::execGetCurrentState) },
		{ TEXT("intUUIScreenObjectexecSetEnabled"), static_cast<Native>(&UUIScreenObject::execSetEnabled) },
		{ TEXT("intUUIScreenObjectexecFindEventsOfClass"), static_cast<Native>(&UUIScreenObject::execFindEventsOfClass) },
		{ TEXT("intUUIScreenObjectexecActivateEventByClass"), static_cast<Native>(&UUIScreenObject::execActivateEventByClass) },
		{ TEXT("intUUIScreenObjectexecGetViewportHeight"), static_cast<Native>(&UUIScreenObject::execGetViewportHeight) },
		{ TEXT("intUUIScreenObjectexecGetViewportWidth"), static_cast<Native>(&UUIScreenObject::execGetViewportWidth) },
		{ TEXT("intUUIScreenObjectexecGetViewportSize"), static_cast<Native>(&UUIScreenObject::execGetViewportSize) },
		{ TEXT("intUUIScreenObjectexecGetViewportOrigin"), static_cast<Native>(&UUIScreenObject::execGetViewportOrigin) },
		{ TEXT("intUUIScreenObjectexecGetViewportScale"), static_cast<Native>(&UUIScreenObject::execGetViewportScale) },
		{ TEXT("intUUIScreenObjectexecGetViewportOffset"), static_cast<Native>(&UUIScreenObject::execGetViewportOffset) },
		{ TEXT("intUUIScreenObjectexecRebuildNavigationLinks"), static_cast<Native>(&UUIScreenObject::execRebuildNavigationLinks) },
		{ TEXT("intUUIScreenObjectexecRequestPrimitiveReview"), static_cast<Native>(&UUIScreenObject::execRequestPrimitiveReview) },
		{ TEXT("intUUIScreenObjectexecRequestFormattingUpdate"), static_cast<Native>(&UUIScreenObject::execRequestFormattingUpdate) },
		{ TEXT("intUUIScreenObjectexecRequestSceneUpdate"), static_cast<Native>(&UUIScreenObject::execRequestSceneUpdate) },
		{ TEXT("intUUIScreenObjectexecGetObjectCount"), static_cast<Native>(&UUIScreenObject::execGetObjectCount) },
		{ TEXT("intUUIScreenObjectexecGetChildren"), static_cast<Native>(&UUIScreenObject::execGetChildren) },
		{ TEXT("intUUIScreenObjectexecContainsChildOfClass"), static_cast<Native>(&UUIScreenObject::execContainsChildOfClass) },
		{ TEXT("intUUIScreenObjectexecContainsChild"), static_cast<Native>(&UUIScreenObject::execContainsChild) },
		{ TEXT("intUUIScreenObjectexecFindChildIndex"), static_cast<Native>(&UUIScreenObject::execFindChildIndex) },
		{ TEXT("intUUIScreenObjectexecFindChildUsingID"), static_cast<Native>(&UUIScreenObject::execFindChildUsingID) },
		{ TEXT("intUUIScreenObjectexecFindChild"), static_cast<Native>(&UUIScreenObject::execFindChild) },
		{ TEXT("intUUIScreenObjectexecReplaceChild"), static_cast<Native>(&UUIScreenObject::execReplaceChild) },
		{ TEXT("intUUIScreenObjectexecRemoveChildren"), static_cast<Native>(&UUIScreenObject::execRemoveChildren) },
		{ TEXT("intUUIScreenObjectexecRemoveChild"), static_cast<Native>(&UUIScreenObject::execRemoveChild) },
		{ TEXT("intUUIScreenObjectexecInsertChild"), static_cast<Native>(&UUIScreenObject::execInsertChild) },
		{ TEXT("intUUIScreenObjectexecInitialize"), static_cast<Native>(&UUIScreenObject::execInitialize) },
		{ TEXT("intUUIScreenObjectexecCreateWidget"), static_cast<Native>(&UUIScreenObject::execCreateWidget) },
		{ TEXT("intUUIScreenObjectexecPlayUISound"), static_cast<Native>(&UUIScreenObject::execPlayUISound) },
		{ TEXT("intUUIScreenObjectexecGetPlayerOwner"), static_cast<Native>(&UUIScreenObject::execGetPlayerOwner) },
		{ TEXT("intUUIScreenObjectexecInitializePlayerTracking"), static_cast<Native>(&UUIScreenObject::execInitializePlayerTracking) },
		{ TEXT("intUUIScreenObjectexecRemovePlayerData"), static_cast<Native>(&UUIScreenObject::execRemovePlayerData) },
		{ TEXT("intUUIScreenObjectexecCreatePlayerData"), static_cast<Native>(&UUIScreenObject::execCreatePlayerData) },
		{ TEXT("intUUIScreenObjectexecIsInitialized"), static_cast<Native>(&UUIScreenObject::execIsInitialized) },
	};
	static_assert(ARRAY_COUNT(Table) == 80);
	for (const auto& Entry : Table)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Callback;
		}
	}
	return NULL;
}
}

void InitializeRetailUIScreenObjectRegistrant(INT& Lookup)
{
	UUIScreenObject::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindScreenObjectNative);
}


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

void UUIScreenObject::CreatePlayerData(INT PlayerIndex, ULocalPlayer* AddedPlayer)
{
	FocusControls.InsertZeroed(PlayerIndex);
	FocusPropagation.InsertZeroed(PlayerIndex);
	for (INT ChildIndex = 0; ChildIndex < Children.Num(); ++ChildIndex)
	{
		Children(ChildIndex)->CreatePlayerData(PlayerIndex, AddedPlayer);
	}
}

void UUIScreenObject::RemovePlayerData(INT PlayerIndex, ULocalPlayer* RemovedPlayer)
{
	const INT NextPlayerIndex = PlayerIndex + 1;
	if (FocusControls.IsValidIndex(PlayerIndex) && FocusControls.IsValidIndex(NextPlayerIndex)
		&& FocusControls(PlayerIndex).FocusedControl && !FocusControls(NextPlayerIndex).FocusedControl)
	{
		FocusControls(NextPlayerIndex) = FocusControls(PlayerIndex);
	}
	FocusControls.Remove(PlayerIndex);
	FocusPropagation.Remove(PlayerIndex);
	for (INT ChildIndex = 0; ChildIndex < Children.Num(); ++ChildIndex)
	{
		Children(ChildIndex)->RemovePlayerData(PlayerIndex, RemovedPlayer);
	}
}

void UUIScreenObject::PreInitialize()
{
	InitializePlayerTracking();
}

void UUIScreenObject::Initialize(UUIScene* InOwnerScene, UUIObject*)
{
	if (!HasAnyFlags(RF_Transient))
	{
		SetFlags(RF_Transactional);
	}

	if (EventProvider)
	{
		if (EventProvider->GetOuter() != this)
		{
			UUIComp_Event* OwnedProvider = NULL;
			for (TObjectIterator<UUIComp_Event> It; It; ++It)
			{
				if (It->GetOuter() == this)
				{
					OwnedProvider = *It;
					break;
				}
			}

			if (!OwnedProvider)
			{
				UUIScreenObject* Archetype = CastChecked<UUIScreenObject>(GetArchetype());
				if (UUIComp_Event* Template = Archetype->EventProvider)
				{
					const EObjectFlags ProviderFlags = GetMaskedFlags(RF_ArchetypeObject | RF_Public | RF_Transactional);
					OwnedProvider = ConstructObject<UUIComp_Event>(Template->GetClass(), this, NAME_None,
						ProviderFlags, Template, this);
					OwnedProvider->TemplateName = Template->TemplateName;
				}
			}
			EventProvider = OwnedProvider;
			MarkPackageDirty(TRUE);
		}
		EventProvider->InitializeEventProvider(GIsGame);
	}

	ProcessEvent(FindFunctionChecked(ENGINE_Initialized), NULL);
	UUIScene* Scene = InOwnerScene ? InOwnerScene : CastChecked<UUIScene>(this);
	if (Scene->SceneClient)
	{
		static UClass* InitializedEventClass = LoadClass<UUIEvent>(NULL, TEXT("Engine.UIEvent_Initialized"),
			NULL, LOAD_None, NULL);
		const INT PlayerCount = Max(GetSupportedPlayerCount(), 1);
		for (INT PlayerIndex = 0; PlayerIndex < PlayerCount; ++PlayerIndex)
		{
			ActivateInitialState(PlayerIndex);
			ActivateEventByClass(PlayerIndex, InitializedEventClass, this, TRUE, NULL, NULL);
		}
	}
}

void UUIScreenObject::Created(UUIScreenObject* CreatorContainer)
{
	if (CreatorContainer && (CreatorContainer->HasAnyFlags(RF_ArchetypeObject)
		|| CreatorContainer->IsAPrefabArchetype() || CreatorContainer->IsA(UUIPrefab::StaticClass())))
	{
		Modify(FALSE);
		SetFlags(CreatorContainer->GetMaskedFlags(RF_ArchetypeObject | RF_Public) | RF_Transactional);
	}

	if (EventProvider)
	{
		EventProvider->EnsureEventContainer();
	}

	TArray<UUIObject*> Widgets;
	TArchiveObjectReferenceCollector<UUIObject> Collector(&Widgets, this);
	Serialize(Collector);
	for (INT Index = 0; Index < Widgets.Num(); ++Index)
	{
		Widgets(Index)->Created(this);
	}
}

UUIObject* UUIScreenObject::CreateWidget(UUIScreenObject* WidgetOwner, UClass* WidgetClass,
	UObject* WidgetArchetype, FName WidgetName)
{
	if (!WidgetArchetype)
	{
		WidgetArchetype = WidgetClass->GetDefaultObject();
	}
	FObjectDuplicationParameters Duplicate(WidgetArchetype, WidgetOwner);
	Duplicate.DestClass = WidgetClass;
	Duplicate.DestName = WidgetName;
	Duplicate.FlagMask = WidgetOwner->GetMaskedFlags(RF_ArchetypeObject | RF_Public);
	if (!WidgetOwner->HasAnyFlags(RF_ArchetypeObject) && WidgetOwner->IsA(UUIScene::StaticClass()))
	{
		Duplicate.FlagMask &= ~RF_Public;
	}
	Duplicate.ApplyFlags = RF_Transactional;
	Duplicate.bMigrateArchetypes = TRUE;
	if (UUIComp_Event* Provider = CastChecked<UUIScreenObject>(WidgetArchetype)->EventProvider)
	{
		for (INT Index = 0; Index < Provider->DefaultEvents.Num(); ++Index)
		{
			if (UUIEvent* Template = Provider->DefaultEvents(Index).EventTemplate)
			{
				Duplicate.DuplicationSeed.Set(Template, Template);
			}
		}
	}

	UUIObject* Widget = CastChecked<UUIObject>(StaticDuplicateObjectEx(Duplicate));
	Widget->Modify(FALSE);
	Widget->Created(WidgetOwner);
	return Widget;
}

void UUIScreenObject::execCreateWidget(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, WidgetOwner);
	P_GET_OBJECT(UClass, WidgetClass);
	P_GET_OBJECT_OPTX(UObject, WidgetArchetype, NULL);
	P_GET_NAME_OPTX(WidgetName, NAME_None);
	P_FINISH;
	*static_cast<UUIObject**>(Result) = CreateWidget(WidgetOwner, WidgetClass, WidgetArchetype, WidgetName);
}

INT UUIScreenObject::InsertChild(UUIObject* NewChild, INT InsertIndex, UBOOL bRenameExisting)
{
	if (!NewChild || NewChild->GetParent())
	{
		return INDEX_NONE;
	}
	if (InsertIndex == INDEX_NONE)
	{
		InsertIndex = Children.Num();
	}
	UUIObject* ExistingChild = FindChild(NewChild->WidgetTag, FALSE);
	if (ExistingChild && (ExistingChild == NewChild || !bRenameExisting))
	{
		return INDEX_NONE;
	}

	Children.InsertItem(NewChild, InsertIndex);
	if (ExistingChild && bRenameExisting == TRUE)
	{
		ExistingChild->Modify(FALSE);
		const EObjectFlags PublicFlag = ExistingChild->GetMaskedFlags(RF_Public);
		ExistingChild->ClearFlags(RF_Public);
		ExistingChild->Rename(NULL, this, REN_ForceNoResetLoaders);
		ExistingChild->SetFlags(PublicFlag);
	}
	if (NewChild->GetOuter() != this && NewChild->AllowsWidgetOuterChange())
	{
		NewChild->Modify(FALSE);
		NewChild->Rename(*NewChild->GetName(), this, REN_ForceNoResetLoaders);
	}

	UUIScene* Scene = GetScene();
	if (IsInitialized() && NewChild->GetScene() != Scene)
	{
		NewChild->PreInitialize();
		NewChild->Initialize(Scene, Cast<UUIObject>(this));
		NewChild->eventPostInitialize();
	}
	NotifyAddedChild(this, NewChild);
	if (IsInitialized())
	{
		if (!HasAnyFlags(RF_ArchetypeObject))
		{
			IUIDataStoreSubscriber* Subscriber = static_cast<IUIDataStoreSubscriber*>(
				NewChild->GetInterfaceAddress(UUIDataStoreSubscriber::StaticClass()));
			if (Subscriber)
			{
				Subscriber->RefreshSubscriberValue(INDEX_NONE);
			}
		}
		if (Scene)
		{
			Scene->RequestSceneUpdate(TRUE, FALSE, TRUE, FALSE);
			if (NewChild->bSupports3DPrimitives)
			{
				Scene->bUpdatePrimitiveUsage = FALSE;
				Scene->bUsesPrimitives = TRUE;
				Scene->RequestPrimitiveUpdate(TRUE, FALSE);
			}
		}
	}
	return InsertIndex;
}

void UUIScreenObject::execInsertChild(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIObject, NewChild);
	P_GET_INT_OPTX(InsertIndex, INDEX_NONE);
	P_GET_UBOOL_OPTX(bRenameExisting, FALSE);
	P_FINISH;
	*static_cast<INT*>(Result) = InsertChild(NewChild, InsertIndex, bRenameExisting);
}

UBOOL UUIScreenObject::RemoveChild(UUIObject* ExistingChild, TArray<UUIObject*>* ExclusionSet)
{
	const INT ChildIndex = Children.FindItemIndex(ExistingChild);
	if (ChildIndex == INDEX_NONE)
	{
		return FALSE;
	}
	ExistingChild->RemoveFromRoot();
	ExistingChild->NotifyRemovedFromParent(this, ExclusionSet);
	Children.Remove(ChildIndex);
	ExistingChild->OwnerScene = NULL;
	ExistingChild->Owner = NULL;
	NotifyRemovedChild(this, ExistingChild, ExclusionSet);
	RequestSceneUpdate(TRUE, FALSE, TRUE, FALSE);
	if (ExistingChild->bSupports3DPrimitives)
	{
		RequestPrimitiveUpdate(TRUE, TRUE);
	}
	return TRUE;
}

TArray<UUIObject*> UUIScreenObject::RemoveChildren(const TArray<UUIObject*>& ChildrenToRemove)
{
	TArray<UUIObject*> Pending = ChildrenToRemove;
	TArray<UUIObject*> Failed;
	TArray<UUIObject*> Notify;
	TArray<UUIObject*> ExclusionSet;
	for (INT Index = Pending.Num() - 1; Index >= 0; --Index)
	{
		UUIObject* Widget = Pending(Index);
		if (Children.ContainsItem(Widget))
		{
			Notify.AddItem(Widget);
			ExclusionSet.AddItem(Widget);
			ExclusionSet.Append(Widget->GetChildren(TRUE, NULL));
		}
		else
		{
			Failed.AddItem(Widget);
			Pending.Remove(Index);
		}
	}

	for (INT Index = 0; Index < Pending.Num(); ++Index)
	{
		UUIObject* Widget = Pending(Index);
		const INT ChildIndex = Children.FindItemIndex(Widget);
		Widget->RemoveFromRoot();
		Widget->NotifyRemovedFromParent(this, &ExclusionSet);
		Children.Remove(ChildIndex);
	}
	for (INT Index = 0; Index < Notify.Num(); ++Index)
	{
		UUIObject* Widget = Notify(Index);
		Widget->OwnerScene = NULL;
		Widget->Owner = NULL;
		NotifyRemovedChild(this, Widget, &ExclusionSet);
	}
	if (Notify.Num())
	{
		RequestFormattingUpdate();
		RequestSceneUpdate(TRUE, TRUE, TRUE, TRUE);
	}
	return Failed;
}

UBOOL UUIScreenObject::ReplaceChild(UUIObject* ExistingChild, UUIObject* NewChild)
{
	if (!ExistingChild || !NewChild || ExistingChild == NewChild)
	{
		return FALSE;
	}
	const INT ChildIndex = Children.FindItemIndex(ExistingChild);
	Modify(FALSE);
	ExistingChild->Modify(FALSE);
	if (ChildIndex == INDEX_NONE || !RemoveChild(ExistingChild))
	{
		return FALSE;
	}
	NewChild->Modify(FALSE);
	if (InsertChild(NewChild, ChildIndex, TRUE) != INDEX_NONE)
	{
		return TRUE;
	}
	InsertChild(ExistingChild, ChildIndex, TRUE);
	return FALSE;
}

void UUIScreenObject::NotifyRemovedChild(UUIScreenObject* WidgetOwner, UUIObject* OldChild,
	const TArray<UUIObject*>* ExclusionSet)
{
	if (WidgetOwner == this)
	{
		for (INT PlayerIndex = 0; PlayerIndex < UUIInteraction::GetPlayerCount(); ++PlayerIndex)
		{
			if (FocusControls.IsValidIndex(PlayerIndex))
			{
				FPlayerInteractionData& Controls = FocusControls(PlayerIndex);
				if (Controls.FocusedControl == OldChild)
				{
					Controls.FocusedControl = NULL;
				}
				if (Controls.LastFocusedControl == OldChild)
				{
					Controls.LastFocusedControl = NULL;
				}
			}
		}
	}
	struct
	{
		UUIScreenObject* WidgetOwner;
		UUIObject* OldChild;
		TArray<UUIObject*> ExclusionSet;
	} Parms;
	Parms.WidgetOwner = WidgetOwner;
	Parms.OldChild = OldChild;
	if (ExclusionSet)
	{
		Parms.ExclusionSet = *ExclusionSet;
	}
	ProcessEvent(FindFunctionChecked(ENGINE_RemovedChild), &Parms);
}

void UUIScreenObject::GetDockedWidgets(TArray<UUIObject*>& OutWidgets, EUIWidgetFace SourceFace,
	EUIWidgetFace TargetFace)
{
	if (UUIScene* Scene = GetScene())
	{
		const TArray<UUIObject*> Widgets = Scene->GetChildren(TRUE, NULL);
		for (INT Index = 0; Index < Widgets.Num(); ++Index)
		{
			UUIObject* Widget = Widgets(Index);
			if (Widget && Widget->IsDockedTo(this, SourceFace, TargetFace))
			{
				OutWidgets.AddUniqueItem(Widget);
			}
		}
	}
}

void UUIScreenObject::execRemoveChild(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIObject, ExistingChild);
	P_GET_TARRAY_OPTX(UUIObject*, ExclusionSet, TArray<UUIObject*>());
	const UBOOL bHasExclusionSet = (GRuntimeUCFlags & RUC_SkippedOptionalParm) == 0;
	P_FINISH;
	*static_cast<UBOOL*>(Result) = RemoveChild(ExistingChild, bHasExclusionSet ? &ExclusionSet : NULL);
}

void UUIScreenObject::execRemoveChildren(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY(UUIObject*, ChildrenToRemove);
	P_FINISH;
	*static_cast<TArray<UUIObject*>*>(Result) = RemoveChildren(ChildrenToRemove);
}

void UUIScreenObject::execReplaceChild(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIObject, ExistingChild);
	P_GET_OBJECT(UUIObject, NewChild);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ReplaceChild(ExistingChild, NewChild);
}

void UUIScreenObject::execGetDockedWidgets(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIObject*, OutWidgets);
	P_GET_BYTE_OPTX(SourceFace, UIFACE_MAX);
	P_GET_BYTE_OPTX(TargetFace, UIFACE_MAX);
	P_FINISH;
	GetDockedWidgets(OutWidgets, static_cast<EUIWidgetFace>(SourceFace), static_cast<EUIWidgetFace>(TargetFace));
}

void UUIScreenObject::NotifyAddedChild(UUIScreenObject* WidgetOwner, UUIObject* NewChild)
{
	struct
	{
		UUIScreenObject* WidgetOwner;
		UUIObject* NewChild;
	} Parms = { WidgetOwner, NewChild };
	ProcessEvent(FindFunctionChecked(ENGINE_AddedChild), &Parms);
}

void UUIScreenObject::ActivateInitialState(INT PlayerIndex)
{
	if (HasActiveStateOfClass(InitialState, PlayerIndex, NULL))
	{
		return;
	}
	UClass* EnabledState = UUIState_Enabled::StaticClass();
	if (InitialState == EnabledState || InitialState == UUIState_Disabled::StaticClass()
		|| ActivateStateByClass(EnabledState, PlayerIndex))
	{
		ActivateStateByClass(InitialState, PlayerIndex);
	}
}

void UUIScreenObject::eventPostInitialize()
{
	ProcessEvent(FindFunctionChecked(ENGINE_PostInitialize), NULL);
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

void UUIScreenObject::RebuildNavigationLinks()
{
	if (GIsGame)
	{
		INT NextTabIndex = 0;
		for (INT Index = 0; Index < Children.Num(); ++Index)
		{
			if (UUIObject* Child = Children(Index))
			{
				NextTabIndex = Max(NextTabIndex, Child->TabIndex + 1);
			}
		}
		for (INT Index = 0; Index < Children.Num(); ++Index)
		{
			UUIObject* Child = Children(Index);
			if (Child && Child->TabIndex == INDEX_NONE)
			{
				for (INT PlayerIndex = 0; PlayerIndex < FocusPropagation.Num(); ++PlayerIndex)
				{
					if (Child->CanAcceptFocus(PlayerIndex))
					{
						Child->TabIndex = NextTabIndex++;
						break;
					}
				}
			}
		}
	}
	RebuildKeyboardNavigation();
	if (UUIObject* Widget = Cast<UUIObject>(this))
	{
		Widget->RebuildDirectionalNavigation();
	}
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		Children(Index)->RebuildNavigationLinks();
	}
}

void UUIScreenObject::execRebuildNavigationLinks(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	RebuildNavigationLinks();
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
				Child->InitializePlayerTracking();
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

UBOOL UUIScreenObject::SetEnabled(UBOOL bEnabled, INT PlayerIndex)
{
	UClass* Enabled = UUIState_Enabled::StaticClass();
	UClass* Disabled = UUIState_Disabled::StaticClass();
	// The entering Disabled state uses the old Enabled position to release focus and pressed states.
	if (!ActivateStateByClass(bEnabled ? Enabled : Disabled, PlayerIndex))
	{
		return FALSE;
	}
	DeactivateStateByClass(bEnabled ? Disabled : Enabled, PlayerIndex);
	return TRUE;
}

UBOOL UUIScreenObject::ConditionalPropagateEnabledState(INT PlayerIndex, UBOOL bForce)
{
	return bForce && PropagateEnabledStateToChildren(PlayerIndex);
}

UBOOL UUIScreenObject::PropagateEnabledStateToChildren(INT PlayerIndex)
{
	const TArray<UUIObject*> Descendants = GetChildren(TRUE, NULL);
	const UBOOL bEnabled = IsEnabled(PlayerIndex, FALSE);
	UBOOL bResult = Descendants.Num() == 0;
	for (INT Index = 0; Index < Descendants.Num(); ++Index)
	{
		UUIObject* Child = Descendants(Index);
		if (Child && Child->IsInitialized())
		{
			bResult |= Child->SetEnabled(bEnabled, PlayerIndex);
		}
	}
	return bResult;
}

UBOOL UUIScreenObject::IsFocused(INT PlayerIndex) const
{
	return HasActiveStateOfClass(UUIState_Focused::StaticClass(), PlayerIndex, NULL);
}

UBOOL UUIScreenObject::IsActive(INT PlayerIndex) const
{
	return HasActiveStateOfClass(UUIState_Active::StaticClass(), PlayerIndex, NULL);
}

UBOOL UUIScreenObject::IsPressed(INT PlayerIndex) const
{
	return HasActiveStateOfClass(UUIState_Pressed::StaticClass(), PlayerIndex, NULL);
}

namespace
{
FViewport* GetScreenObjectRenderViewport(const UUIScreenObject& Widget)
{
	const UUIScene* Scene = Widget.GetScene();
	return Scene && Scene->SceneClient ? Scene->SceneClient->RenderViewport : NULL;
}
}

UBOOL UUIScreenObject::IsHoldingCtrl(INT)
{
	FViewport* Viewport = GetScreenObjectRenderViewport(*this);
	return Viewport && IsCtrlDown(Viewport);
}

UBOOL UUIScreenObject::IsHoldingAlt(INT)
{
	FViewport* Viewport = GetScreenObjectRenderViewport(*this);
	return Viewport && IsAltDown(Viewport);
}

UBOOL UUIScreenObject::IsHoldingShift(INT)
{
	FViewport* Viewport = GetScreenObjectRenderViewport(*this);
	return Viewport && IsShiftDown(Viewport);
}

UBOOL UUIScreenObject::PlayUISound(FName SoundCueName, INT PlayerIndex)
{
	UUIInteraction* Controller = UUIRoot::GetCurrentUIController();
	return Controller ? Controller->PlayUISound(SoundCueName, PlayerIndex) : FALSE;
}

UBOOL UUIScreenObject::IsEnabled(INT PlayerIndex, UBOOL bCheckParents)
{
	UClass* EnabledClass = UUIState_Enabled::StaticClass();
	if (!HasActiveStateOfClass(EnabledClass, PlayerIndex, NULL))
	{
		return FALSE;
	}
	if (bCheckParents)
	{
		for (UUIScreenObject* Parent = GetParent(); Parent; Parent = Parent->GetParent())
		{
			if (!Parent->HasActiveStateOfClass(EnabledClass, PlayerIndex, NULL))
			{
				return FALSE;
			}
		}
	}
	return TRUE;
}

UBOOL UUIScreenObject::CanAcceptFocus(INT PlayerIndex)
{
	if (bHidden || !IsEnabled(PlayerIndex, TRUE) || !AcceptsPlayerInput(PlayerIndex))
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

UBOOL UUIScreenObject::IsAPrefabArchetype(UObject** OwnerPrefab) const
{
	UObject* Prefab = GetOuter();
	if (IsPendingKill() && Prefab == GetTransientPackage())
	{
		Prefab = const_cast<UUIScreenObject*>(this)->GetParent();
	}
	while (Prefab && !Prefab->IsA(UUIPrefab::StaticClass()))
	{
		Prefab = Prefab->GetOuter();
	}
	if (Prefab && OwnerPrefab)
	{
		*OwnerPrefab = Prefab;
	}
	return Prefab != NULL;
}

UBOOL UUIScreenObject::IsInPrefabInstance() const
{
	return GetArchetype<UUIScreenObject>()->IsAPrefabArchetype();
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
FName UUIScreenObject::GetWidgetTag() const
{
	return NAME_None;
}

FString UUIScreenObject::GetWidgetPathName()
{
	return FString();
}

void UUIScreenObject::GetSupportedPlayerIndexes(TArray<INT>& OutIndexes) const
{
	OutIndexes.Empty();
	for (INT PlayerIndex = 0; PlayerIndex < UCONST_MAX_SUPPORTED_GAMEPADS; ++PlayerIndex)
	{
		if (AcceptsPlayerInput(PlayerIndex))
		{
			OutIndexes.AddItem(PlayerIndex);
		}
	}
}

UBOOL UUIScreenObject::AcceptsPlayerInput(INT PlayerIndex) const
{
	return static_cast<UINT>(PlayerIndex) < UCONST_MAX_SUPPORTED_GAMEPADS &&
		(PlayerInputMask & (1u << PlayerIndex)) != 0;
}

void UUIScreenObject::InitializeScenePrimitives(FSceneInterface* PrimitiveScene)
{
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		Children(Index)->InitializeScenePrimitives(PrimitiveScene);
	}
}

void UUIScreenObject::PreRenderScenePrimitives(FSceneInterface* PrimitiveScene)
{
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		UUIObject* Child = Children(Index);
		Child->UpdateWidgetPrimitives(PrimitiveScene);
		Child->PreRenderScenePrimitives(PrimitiveScene);
	}
}

void UUIScreenObject::IssuePreRenderCallback()
{
	if (__OnPreRenderCallBack__Delegate.IsCallable(this))
	{
		ProcessDelegate(ENGINE_OnPreRenderCallBack, &__OnPreRenderCallBack__Delegate, NULL);
	}
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		Children(Index)->IssuePreRenderCallback();
	}
}

void UUIScreenObject::RequestSceneUpdate(UBOOL bDocking, UBOOL bPositions, UBOOL bNavigation, UBOOL bWidgetStyles)
{
	if (UUIScene* Scene = GetScene())
	{
		Scene->RequestSceneUpdate(bDocking, bPositions, bNavigation, bWidgetStyles);
	}
}

void UUIScreenObject::RequestFormattingUpdate()
{
	if (UUIScene* Scene = GetScene())
	{
		Scene->RequestFormattingUpdate();
	}
}

void UUIScreenObject::RequestPrimitiveUpdate(UBOOL bInitializePrimitives, UBOOL bRecheckPrimitiveUsage)
{
	if (UUIScene* Scene = GetScene())
	{
		Scene->RequestPrimitiveUpdate(bInitializePrimitives, bRecheckPrimitiveUsage);
	}
}

void UUIScreenObject::NotifyActiveSkinChanged()
{
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		Children(Index)->NotifyActiveSkinChanged();
	}
	if (__NotifyActiveSkinChanged__Delegate.IsCallable(this))
	{
		ProcessDelegate(ENGINE_NotifyActiveSkinChanged, &__NotifyActiveSkinChanged__Delegate, NULL);
	}
}

UBOOL UUIScreenObject::ProcessInputChar(INT PlayerIndex, TCHAR)
{
	UUIEvent_ProcessInput* Processor = EventProvider ? EventProvider->InputProcessor : NULL;
	if (!Processor)
	{
		return FALSE;
	}

	TArray<FInputKeyAction> StateActions;
	Processor->ActionMap.MultiFind(KEY_Character, StateActions);
	UBOOL bHandled = FALSE;
	for (INT ActionIndex = 0; ActionIndex < StateActions.Num(); ++ActionIndex)
	{
		const TArray<USequenceAction*>& Actions = StateActions(ActionIndex).ActionsToExecute;
		for (INT Index = 0; Index < Actions.Num(); ++Index)
		{
			USequenceAction* Action = Actions(Index);
			Action->PlayerIndex = PlayerIndex;
			bHandled = EventProvider->EventContainer->QueueSequenceOp(Action, FALSE) || bHandled;
		}
	}
	return bHandled;
}

namespace
{
UBOOL ModifiersMatch(BYTE Mask, const FInputEventParameters& Event)
{
	return (Mask & (Event.bAltPressed ? KEYMODIFIER_AltExcluded : KEYMODIFIER_AltRequired)) == 0
		&& (Mask & (Event.bCtrlPressed ? KEYMODIFIER_CtrlExcluded : KEYMODIFIER_CtrlRequired)) == 0
		&& (Mask & (Event.bShiftPressed ? KEYMODIFIER_ShiftExcluded : KEYMODIFIER_ShiftRequired)) == 0;
}

template<class Parameters>
UBOOL DispatchInputDelegate(UUIScreenObject& Widget, FName Name, const FScriptDelegate& Delegate,
	const Parameters& Event)
{
	if (!Delegate.IsCallable(&Widget))
	{
		return FALSE;
	}
	struct
	{
		Parameters EventParms;
		UBOOL ReturnValue;
	} Parms = { Event, FALSE };
	Widget.ProcessDelegate(Name, &Delegate, &Parms);
	return Parms.ReturnValue;
}
}

UBOOL UUIScreenObject::ResolveInputAlias(const FInputEventParameters& EventParms, FName& InputAliasName) const
{
	const FUIInputAliasClassMap* WidgetAliases =
		UUIRoot::GetCurrentUIController()->FindInputAliasMap(GetClass());
	if (WidgetAliases)
	{
		for (INT StateIndex = StateStack.Num() - 1; StateIndex >= 0; --StateIndex)
		{
			const FUIInputAliasMap* State = WidgetAliases->StateLookupTable.Find(StateStack(StateIndex)->GetClass());
			if (State)
			{
				TArray<FUIInputAliasValue> Aliases;
				State->InputAliasLookupTable.MultiFind(EventParms.InputKeyName, Aliases);
				for (INT AliasIndex = 0; AliasIndex < Aliases.Num(); ++AliasIndex)
				{
					const FUIInputAliasValue& Alias = Aliases(AliasIndex);
					if (ModifiersMatch(Alias.ModifierFlagMask, EventParms))
					{
						InputAliasName = Alias.InputAliasName;
						return TRUE;
					}
				}
			}
		}
	}
	return FALSE;
}

UBOOL UUIScreenObject::ProcessStateInput(const FInputEventParameters& EventParms)
{
	const UUIEvent_ProcessInput* Processor = EventProvider ? EventProvider->InputProcessor : NULL;
	UBOOL bHandled = FALSE;
	if (Processor)
	{
		TArray<FInputKeyAction> StateActions;
		Processor->ActionMap.MultiFind(EventParms.InputKeyName, StateActions);
		for (INT Index = 0; Index < StateActions.Num(); ++Index)
		{
			const FInputKeyAction& Entry = StateActions(Index);
			if (Entry.InputKeyState != EventParms.EventType)
			{
				continue;
			}
			if (Entry.ActionsToExecute.Num() == 0)
			{
				return TRUE;
			}
			for (INT ActionIndex = 0; ActionIndex < Entry.ActionsToExecute.Num(); ++ActionIndex)
			{
				USequenceAction* Action = Entry.ActionsToExecute(ActionIndex);
				if (Action)
				{
					Action->PlayerIndex = EventParms.PlayerIndex;
					bHandled = Action->ParentSequence->QueueSequenceOp(Action, FALSE);
				}
				else
				{
					bHandled = TRUE;
				}
			}
		}
	}
	return bHandled;
}

UBOOL UUIScreenObject::ProcessInput(const FInputEventParameters& EventParms)
{
	if (DispatchInputDelegate(*this, ENGINE_OnRawInputKey, __OnRawInputKey__Delegate, EventParms)
		|| ProcessStateInput(EventParms))
	{
		return TRUE;
	}
	FName InputAliasName;
	if (!ResolveInputAlias(EventParms, InputAliasName))
	{
		return FALSE;
	}
	const FSubscribedInputEventParameters SubscribedParms(EventParms, InputAliasName);
	if (EventParms.EventType == IE_Axis)
	{
		return DispatchInputDelegate(*this, ENGINE_OnProcessInputAxis, __OnProcessInputAxis__Delegate, SubscribedParms)
			|| ProcessInputAxis(SubscribedParms);
	}
	return DispatchInputDelegate(*this, ENGINE_OnProcessInputKey, __OnProcessInputKey__Delegate, SubscribedParms)
		|| ProcessInputKey(SubscribedParms);
}

UBOOL UUIScreenObject::CanPropagateFocusFor(const UUIObject* Child) const
{
	return Child && (ContainsChild(Child, FALSE) || Child->IsA(UUIContextMenu::StaticClass()));
}

UBOOL UUIScreenObject::SupportsState(UClass* StateClass) const
{
	for (INT Index = 0; Index < InactiveStates.Num(); ++Index)
	{
		if (InactiveStates(Index) && InactiveStates(Index)->IsA(StateClass))
		{
			return TRUE;
		}
	}
	return FALSE;
}

void UUIScreenObject::SetFocusedControl(UUIObject* Child, INT PlayerIndex)
{
	FPlayerInteractionData& Controls = FocusControls(PlayerIndex);
	Controls.FocusedControl = Child;
	if (Child)
	{
		Controls.LastFocusedControl = Child;
	}
}

UBOOL UUIScreenObject::SetFocus(UUIScreenObject* Sender, INT PlayerIndex)
{
	if (bHidden)
	{
		return FALSE;
	}
	if (Sender ? Sender != GetParent() : !CanAcceptFocus(PlayerIndex))
	{
		UUIObject* Child = Cast<UUIObject>(Sender);
		return CanPropagateFocusFor(Child) && GainFocus(Child, PlayerIndex);
	}

	if (SetFocusToChild(GetLastFocusedControl(FALSE, PlayerIndex), PlayerIndex))
	{
		return TRUE;
	}
	return CanAcceptFocus(PlayerIndex) && GainFocus(NULL, PlayerIndex);
}

UBOOL UUIScreenObject::SetFocusToChild(UUIObject* Child, INT PlayerIndex)
{
	if (Child)
	{
		return (CanPropagateFocusFor(Child) && Child->SetFocus(this, PlayerIndex))
			|| GetFocusedControl(FALSE, PlayerIndex) == Child;
	}

	UUIObject* First = FocusPropagation(PlayerIndex).FirstFocusTarget;
	return CanPropagateFocusFor(First) && First->SetFocus(this, PlayerIndex);
}

UBOOL UUIScreenObject::GainFocus(UUIObject* Child, INT PlayerIndex)
{
	if (bNeverFocus)
	{
		return FALSE;
	}

	UClass* FocusedClass = UUIState_Focused::StaticClass();
	UUIScreenObject* Parent = GetParent();
	UBOOL bPreviousFocusCleared = TRUE;
	if (!Parent || (HasActiveStateOfClass(FocusedClass, PlayerIndex, NULL)
		&& Parent->GetFocusedControl(FALSE, PlayerIndex) == this))
	{
		UUIScreenObject* Root = GetScene();
		if (!Root)
		{
			Root = this;
		}
		FocusPropagation(PlayerIndex).bPendingReceiveFocus = HasActiveStateOfClass(FocusedClass, PlayerIndex, NULL);
		if (UUIObject* Previous = Root->GetFocusedControl(FALSE, PlayerIndex))
		{
			UUIObject* Leaf = Previous->GetFocusedControl(TRUE, PlayerIndex);
			bPreviousFocusCleared = (Leaf ? Leaf : Previous)->KillFocus(NULL, PlayerIndex);
		}
	}

	const UBOOL bAlreadyFocused = HasActiveStateOfClass(FocusedClass, PlayerIndex, NULL);
	UBOOL bGainedFocus = FALSE;
	if (bPreviousFocusCleared)
	{
		UUIState* ActivatedState = NULL;
		if (bAlreadyFocused || (Child && !SupportsState(FocusedClass))
			|| ActivateStateByClass(FocusedClass, PlayerIndex, &ActivatedState))
		{
			bGainedFocus = TRUE;
			if (Parent)
			{
				Parent->SetFocus(this, PlayerIndex);
			}
			if (ActivatedState)
			{
				EventProvider->RegisterInputEvents(ActivatedState, PlayerIndex);
			}
			SetFocusedControl(Child, PlayerIndex);
		}
	}
	else if (bAlreadyFocused && Child)
	{
		UUIObject* Previous = GetFocusedControl(FALSE, 0);
		if (Previous && PlayerIndex != 0)
		{
			if (UUIObject* Current = Previous->GetFocusedControl(FALSE, PlayerIndex))
			{
				Previous = Current;
			}
		}
		if (Previous != Child)
		{
			SetFocusedControl(Child, PlayerIndex);
		}
	}

	FocusPropagation(PlayerIndex).bPendingReceiveFocus = FALSE;
	if (bGainedFocus && !Child)
	{
		if (UUIInteraction* Controller = UUIRoot::GetCurrentUIController())
		{
			Controller->PlayUISound(FocusedCue, PlayerIndex);
		}
	}
	return bGainedFocus;
}

UBOOL UUIScreenObject::KillFocus(UUIScreenObject* Sender, INT PlayerIndex)
{
	if (Sender ? Sender != GetParent()
		: !HasActiveStateOfClass(UUIState_Focused::StaticClass(), PlayerIndex, NULL))
	{
		UUIObject* Child = Cast<UUIObject>(Sender);
		return CanPropagateFocusFor(Child) && LoseFocus(Child, PlayerIndex);
	}

	if (UUIObject* Child = GetFocusedControl(FALSE, PlayerIndex))
	{
		if (CanPropagateFocusFor(Child))
		{
			return Child->KillFocus(this, PlayerIndex);
		}
		Child->KillFocus(NULL, PlayerIndex);
	}
	return LoseFocus(NULL, PlayerIndex);
}

UBOOL UUIScreenObject::LoseFocus(UUIObject* Child, INT PlayerIndex)
{
	if (FocusPropagation(PlayerIndex).bPendingReceiveFocus)
	{
		return FALSE;
	}

	UClass* FocusedClass = UUIState_Focused::StaticClass();
	if ((!Child || SupportsState(FocusedClass)) && !DeactivateStateByClass(FocusedClass, PlayerIndex))
	{
		return FALSE;
	}

	SetFocusedControl(NULL, PlayerIndex);
	if (UUIScreenObject* Parent = GetParent())
	{
		Parent->KillFocus(this, PlayerIndex);
	}
	return TRUE;
}

namespace
{
EUIWidgetFace GetNavigationInputFace(FName AliasName)
{
	if (AliasName == UIKEY_NavFocusLeft)  { return UIFACE_Left; }
	if (AliasName == UIKEY_NavFocusUp)    { return UIFACE_Top; }
	if (AliasName == UIKEY_NavFocusRight) { return UIFACE_Right; }
	if (AliasName == UIKEY_NavFocusDown)  { return UIFACE_Bottom; }
	return UIFACE_MAX;
}

UUIObject* GetNavigationTarget(UUIObject* Source, EUIWidgetFace Direction)
{
	const FUINavigationData& Links = Source->NavigationTargets;
	UUIObject* Forced = Links.ForcedNavigationTarget[Direction];
	return Forced || Links.bNullOverride[Direction] ? Forced : Links.NavigationTarget[Direction];
}
}

UBOOL UUIScreenObject::ProcessInputKey(const FSubscribedInputEventParameters& EventParms)
{
	if (EventParms.InputAliasName == UIKEY_Consume)
	{
		return TRUE;
	}

	const UBOOL bNavigate = EventParms.EventType == IE_Pressed || EventParms.EventType == IE_Repeat;
	if (EventParms.InputAliasName == UIKEY_NextControl || EventParms.InputAliasName == UIKEY_PrevControl)
	{
		if (bNavigate)
		{
			if (EventParms.InputAliasName == UIKEY_NextControl)
			{
				NextControl(this, EventParms.PlayerIndex);
			}
			else
			{
				PrevControl(this, EventParms.PlayerIndex);
			}
		}
		return TRUE;
	}

	const EUIWidgetFace Direction = GetNavigationInputFace(EventParms.InputAliasName);
	if (!bNavigate || Direction == UIFACE_MAX || !NavigateFocus(NULL, Direction, EventParms.PlayerIndex))
	{
		return FALSE;
	}

	if (UUIInteraction* Controller = UUIRoot::GetCurrentUIController())
	{
		switch (Direction)
		{
		case UIFACE_Left: Controller->PlayUISound(NavigateLeftCue, EventParms.PlayerIndex); break;
		case UIFACE_Top: Controller->PlayUISound(NavigateUpCue, EventParms.PlayerIndex); break;
		case UIFACE_Right: Controller->PlayUISound(NavigateRightCue, EventParms.PlayerIndex); break;
		case UIFACE_Bottom: Controller->PlayUISound(NavigateDownCue, EventParms.PlayerIndex); break;
		case UIFACE_MAX: break;
		}
	}
	return TRUE;
}

UBOOL UUIScreenObject::ProcessInputAxis(const FSubscribedInputEventParameters& EventParms)
{
	if (EventParms.InputAliasName == UIKEY_Consume)
	{
		return TRUE;
	}
	const EUIWidgetFace Direction = GetNavigationInputFace(EventParms.InputAliasName);
	return Direction != UIFACE_MAX && NavigateFocus(NULL, Direction, EventParms.PlayerIndex);
}

UBOOL UUIScreenObject::FocusFirstControl(UUIScreenObject*, INT PlayerIndex)
{
	UUIObject* Target = FocusPropagation(PlayerIndex).FirstFocusTarget;
	return Target && (Target->FocusFirstControl(this, PlayerIndex) || SetFocusToChild(Target, PlayerIndex));
}

UBOOL UUIScreenObject::FocusLastControl(UUIScreenObject*, INT PlayerIndex)
{
	UUIObject* Target = FocusPropagation(PlayerIndex).LastFocusTarget;
	return Target && (Target->FocusLastControl(this, PlayerIndex) || SetFocusToChild(Target, PlayerIndex));
}

UBOOL UUIScreenObject::NextControl(UUIScreenObject* Sender, INT PlayerIndex)
{
	if (UUIObject* Child = Cast<UUIObject>(Sender))
	{
		if (ContainsChild(Child, TRUE))
		{
			UUIObject* Target = Child->FocusPropagation(PlayerIndex).NextFocusTarget;
			if (Target && (Target->FocusFirstControl(this, PlayerIndex) || SetFocusToChild(Target, PlayerIndex)))
			{
				return TRUE;
			}
		}
	}

	UUIScreenObject* Parent = GetParent();
	return (Parent && Parent != Sender && Parent->NextControl(this, PlayerIndex))
		|| FocusFirstControl(NULL, PlayerIndex);
}

UBOOL UUIScreenObject::PrevControl(UUIScreenObject* Sender, INT PlayerIndex)
{
	if (UUIObject* Child = Cast<UUIObject>(Sender))
	{
		if (ContainsChild(Child, TRUE))
		{
			UUIObject* Target = Child->FocusPropagation(PlayerIndex).PrevFocusTarget;
			if (Target && (Target->FocusLastControl(this, PlayerIndex) || SetFocusToChild(Target, PlayerIndex)))
			{
				return TRUE;
			}
		}
	}

	UUIScreenObject* Parent = GetParent();
	return (Parent && Parent != Sender && Parent->PrevControl(this, PlayerIndex))
		|| FocusLastControl(NULL, PlayerIndex);
}

UBOOL UUIScreenObject::NavigateFocus(UUIScreenObject* Sender, EUIWidgetFace Direction, INT PlayerIndex)
{
	if (UUIObject* Child = Cast<UUIObject>(Sender))
	{
		if (Direction != UIFACE_MAX && ContainsChild(Child, TRUE))
		{
			UUIObject* Target = GetNavigationTarget(Child, Direction);
			UUIObject* Cursor = Target;
			for (; Target; Target = GetNavigationTarget(Target, Direction))
			{
				if (Target->CanAcceptFocus(PlayerIndex))
				{
					if (Target->SetFocus(NULL, PlayerIndex))
					{
						return TRUE;
					}
					break;
				}
				for (INT Step = 0; Cursor && Step != 2; ++Step)
				{
					Cursor = GetNavigationTarget(Cursor, Direction);
					if (Cursor == Target)
					{
						goto NavigationExhausted;
					}
				}
			}
		}
	}
NavigationExhausted:
	UUIScreenObject* Parent = GetParent();
	return Parent && Parent->NavigateFocus(this, Direction, PlayerIndex);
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

namespace
{
struct HUIHitProxy : HObject
{
	DECLARE_HIT_PROXY(HUIHitProxy, HObject);

	explicit HUIHitProxy(UUIObject* InWidget)
		: HObject(InWidget, HPP_Foreground)
		, Widget(InWidget)
	{}

	EMouseCursor GetMouseCursor() override { return MC_Cross; }

	UUIObject* Widget;
};
}

void UUIScreenObject::Render_Children(FCanvas* Canvas)
{
	RenderChildren(Canvas, FALSE);
}

void UUIScreenObject::RenderChildren(FCanvas* Canvas, UBOOL bCullTransparentChildren)
{
	UUIScene* Scene = GetScene();
	const FLOAT CanvasAlpha = Canvas->AlphaModulate;
	TArray<UUIObject*> ChildrenToRender(Children);
	for (INT Player = 0; Player < FocusControls.Num(); ++Player)
	{
		UUIObject* Focused = FocusControls(Player).FocusedControl;
		const INT Index = Focused ? ChildrenToRender.FindItemIndex(Focused) : INDEX_NONE;
		if (Index != INDEX_NONE)
		{
			ChildrenToRender.Remove(Index);
			ChildrenToRender.AddItem(Focused);
		}
	}

	for (INT Index = 0; Index < ChildrenToRender.Num(); ++Index)
	{
		UUIObject* Child = ChildrenToRender(Index);
		if (Child->bHidden ||
			(bCullTransparentChildren && !(Child->Opacity > static_cast<FLOAT>(KINDA_SMALL_NUMBER))))
		{
			continue;
		}

		Scene->RenderStack.AddItem(Child);
		Canvas->PushRelativeTransform(Child->GetLocalRenderTransform());
		Canvas->PushDepthSortKey(appCeil(Child->ZDepth));
		Render_Child(Canvas, *Child);
		Canvas->PopDepthSortKey();
		Canvas->PopTransform();
	}
	Canvas->AlphaModulate = CanvasAlpha;
}

void UUIScreenObject::Render_Child(FCanvas* Canvas, UUIObject& Child)
{
	const FLOAT CanvasAlpha = Canvas->AlphaModulate;
	if (Canvas->IsHitTesting())
	{
		Canvas->SetHitProxy(new HUIHitProxy(&Child));
		Canvas->AlphaModulate = 1.f;
		const FLOAT Left = Child.GetPositionInViewport(UIFACE_Left);
		const FLOAT Top = Child.GetPositionInViewport(UIFACE_Top);
		const FLOAT Width = Child.GetPositionInViewport(UIFACE_Right) - Left;
		const FLOAT Height = Child.GetPositionInViewport(UIFACE_Bottom) - Top;
		DrawTile(Canvas, Left, Top, Width, Height, 0.f, 0.f, 0.f, 0.f, FLinearColor::White, NULL, TRUE);
	}

	Canvas->AlphaModulate = Child.Opacity * CanvasAlpha;
	Child.Render_Widget(Canvas);
	Canvas->SetHitProxy(NULL);
	Child.Render_Children(Canvas);
	Child.PostRender_Widget(Canvas);
	Canvas->AlphaModulate = CanvasAlpha;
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

UBOOL UUIScreenObject::ActivateState(UUIState* State, INT PlayerIndex)
{
	return State && InactiveStates.ContainsItem(State) && State->Activate(this, PlayerIndex);
}

UBOOL UUIScreenObject::DeactivateState(UUIState* State, INT PlayerIndex)
{
	return State && InactiveStates.ContainsItem(State) && State->Deactivate(this, PlayerIndex);
}

UBOOL UUIScreenObject::ActivateStateByClass(UClass* StateClass, INT PlayerIndex, UUIState** OutState)
{
	if (StateClass)
	{
		for (INT Index = 0; Index < InactiveStates.Num(); ++Index)
		{
			UUIState* State = InactiveStates(Index);
			if (State->IsA(StateClass) && ActivateState(State, PlayerIndex))
			{
				if (OutState)
				{
					*OutState = State;
				}
				return TRUE;
			}
		}
	}
	return FALSE;
}

UBOOL UUIScreenObject::DeactivateStateByClass(UClass* StateClass, INT PlayerIndex, UUIState** OutState)
{
	if (StateClass)
	{
		for (INT Index = StateStack.Num() - 1; Index >= 0; --Index)
		{
			UUIState* State = StateStack(Index);
			if (State->IsA(StateClass) && DeactivateState(State, PlayerIndex))
			{
				if (OutState)
				{
					*OutState = State;
				}
				return TRUE;
			}
		}
	}
	return FALSE;
}

UUIState* UUIScreenObject::FindActiveState(UClass* StateClass, INT PlayerIndex) const
{
	INT StateIndex;
	return HasActiveStateOfClass(StateClass, PlayerIndex, &StateIndex) ? StateStack(StateIndex) : NULL;
}

void UUIScreenObject::NotifyStateChange(INT PlayerIndex, UUIState* NewState, UUIState* PreviousState)
{
	if (__NotifyActiveStateChanged__Delegate.IsCallable(this))
	{
		struct
		{
			UUIScreenObject* Sender;
			INT PlayerIndex;
			UUIState* NewlyActiveState;
			UUIState* PreviouslyActiveState;
		} Parms = { this, PlayerIndex, NewState, PreviousState };
		ProcessDelegate(ENGINE_NotifyActiveStateChanged, &__NotifyActiveStateChanged__Delegate, &Parms);
	}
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

void UUIScreenObject::execDeactivateStateByClass(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UClass, StateClass);
	P_GET_INT(PlayerIndex);
	P_GET_OBJECT_OPTX_REF(UUIState, StateThatWasRemoved, NULL);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = DeactivateStateByClass(StateClass, PlayerIndex, pStateThatWasRemoved);
}

void UUIScreenObject::execActivateStateByClass(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UClass, StateClass);
	P_GET_INT(PlayerIndex);
	P_GET_OBJECT_OPTX_REF(UUIState, StateThatWasAdded, NULL);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ActivateStateByClass(StateClass, PlayerIndex, pStateThatWasAdded);
}

void UUIScreenObject::execActivateState(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIState, State);
	P_GET_INT(PlayerIndex);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ActivateState(State, PlayerIndex);
}

void UUIScreenObject::execDeactivateState(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIState, State);
	P_GET_INT(PlayerIndex);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = DeactivateState(State, PlayerIndex);
}

void UUIScreenObject::execSetEnabled(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL(bEnabled);
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetEnabled(bEnabled, PlayerIndex);
}

void UUIScreenObject::execCanAcceptFocus(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = CanAcceptFocus(PlayerIndex);
}

void UUIScreenObject::execRequestSceneUpdate(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL(bDockingStackChanged);
	P_GET_UBOOL(bPositionsChanged);
	P_GET_UBOOL_OPTX(bNavLinksOutdated, FALSE);
	P_GET_UBOOL_OPTX(bWidgetStylesChanged, FALSE);
	P_FINISH;
	RequestSceneUpdate(bDockingStackChanged, bPositionsChanged, bNavLinksOutdated, bWidgetStylesChanged);
}

void UUIScreenObject::execGetActivePlayerCount(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<INT*>(Result) = UUIInteraction::GetPlayerCount();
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
void UUIScreenObject::execCreatePlayerData(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(PlayerIndex);
	P_GET_OBJECT(ULocalPlayer, AddedPlayer);
	P_FINISH;
	CreatePlayerData(PlayerIndex, AddedPlayer);
}

void UUIScreenObject::execRemovePlayerData(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(PlayerIndex);
	P_GET_OBJECT(ULocalPlayer, RemovedPlayer);
	P_FINISH;
	RemovePlayerData(PlayerIndex, RemovedPlayer);
}

void UUIScreenObject::execInitializePlayerTracking(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	InitializePlayerTracking();
}

void UUIScreenObject::execPlayUISound(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(SoundCueName);
	P_GET_INT_OPTX(PlayerIndex, 0);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = PlayUISound(SoundCueName, PlayerIndex);
}

void UUIScreenObject::execInitialize(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScene, InOwnerScene);
	P_GET_OBJECT_OPTX(UUIObject, InOwner, NULL);
	P_FINISH;
	Initialize(InOwnerScene, InOwner);
}

void UUIScreenObject::execRequestFormattingUpdate(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	RequestFormattingUpdate();
}

void UUIScreenObject::execRequestPrimitiveReview(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL(bInitializePrimitives);
	P_GET_UBOOL(bRecheckPrimitiveUsage);
	P_FINISH;
	RequestPrimitiveUpdate(bInitializePrimitives, bRecheckPrimitiveUsage);
}

void UUIScreenObject::execConditionalPropagateEnabledState(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(PlayerIndex);
	P_GET_UBOOL_OPTX(bForce, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = ConditionalPropagateEnabledState(PlayerIndex, bForce);
}

void UUIScreenObject::execIsHoldingCtrl(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(ControllerId);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsHoldingCtrl(ControllerId);
}

void UUIScreenObject::execIsHoldingAlt(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(ControllerId);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsHoldingAlt(ControllerId);
}

void UUIScreenObject::execIsHoldingShift(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(ControllerId);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsHoldingShift(ControllerId);
}

void UUIScreenObject::execCanPropagateFocusFor(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIObject, TestChild);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = CanPropagateFocusFor(TestChild);
}

void UUIScreenObject::execSetFocusToChild(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT_OPTX(UUIObject, Child, NULL);
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetFocusToChild(Child, PlayerIndex);
}

void UUIScreenObject::execNavigateFocus(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_BYTE(Direction);
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = NavigateFocus(Sender, static_cast<EUIWidgetFace>(Direction), PlayerIndex);
}

void UUIScreenObject::execIsEnabled(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_GET_UBOOL_OPTX(bCheckOwnerChain, TRUE);
	// Retail consumes this non-out parameter, but always checks the owner chain.
	(void)bCheckOwnerChain;
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsEnabled(PlayerIndex, TRUE);
}

void UUIScreenObject::execGetSupportedPlayerCount(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<INT*>(Result) = GetSupportedPlayerCount();
}

void UUIScreenObject::execGetWidgetPathName(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FString*>(Result) = GetWidgetPathName();
}

void UUIScreenObject::execFocusFirstControl(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = FocusFirstControl(Sender, PlayerIndex);
}

void UUIScreenObject::execFocusLastControl(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = FocusLastControl(Sender, PlayerIndex);
}

void UUIScreenObject::execNextControl(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = NextControl(Sender, PlayerIndex);
}

void UUIScreenObject::execPrevControl(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = PrevControl(Sender, PlayerIndex);
}

void UUIScreenObject::execSetFocus(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetFocus(Sender, PlayerIndex);
}

void UUIScreenObject::execKillFocus(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Sender);
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = KillFocus(Sender, PlayerIndex);
}

void UUIScreenObject::execIsFocused(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsFocused(PlayerIndex);
}

void UUIScreenObject::execIsActive(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsActive(PlayerIndex);
}

void UUIScreenObject::execIsPressed(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsPressed(PlayerIndex);
}

#endif

#if UE3_RETAIL_TD
namespace UE3::RetailEngine
{
UClass* StaticClassUIScreenObject() { return UUIScreenObject::StaticClass(); }
}
#endif
