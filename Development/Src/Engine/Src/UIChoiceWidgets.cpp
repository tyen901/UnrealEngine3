#include "EnginePrivate.h"
#include "UIChoiceWidgets.h"

#if UE3_RETAIL_TD
#include "UIEditBox.h"
#include "UIEvent.h"
#include "UIList.h"
#include "UIListPresenter.h"
#include "UIState.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(UUICheckbox)
IMPLEMENT_CLASS(UUIToggleButton)
IMPLEMENT_CLASS(UUIComboBox)
IMPLEMENT_CLASS(UUIComp_DrawCaption)
IMPLEMENT_CLASS(UUIEvent_CheckValueChanged)
IMPLEMENT_CLASS(UUIEvent_ComboboxValueChanged)

static_assert(sizeof(UUIComp_DrawCaption) == 0x16c);
static_assert(sizeof(UUIComboBox) == 0x470);
static_assert(offsetof(UUIComboBox, ComboEditboxClass) == 0x3e0);
static_assert(offsetof(UUIComboBox, ComboEditbox) == 0x3ec);
static_assert(offsetof(UUIComboBox, ComboList) == 0x3f4);
static_assert(offsetof(UUIComboBox, CaptionRenderComponent) == 0x3f8);
static_assert(offsetof(UUIComboBox, CaptionDataSource) == 0x400);
static_assert(offsetof(UUIComboBox, __CreateCustomComboEditbox__Delegate) == 0x444);
static_assert(sizeof(UUICheckbox) == 0x440);
static_assert(offsetof(UUICheckbox, CheckedCue) == 0x3ec);
static_assert(offsetof(UUICheckbox, ValueDataSource) == 0x3fc);
static_assert(offsetof(UUICheckbox, CheckedImageComponent) == 0x42c);
static_assert(sizeof(UUIToggleButton) == 0x460);
static_assert(offsetof(UUIToggleButton, ValueDataSource) == 0x420);
static_assert(offsetof(UUIToggleButton, CheckedStringRenderComponent) == 0x454);
static_assert(offsetof(UUIToggleButton, CheckedBackgroundImageComponent) == 0x458);
static_assert(sizeof(UUIEvent_CheckValueChanged) == 0x118);

namespace
{
template<class Widget>
TScriptInterface<IUIDataStoreSubscriber> SubscriberOf(Widget& Object)
{
	TScriptInterface<IUIDataStoreSubscriber> Interface;
	Interface.SetObject(&Object);
	Interface.SetInterface(&Object);
	return Interface;
}

template<class ComponentType>
void AddStyleComponent(UUIObject& Widget, ComponentType* Component)
{
	if (Component)
	{
		TScriptInterface<IUIStyleResolver> Resolver;
		Resolver.SetObject(Component);
		Resolver.SetInterface(Component);
		Widget.StyleSubscribers.AddUniqueItem(Resolver);
	}
}

template<class WidgetType>
void NotifyChecked(WidgetType& Widget, INT PlayerIndex)
{
	if (PlayerIndex == INDEX_NONE)
	{
		PlayerIndex = Widget.GetBestPlayerIndex();
	}
	TArray<INT> Output;
	Output.AddItem(Widget.bIsChecked ? 1 : 0);
	Widget.NotifyValueChanged(PlayerIndex);

	TArray<UUIEvent*> Events;
	Widget.ActivateEventByClass(PlayerIndex, UUIEvent_CheckValueChanged::StaticClass(),
		&Widget, FALSE, &Output, &Events);
	for (INT Index = 0; Index < Events.Num(); ++Index)
	{
		TArray<UBOOL*> Values;
		Events(Index)->GetBoolVars(Values, TEXT("Value"));
		for (INT Var = 0; Var < Values.Num(); ++Var)
		{
			*Values(Var) = Widget.bIsChecked;
		}
	}
}

template<class Widget>
UBOOL RefreshChecked(Widget& Object)
{
	FUIProviderFieldValue Value{};
	if (!Object.ValueDataSource.ResolveMarkup(SubscriberOf(Object))
		|| !Object.ValueDataSource.GetBindingValue(Value) || Value.StringValue.Len() == 0)
	{
		return FALSE;
	}

	if (Value.StringValue == TEXT("True") || Value.StringValue == TEXT("1"))
	{
		Object.SetValue(TRUE, INDEX_NONE);
		return TRUE;
	}
	if (Value.StringValue == TEXT("False") || Value.StringValue == TEXT("0"))
	{
		Object.SetValue(FALSE, INDEX_NONE);
		return TRUE;
	}

	return FALSE;
}

void AddResolvedStore(const FUIDataStoreBinding& Binding, TArray<UUIDataStore*>& OutStores)
{
	if (Binding.ResolvedDataStore)
	{
		OutStores.AddUniqueItem(Binding.ResolvedDataStore);
	}
}

template<class Widget>
void DetachBoundStores(Widget& Object)
{
	TArray<FUIDataStoreBinding*> Bindings;
	Object.GetDataStoreBindings(Bindings);
	for (INT Index = 0; Index < Bindings.Num(); ++Index)
	{
		Bindings(Index)->ClearDataBinding();
	}

	TArray<UUIDataStore*> Stores;
	Object.GetBoundDataStores(Stores);
	const TScriptInterface<IUIDataStoreSubscriber> Subscriber = SubscriberOf(Object);
	for (INT Index = 0; Index < Stores.Num(); ++Index)
	{
		Stores(Index)->eventSubscriberDetached(Subscriber);
	}
}

template<class Widget>
UBOOL SaveChecked(Widget& Object, TArray<UUIDataStore*>& OutStores)
{
	FUIProviderFieldValue Value{};
	Value.PropertyTag = Object.ValueDataSource.DataStoreField;
	Value.StringValue = Object.bIsChecked ? TEXT("True") : TEXT("False");
	Object.GetBoundDataStores(OutStores);
	return Object.ValueDataSource.SetBindingValue(Value);
}

void NotifyPress(UUIObject& Widget, FName Name, FScriptDelegate& Handler, INT PlayerIndex)
{
	if (Handler.IsCallable(&Widget))
	{
		struct { UUIScreenObject* Sender; INT PlayerIndex; } Params = {&Widget, PlayerIndex};
		Widget.ProcessDelegate(Name, &Handler, &Params);
	}
}
}

void UUICheckbox::InitializeWidgetComponents()
{
	Super::InitializeWidgetComponents();
	AddStyleComponent(*this, CheckedImageComponent);
}

void UUICheckbox::Render_Widget(FCanvas* Canvas)
{
	Super::Render_Widget(Canvas);
	if (bIsChecked && CheckedImageComponent)
	{
		CheckedImageComponent->RenderWidgetImage(*this, Canvas);
	}
}

void UUICheckbox::SetValue(UBOOL bChecked, INT PlayerIndex)
{
	if (bIsChecked != (bChecked != FALSE))
	{
		bIsChecked = bChecked != FALSE;
		NotifyChecked(*this, PlayerIndex);
	}
}

UBOOL UUICheckbox::ProcessInputKey(const FSubscribedInputEventParameters& Event)
{
	static const FName Clicked(TEXT("Clicked"));
	if (Event.InputAliasName != Clicked || Event.EventType != IE_Released)
	{
		return Super::ProcessInputKey(Event);
	}

	const INT PlayerIndex = Event.PlayerIndex;
	NotifyPress(*this, ENGINE_OnPressRelease, __OnPressRelease__Delegate, PlayerIndex);
	UClass* Pressed = UUIState_Pressed::StaticClass();
	if (HasActiveStateOfClass(Pressed, PlayerIndex, NULL))
	{
		SetValue(!bIsChecked, PlayerIndex);
		if (UUIInteraction* Controller = GetCurrentUIController())
		{
			Controller->PlayUISound(bIsChecked ? CheckedCue : UncheckedCue, PlayerIndex);
		}

		FVector2D Cursor(0.f, 0.f);
		if (!IsMouseButton(Event.InputKeyName) || !GetCursorPosition(Cursor, GetScene()) || ContainsPoint(Cursor))
		{
			struct { UUIScreenObject* Sender; INT PlayerIndex; UBOOL ReturnValue; } Params =
				{this, PlayerIndex, FALSE};
			if (__OnClicked__Delegate.IsCallable(this))
			{
				ProcessDelegate(ENGINE_OnClicked, &__OnClicked__Delegate, &Params);
			}
			if (!Params.ReturnValue)
			{
				ActivateEventByClass(PlayerIndex, UUIEvent_OnClick::StaticClass(), this, FALSE, NULL, NULL);
			}
		}

		DeactivateStateByClass(Pressed, PlayerIndex);
	}
	return TRUE;
}

void UUICheckbox::SetDataStoreBinding(const FString& MarkupText, INT BindingIndex)
{
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		SetDefaultDataStoreBinding(MarkupText, BindingIndex);
		return;
	}
	if (ValueDataSource.MarkupString != MarkupText)
	{
		Modify(FALSE);
		ValueDataSource.MarkupString = MarkupText;
	}
	RefreshSubscriberValue(BindingIndex);
}

FString UUICheckbox::GetDataStoreBinding(INT BindingIndex) const
{
	return BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX
		? GetDefaultDataStoreBinding(BindingIndex) : FString(ValueDataSource.MarkupString);
}

UBOOL UUICheckbox::RefreshSubscriberValue(INT BindingIndex)
{
	if (__OnRefreshSubscriberValue__Delegate.IsCallable(this))
	{
		struct { UUIObject* Sender; INT BindingIndex; UBOOL ReturnValue; } Params =
			{this, BindingIndex, FALSE};
		ProcessDelegate(ENGINE_OnRefreshSubscriberValue, &__OnRefreshSubscriberValue__Delegate, &Params);
		if (Params.ReturnValue)
		{
			return TRUE;
		}
	}
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		return RefreshDefaultDataStoreBinding(BindingIndex);
	}
	return RefreshChecked(*this);
}

void UUICheckbox::NotifyDataStoreValueUpdated(UUIDataStore* Source, UBOOL,
	FName PropertyTag, UUIDataProvider*, INT)
{
	if (Source == ValueDataSource.ResolvedDataStore
		&& (PropertyTag == NAME_None || PropertyTag == ValueDataSource.DataStoreField))
	{
		RefreshSubscriberValue(ValueDataSource.BindingIndex);
	}
}

void UUICheckbox::GetBoundDataStores(TArray<UUIDataStore*>& OutStores)
{
	GetDefaultBoundDataStores(OutStores);
	AddResolvedStore(ValueDataSource, OutStores);
}

void UUICheckbox::ClearBoundDataStores()
{
	DetachBoundStores(*this);
}

UBOOL UUICheckbox::SaveSubscriberValue(TArray<UUIDataStore*>& OutStores, INT)
{
	return SaveChecked(*this, OutStores);
}

void UUIToggleButton::InitializeWidgetComponents()
{
	Super::InitializeWidgetComponents();
	AddStyleComponent(*this, CheckedStringRenderComponent);
	AddStyleComponent(*this, CheckedBackgroundImageComponent);
}

void UUIToggleButton::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	if (CheckedStringRenderComponent)
	{
		CheckedStringRenderComponent->InitializeComponent(SubscriberOf(*this));
	}
	Super::Initialize(InOwnerScene, InOwner);
}

void UUIToggleButton::Render_Widget(FCanvas* Canvas)
{
	if (bIsChecked)
	{
		if (CheckedBackgroundImageComponent)
		{
			CheckedBackgroundImageComponent->RenderWidgetImage(*this, Canvas);
		}
		if (CheckedStringRenderComponent)
		{
			CheckedStringRenderComponent->RenderString(Canvas);
		}
	}
	else
	{
		Super::Render_Widget(Canvas);
	}
}

void UUIToggleButton::ResolveFacePosition(EUIWidgetFace Face)
{
	Super::ResolveFacePosition(Face);
	if (CheckedStringRenderComponent)
	{
		CheckedStringRenderComponent->ApplyFormatting(Face);
	}
}

void UUIToggleButton::SetCaption(const FString& NewText)
{
	Super::SetCaption(NewText);
	if (CheckedStringRenderComponent && CheckedStringRenderComponent->GetValue(FALSE) != NewText)
	{
		CheckedStringRenderComponent->SetValue(NewText);
	}
}

void UUIToggleButton::SetValue(UBOOL bChecked, INT PlayerIndex)
{
	if (bIsChecked != (bChecked != FALSE))
	{
		bIsChecked = bChecked != FALSE;
		NotifyChecked(*this, PlayerIndex);
	}
}

UBOOL UUIToggleButton::RefreshSubscriberValue(INT BindingIndex)
{
	const UBOOL bValueRefreshed = BindingIndex < FIRST_DEFAULT_DATABINDING_INDEX && RefreshChecked(*this);
	if (CheckedStringRenderComponent && IsInitialized())
	{
		CheckedStringRenderComponent->SetValue(CaptionDataSource.MarkupString);
		CheckedStringRenderComponent->RequestFormatting(FALSE, TRUE, FALSE, FALSE);
	}
	return bValueRefreshed || Super::RefreshSubscriberValue(BindingIndex);
}

void UUIToggleButton::GetBoundDataStores(TArray<UUIDataStore*>& OutStores)
{
	AddResolvedStore(ValueDataSource, OutStores);
	if (CheckedStringRenderComponent)
	{
		CheckedStringRenderComponent->GetResolvedDataStores(OutStores);
	}
	Super::GetBoundDataStores(OutStores);
}

void UUIToggleButton::ClearBoundDataStores()
{
	DetachBoundStores(*this);
}

UBOOL UUIToggleButton::SaveSubscriberValue(TArray<UUIDataStore*>& OutStores, INT BindingIndex)
{
	const UBOOL bCaptionSaved = Super::SaveSubscriberValue(OutStores, BindingIndex);
	const UBOOL bValueSaved = SaveChecked(*this, OutStores);
	return bCaptionSaved || bValueSaved;
}

void UUICheckbox::execSetValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL(bValue);
	P_GET_INT_OPTX(PlayerIndex, INDEX_NONE);
	P_FINISH;
	SetValue(bValue, PlayerIndex);
}

void UUICheckbox::execSaveSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutStores);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SaveSubscriberValue(OutStores, BindingIndex);
}

void UUICheckbox::execClearBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	ClearBoundDataStores();
}

void UUICheckbox::execGetBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutStores);
	P_FINISH;
	GetBoundDataStores(OutStores);
}

void UUICheckbox::execNotifyDataStoreValueUpdated(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIDataStore, Source);
	P_GET_UBOOL(bInvalidated);
	P_GET_NAME(PropertyTag);
	P_GET_OBJECT(UUIDataProvider, Provider);
	P_GET_INT(ArrayIndex);
	P_FINISH;
	NotifyDataStoreValueUpdated(Source, bInvalidated, PropertyTag, Provider, ArrayIndex);
}

void UUICheckbox::execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = RefreshSubscriberValue(BindingIndex);
}

void UUICheckbox::execGetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<FString*>(Result) = GetDataStoreBinding(BindingIndex);
}

void UUICheckbox::execSetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(Markup);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	SetDataStoreBinding(Markup, BindingIndex);
}

void UUIToggleButton::execSetCaption(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(NewText);
	P_FINISH;
	SetCaption(NewText);
}

void UUIToggleButton::execSetValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL(bValue);
	P_GET_INT_OPTX(PlayerIndex, INDEX_NONE);
	P_FINISH;
	SetValue(bValue, PlayerIndex);
}

namespace
{
template<class WidgetType>
WidgetType* CreateComboChild(UUIComboBox& Owner, FName DelegateName, FScriptDelegate& Handler)
{
	if (!Handler.IsCallable(&Owner))
	{
		return NULL;
	}
	struct { UUIComboBox* Owner; WidgetType* ReturnValue; } Params = {&Owner, NULL};
	Owner.ProcessDelegate(DelegateName, &Handler, &Params);
	return Params.ReturnValue;
}

void HideComboList(UUIComboBox& Owner)
{
	static const FName HideList(TEXT("HideList"));
	struct { INT PlayerIndex; } Params = {0};
	Owner.ProcessEvent(Owner.FindFunctionChecked(HideList), &Params);
}

INT GetCurrentComboItem(const UUIList* List)
{
	return List && List->Items.IsValidIndex(List->Index) ? List->Items(List->Index) : INDEX_NONE;
}
}

void UUIComboBox::CreateInternalControls()
{
	for (UObject* Object = this; Object; Object = Object->GetOuter())
	{
		if (Object->HasAnyFlags(RF_ClassDefaultObject))
		{
			return;
		}
	}

	// Each supplied widget retains the cooked or delegate-authored configuration.
	// Only generated controls get the stock retail placement and modes.
	const INT ChildFlags = 0x388;
	if (!ComboEditbox)
	{
		ComboEditbox = CreateComboChild<UUIEditBox>(*this, FName(TEXT("CreateCustomComboEditbox")),
			__CreateCustomComboEditbox__Delegate);
		if (!ComboEditbox)
		{
			UClass* WidgetClass = ComboEditboxClass ? ComboEditboxClass : UUIEditBox::StaticClass();
			ComboEditbox = CastChecked<UUIEditBox>(CreateWidget(this, WidgetClass, NULL, FName(TEXT("ComboEditbox"))));
			ComboEditbox->SetDockTarget(UIFACE_Top, this, UIFACE_Top);
			ComboEditbox->SetDockTarget(UIFACE_Bottom, this, UIFACE_Bottom);
			ComboEditbox->bReadOnly = TRUE;
			ComboEditbox->InitialValue.Empty();
		}
		InsertChild(ComboEditbox, 0, FALSE);
		ComboEditbox->SetPrivateBehavior(ChildFlags, TRUE, TRUE);
	}

	if (!ComboButton)
	{
		ComboButton = CreateComboChild<UUIToggleButton>(*this, FName(TEXT("CreateCustomComboButton")),
			__CreateCustomComboButton__Delegate);
		if (!ComboButton)
		{
			UClass* WidgetClass = ComboButtonClass ? ComboButtonClass : UUIToggleButton::StaticClass();
			ComboButton = CastChecked<UUIToggleButton>(CreateWidget(this, WidgetClass, NULL, FName(TEXT("ComboButton"))));
			ComboButton->SetDockTarget(UIFACE_Top, this, UIFACE_Top);
			ComboButton->SetDockTarget(UIFACE_Right, this, UIFACE_Right);
			ComboButton->SetDockTarget(UIFACE_Bottom, this, UIFACE_Bottom);
			ComboButton->Position.SetValue(UIFACE_Left, 224.f, EVALPOS_PixelOwner);
			ComboEditbox->SetDockTarget(UIFACE_Right, ComboButton, UIFACE_Left);
		}
		InsertChild(ComboButton, 1, FALSE);
		ComboButton->SetPrivateBehavior(ChildFlags, TRUE, TRUE);
	}

	if (!ComboList)
	{
		ComboList = CreateComboChild<UUIList>(*this, FName(TEXT("CreateCustomComboList")),
			__CreateCustomComboList__Delegate);
		if (!ComboList)
		{
			UClass* WidgetClass = ComboListClass ? ComboListClass : UUIList::StaticClass();
			ComboList = CastChecked<UUIList>(CreateWidget(this, WidgetClass, NULL, FName(TEXT("ComboList"))));
			static const FName SetVisibility(TEXT("SetVisibility"));
			UBOOL bVisible = FALSE;
			ComboList->ProcessEvent(ComboList->FindFunctionChecked(SetVisibility), &bVisible);
			ComboList->SetDockTarget(UIFACE_Left, ComboEditbox, UIFACE_Left);
			ComboList->SetDockTarget(UIFACE_Top, this, UIFACE_Bottom);
			ComboList->SetDockTarget(UIFACE_Right,
				bDockListToButton ? static_cast<UUIScreenObject*>(ComboButton) : this,
				bDockListToButton ? UIFACE_Left : UIFACE_Right);
			ComboList->Position.SetValue(UIFACE_Bottom, 128.f, EVALPOS_PixelOwner);
			ComboList->RowCount = 8;
			ComboList->ReapplyFormatting();
			if (ComboList->CellDataComponent && ComboList->CellDataComponent->bDisplayColumnHeaders)
			{
				ComboList->CellDataComponent->bDisplayColumnHeaders = FALSE;
				ComboList->CellDataComponent->ReapplyFormatting();
			}
			ComboList->ColumnCount = 1;
			ComboList->ReapplyFormatting();
			ComboList->CellLinkType = LINKED_None;
			ComboList->RowAutoSizeMode = CELLAUTOSIZE_AdjustList;
			ComboList->bSingleClickSubmission = TRUE;
		}
		InsertChild(ComboList, 2, FALSE);
		ComboList->SetPrivateBehavior(ChildFlags, TRUE, TRUE);
	}
}

void UUIComboBox::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	CreateInternalControls();
	if (CaptionRenderComponent)
	{
		CaptionRenderComponent->InitializeComponent(SubscriberOf(*this));
	}
	Super::Initialize(InOwnerScene, InOwner);
}

void UUIComboBox::InitializeWidgetComponents()
{
	AddStyleComponent(*this, CaptionRenderComponent);
	AddStyleComponent(*this, BackgroundRenderComponent);
}

void UUIComboBox::Render_Widget(FCanvas* Canvas)
{
	if (BackgroundRenderComponent)
	{
		BackgroundRenderComponent->RenderWidgetImage(*this, Canvas);
	}
	if (CaptionRenderComponent)
	{
		CaptionRenderComponent->RenderString(Canvas);
	}
}

void UUIComboBox::ResolveFacePosition(EUIWidgetFace Face)
{
	Super::ResolveFacePosition(Face);
	if (CaptionRenderComponent)
	{
		CaptionRenderComponent->ApplyFormatting(Face);
	}

	if (ComboButton && IsPositionCurrent(UIFACE_Left) && IsPositionCurrent(UIFACE_Top)
		&& IsPositionCurrent(UIFACE_Right) && IsPositionCurrent(UIFACE_Bottom))
	{
		const FLOAT Height = RenderBounds[UIFACE_Bottom] - RenderBounds[UIFACE_Top];
		ComboButton->SetPositionFromScale(UIFACE_Left, RenderBounds[UIFACE_Right] - Height,
			EVALPOS_PixelViewport);
		if (!ComboButton->IsPositionCurrent(UIFACE_Left))
		{
			ComboButton->ResolveFacePosition(UIFACE_Left);
		}
	}
}

void UUIComboBox::RebuildKeyboardNavigation()
{
	Super::RebuildKeyboardNavigation();
	for (INT Index = 0; Index < FocusPropagation.Num(); ++Index)
	{
		if (ComboEditbox)
		{
			FocusPropagation(Index).FirstFocusTarget = ComboEditbox;
			FocusPropagation(Index).LastFocusTarget = ComboButton;
			if (ComboEditbox->FocusPropagation.IsValidIndex(Index))
			{
				ComboEditbox->FocusPropagation(Index).PrevFocusTarget = NULL;
				ComboEditbox->FocusPropagation(Index).NextFocusTarget = ComboButton;
			}
		}
		if (ComboButton && ComboButton->FocusPropagation.IsValidIndex(Index))
		{
			ComboButton->FocusPropagation(Index).PrevFocusTarget = ComboEditbox;
			ComboButton->FocusPropagation(Index).NextFocusTarget = ComboList;
		}
		if (ComboList && ComboList->FocusPropagation.IsValidIndex(Index))
		{
			ComboList->FocusPropagation(Index).PrevFocusTarget = ComboButton;
			ComboList->FocusPropagation(Index).NextFocusTarget = NULL;
		}
	}
}

UBOOL UUIComboBox::GainFocus(UUIObject* Child, INT PlayerIndex)
{
	if (!bHidden && FocusControls.IsValidIndex(PlayerIndex)
		&& ((Child && Child == GetParent()) || (!Child && CanAcceptFocus(PlayerIndex))))
	{
		FocusControls(PlayerIndex).LastFocusedControl = ComboEditbox;
	}
	return Super::GainFocus(Child, PlayerIndex);
}

UBOOL UUIComboBox::KillFocus(UUIScreenObject* Sender, INT PlayerIndex)
{
	const UBOOL bResult = Super::KillFocus(Sender, PlayerIndex);
	if (Sender && Sender == ComboList)
	{
		HideComboList(*this);
	}
	return bResult;
}

UBOOL UUIComboBox::ProcessInputKey(const FSubscribedInputEventParameters& Event)
{
	static const FName Clicked(TEXT("Clicked"));
	if (Event.InputAliasName != Clicked)
	{
		return Super::ProcessInputKey(Event);
	}

	const INT PlayerIndex = Event.PlayerIndex;
	UClass* Pressed = UUIState_Pressed::StaticClass();
	switch (Event.EventType)
	{
	case IE_Pressed:
	case IE_DoubleClick:
		NotifyPress(*this, ENGINE_OnPressed, __OnPressed__Delegate, PlayerIndex);
		if (Event.EventType == IE_DoubleClick)
		{
			NotifyPress(*this, ENGINE_OnDoubleClick, __OnDoubleClick__Delegate, PlayerIndex);
		}
		ActivateStateByClass(Pressed, PlayerIndex);
		if (Event.EventType == IE_DoubleClick)
		{
			ActivateEventByClass(PlayerIndex, UUIEvent_OnDoubleClick::StaticClass(), this, FALSE, NULL, NULL);
		}
		return TRUE;

	case IE_Repeat:
		NotifyPress(*this, ENGINE_OnPressRepeat, __OnPressRepeat__Delegate, PlayerIndex);
		return TRUE;

	case IE_Released:
	{
		NotifyPress(*this, ENGINE_OnPressRelease, __OnPressRelease__Delegate, PlayerIndex);
		if (HasActiveStateOfClass(Pressed, PlayerIndex, NULL))
		{
			FVector2D Cursor(0.f, 0.f);
			if (!IsMouseButton(Event.InputKeyName) || !GetCursorPosition(Cursor, GetScene()) || ContainsPoint(Cursor))
			{
				struct { UUIScreenObject* Sender; INT PlayerIndex; UBOOL ReturnValue; } Params =
					{this, PlayerIndex, FALSE};
				if (__OnClicked__Delegate.IsCallable(this))
				{
					ProcessDelegate(ENGINE_OnClicked, &__OnClicked__Delegate, &Params);
				}
				if (!Params.ReturnValue)
				{
					ActivateEventByClass(PlayerIndex, UUIEvent_OnClick::StaticClass(), this, FALSE, NULL, NULL);
				}
			}
			DeactivateStateByClass(Pressed, PlayerIndex);
		}
		return TRUE;
	}
	default:
		return Super::ProcessInputKey(Event);
	}
}

void UUIComboBox::NotifyValueChanged(INT PlayerIndex, INT NotifyFlags)
{
	if (PlayerIndex == INDEX_NONE)
	{
		PlayerIndex = GetBestPlayerIndex();
	}
	Super::NotifyValueChanged(PlayerIndex, NotifyFlags);
	if (!GIsGame)
	{
		return;
	}

	TArray<INT> Outputs;
	if (NotifyFlags & 1)
	{
		Outputs.AddItem(0);
	}
	else if (NotifyFlags & 2)
	{
		Outputs.AddItem(1);
	}

	const FString Text = ComboEditbox && ComboEditbox->StringRenderComponent
		? ComboEditbox->GetValue(TRUE) : FString();
	const INT CurrentItem = GetCurrentComboItem(ComboList);
	const INT ListIndex = ComboList ? ComboList->Index : INDEX_NONE;
	TArray<UUIEvent*> Events;
	ActivateEventByClass(PlayerIndex, UUIEvent_ComboboxValueChanged::StaticClass(),
		this, FALSE, &Outputs, &Events);

	for (INT Index = 0; Index < Events.Num(); ++Index)
	{
		TArray<FString*> TextVars;
		Events(Index)->GetStringVars(TextVars, TEXT("Text Value"));
		for (INT Var = 0; Var < TextVars.Num(); ++Var)
		{
			*TextVars(Var) = Text;
		}

		TArray<INT*> IntVars;
		Events(Index)->GetIntVars(IntVars, TEXT("Current Item"));
		for (INT Var = 0; Var < IntVars.Num(); ++Var)
		{
			*IntVars(Var) = CurrentItem;
		}
		IntVars.Empty();
		Events(Index)->GetIntVars(IntVars, TEXT("Current List Index"));
		for (INT Var = 0; Var < IntVars.Num(); ++Var)
		{
			*IntVars(Var) = ListIndex;
		}
	}
}

void UUIComboBox::SetDataStoreBinding(const FString& MarkupText, INT BindingIndex)
{
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		SetDefaultDataStoreBinding(MarkupText, BindingIndex);
	}
	else if (BindingIndex == INDEX_NONE || BindingIndex == CaptionDataSource.BindingIndex)
	{
		if (CaptionDataSource.MarkupString != MarkupText)
		{
			Modify(FALSE);
			CaptionDataSource.MarkupString = MarkupText;
		}
		RefreshSubscriberValue(BindingIndex);
	}
}

FString UUIComboBox::GetDataStoreBinding(INT BindingIndex) const
{
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		return GetDefaultDataStoreBinding(BindingIndex);
	}
	return BindingIndex == INDEX_NONE || BindingIndex == CaptionDataSource.BindingIndex
		? FString(CaptionDataSource.MarkupString) : FString();
}

UBOOL UUIComboBox::RefreshSubscriberValue(INT BindingIndex)
{
	if (__OnRefreshSubscriberValue__Delegate.IsCallable(this))
	{
		struct { UUIObject* Sender; INT BindingIndex; UBOOL ReturnValue; } Params =
			{this, BindingIndex, FALSE};
		ProcessDelegate(ENGINE_OnRefreshSubscriberValue, &__OnRefreshSubscriberValue__Delegate, &Params);
		if (Params.ReturnValue)
		{
			return TRUE;
		}
	}
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		return RefreshDefaultDataStoreBinding(BindingIndex);
	}
	if ((BindingIndex == INDEX_NONE || BindingIndex == CaptionDataSource.BindingIndex)
		&& CaptionRenderComponent && IsInitialized())
	{
		CaptionRenderComponent->SetValue(CaptionDataSource.MarkupString);
		CaptionRenderComponent->RequestFormatting(FALSE, TRUE, FALSE, FALSE);
		return TRUE;
	}
	return FALSE;
}

void UUIComboBox::NotifyDataStoreValueUpdated(UUIDataStore* Source, UBOOL,
	FName PropertyTag, UUIDataProvider*, INT)
{
	if (Source == CaptionDataSource.ResolvedDataStore
		&& (PropertyTag == NAME_None || PropertyTag == CaptionDataSource.DataStoreField))
	{
		RefreshSubscriberValue(CaptionDataSource.BindingIndex);
	}
}

void UUIComboBox::GetBoundDataStores(TArray<UUIDataStore*>& OutStores)
{
	GetDefaultBoundDataStores(OutStores);
	if (CaptionRenderComponent)
	{
		CaptionRenderComponent->GetResolvedDataStores(OutStores);
	}
	AddResolvedStore(CaptionDataSource, OutStores);
}

void UUIComboBox::ClearBoundDataStores()
{
	DetachBoundStores(*this);
}

UBOOL UUIComboBox::SaveSubscriberValue(TArray<UUIDataStore*>&, INT)
{
	// This owner only renders a caption binding. Its children own entered text and selection.
	return TRUE;
}

void UUIComboBox::execSaveSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutStores);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SaveSubscriberValue(OutStores, BindingIndex);
}

void UUIComboBox::execClearBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	ClearBoundDataStores();
}

void UUIComboBox::execGetBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutStores);
	P_FINISH;
	GetBoundDataStores(OutStores);
}

void UUIComboBox::execNotifyDataStoreValueUpdated(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIDataStore, Source);
	P_GET_UBOOL(bInvalidated);
	P_GET_NAME(PropertyTag);
	P_GET_OBJECT(UUIDataProvider, Provider);
	P_GET_INT(ArrayIndex);
	P_FINISH;
	NotifyDataStoreValueUpdated(Source, bInvalidated, PropertyTag, Provider, ArrayIndex);
}

void UUIComboBox::execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = RefreshSubscriberValue(BindingIndex);
}

void UUIComboBox::execGetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<FString*>(Result) = GetDataStoreBinding(BindingIndex);
}

void UUIComboBox::execSetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(Markup);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	SetDataStoreBinding(Markup, BindingIndex);
}

namespace
{
const Native* FindCheckboxNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Table[] =
	{
		{ TEXT("intUUICheckboxexecSetValue"), static_cast<Native>(&UUICheckbox::execSetValue) },
		{ TEXT("intUUICheckboxexecSaveSubscriberValue"), static_cast<Native>(&UUICheckbox::execSaveSubscriberValue) },
		{ TEXT("intUUICheckboxexecClearBoundDataStores"), static_cast<Native>(&UUICheckbox::execClearBoundDataStores) },
		{ TEXT("intUUICheckboxexecGetBoundDataStores"), static_cast<Native>(&UUICheckbox::execGetBoundDataStores) },
		{ TEXT("intUUICheckboxexecNotifyDataStoreValueUpdated"), static_cast<Native>(&UUICheckbox::execNotifyDataStoreValueUpdated) },
		{ TEXT("intUUICheckboxexecRefreshSubscriberValue"), static_cast<Native>(&UUICheckbox::execRefreshSubscriberValue) },
		{ TEXT("intUUICheckboxexecGetDataStoreBinding"), static_cast<Native>(&UUICheckbox::execGetDataStoreBinding) },
		{ TEXT("intUUICheckboxexecSetDataStoreBinding"), static_cast<Native>(&UUICheckbox::execSetDataStoreBinding) },
		{ NULL, NULL }
	};
	for (const auto& Entry : Table)
	{
		if (Entry.Name && appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}

const Native* FindComboBoxNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Table[] =
	{
		{ TEXT("intUUIComboBoxexecSaveSubscriberValue"), static_cast<Native>(&UUIComboBox::execSaveSubscriberValue) },
		{ TEXT("intUUIComboBoxexecClearBoundDataStores"), static_cast<Native>(&UUIComboBox::execClearBoundDataStores) },
		{ TEXT("intUUIComboBoxexecGetBoundDataStores"), static_cast<Native>(&UUIComboBox::execGetBoundDataStores) },
		{ TEXT("intUUIComboBoxexecNotifyDataStoreValueUpdated"), static_cast<Native>(&UUIComboBox::execNotifyDataStoreValueUpdated) },
		{ TEXT("intUUIComboBoxexecRefreshSubscriberValue"), static_cast<Native>(&UUIComboBox::execRefreshSubscriberValue) },
		{ TEXT("intUUIComboBoxexecGetDataStoreBinding"), static_cast<Native>(&UUIComboBox::execGetDataStoreBinding) },
		{ TEXT("intUUIComboBoxexecSetDataStoreBinding"), static_cast<Native>(&UUIComboBox::execSetDataStoreBinding) },
		{ NULL, NULL }
	};
	for (const auto& Entry : Table)
	{
		if (Entry.Name && appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}

const Native* FindToggleButtonNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Table[] =
	{
		{ TEXT("intUUIToggleButtonexecSetValue"), static_cast<Native>(&UUIToggleButton::execSetValue) },
		{ TEXT("intUUIToggleButtonexecSetCaption"), static_cast<Native>(&UUIToggleButton::execSetCaption) },
		{ NULL, NULL }
	};
	for (const auto& Entry : Table)
	{
		if (Entry.Name && appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailUICheckboxRegistrant(INT& Lookup)
{
	UUICheckbox::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindCheckboxNative);
}

void InitializeRetailUIComboBoxRegistrant(INT& Lookup)
{
	UUIComboBox::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindComboBoxNative);
}

void InitializeRetailUIToggleButtonRegistrant(INT& Lookup)
{
	UUIToggleButton::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindToggleButtonNative);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIComp_DrawCaption()
{
	return UUIComp_DrawCaption::StaticClass();
}

UClass* StaticClassUIEvent_ComboboxValueChanged()
{
	return UUIEvent_ComboboxValueChanged::StaticClass();
}

UClass* StaticClassUIEvent_CheckValueChanged()
{
	return UUIEvent_CheckValueChanged::StaticClass();
}
}
#endif
