#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"
#include "UIOptionList.h"

#if UE3_RETAIL_TD
#include "UIEvent.h"
#include "UIScene.h"
#include "UITexture.h"
#include "UIState.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(UUIOptionListButton)
IMPLEMENT_CLASS(UUIOptionListBase)
IMPLEMENT_CLASS(UUIOptionList)
IMPLEMENT_CLASS(UUINumericOptionList)

#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(UUIOptionListButton) == 0x3f0);
static_assert(sizeof(UUIOptionListBase) == 0x4a0);
static_assert(offsetof(UUIOptionListBase, DecrementStyle) == 0x3e0);
static_assert(offsetof(UUIOptionListBase, IncrementStyle) == 0x400);
static_assert(offsetof(UUIOptionListBase, DecrementButton) == 0x420);
static_assert(offsetof(UUIOptionListBase, IncrementButton) == 0x424);
static_assert(offsetof(UUIOptionListBase, ButtonSpacing) == 0x42c);
static_assert(offsetof(UUIOptionListBase, BackgroundImageComponent) == 0x434);
static_assert(offsetof(UUIOptionListBase, StringRenderComponent) == 0x438);
static_assert(offsetof(UUIOptionListBase, DataSource) == 0x450);
static_assert(sizeof(UUIOptionList) == 0x4b0);
static_assert(offsetof(UUIOptionList, CurrentIndex) == 0x498);
static_assert(offsetof(UUIOptionList, DataProvider) == 0x49c);
static_assert(sizeof(UUINumericOptionList) == 0x4b0);
static_assert(offsetof(UUINumericOptionList, RangeValue) == 0x498);
#endif

namespace
{
constexpr DOUBLE ValueTolerance = 0.0001;

template<class T>
void RegisterComponentStyle(UUIObject& Widget, T* Component)
{
	if (Component)
	{
		TScriptInterface<IUIStyleResolver> Style(Component);
		Widget.StyleSubscribers.AddUniqueItem(Style);
	}
}

FString FormatRangeValue(const FUIRangeData& Range)
{
	const FLOAT Value = Range.GetCurrentValue();
	return Range.bIntRange ? FString::Printf(TEXT("%i"), static_cast<INT>(Value)) : FString::Printf(TEXT("%.2f"), Value);
}

void PublishText(UUIEvent* Event, const FString& Text)
{
	TArray<FString*> Variables;
	Event->GetStringVars(Variables, TEXT("Text Value"));
	for (INT Index = 0; Index < Variables.Num(); ++Index)
	{
		*Variables(Index) = Text;
	}
}
}

void UUIOptionListButton::UpdateButtonState(INT PlayerIndex)
{
	if (UUIOptionListBase* List = Cast<UUIOptionListBase>(GetOuter()))
	{
		const UBOOL bAvailable = List->DecrementButton == this ? List->HasPrevValue() : List->HasNextValue();
		TArray<INT> Players;
		GetSupportedPlayerIndexes(Players);
		for (INT Index = 0; Index < Players.Num(); ++Index)
		{
			const INT Player = Players(Index);
			if (PlayerIndex == INDEX_NONE || PlayerIndex == Player)
			{
				SetEnabled(bAvailable, Player);
				if (List->IsFocused(Player))
				{
					if (bAvailable)
					{
						ActivateStateByClass(UUIState_Focused::StaticClass(), Player);
					}
					else
					{
						DeactivateStateByClass(UUIState_Focused::StaticClass(), Player);
					}
				}
			}
		}
	}
}

void UUIOptionListBase::InitializeWidgetComponents()
{
	RegisterComponentStyle(*this, BackgroundImageComponent);
	RegisterComponentStyle(*this, StringRenderComponent);
}

void UUIOptionListBase::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	auto InitializeButton = [this](UUIOptionListButton*& Button, FScriptDelegate& Factory,
		FName DelegateName, FName Tag, const FUIStyleReference& Style)
	{
		if (!Button && Factory.IsCallable(this))
		{
			struct { UUIObject* ButtonOwner; UUIOptionListButton* ReturnValue; } Params = { this, NULL };
			ProcessDelegate(DelegateName, &Factory, &Params);
			Button = Params.ReturnValue;
		}
		if (!Button && OptionListButtonClass)
		{
			Button = Cast<UUIOptionListButton>(CreateWidget(this, OptionListButtonClass, NULL, Tag));
		}
		if (Button)
		{
			Button->WidgetTag = Tag;
			if (Button->BackgroundImageComponent)
			{
				Button->BackgroundImageComponent->ImageStyle = Style;
			}
			if (!Children.ContainsItem(Button))
			{
				InsertChild(Button);
			}
		}
	};
	InitializeButton(DecrementButton, __CreateCustomDecrementButton__Delegate, FName(TEXT("CreateCustomDecrementButton")), FName(TEXT("DecrementButton")), IncrementStyle);
	InitializeButton(IncrementButton, __CreateCustomIncrementButton__Delegate, FName(TEXT("CreateCustomIncrementButton")), FName(TEXT("IncrementButton")), DecrementStyle);

	if (StringRenderComponent)
	{
		StringRenderComponent->InitializeComponent(TScriptInterface<IUIDataStoreSubscriber>(this));
	}
	Super::Initialize(InOwnerScene, InOwner);
	UpdateButtonStates(INDEX_NONE);
}

void UUIOptionListBase::ResolveFacePosition(EUIWidgetFace Face)
{
	Super::ResolveFacePosition(Face);
	if (StringRenderComponent)
	{
		StringRenderComponent->ApplyFormatting(Face);
	}
}

void UUIOptionListBase::Render_Widget(FCanvas* Canvas)
{
	if (BackgroundImageComponent)
	{
		const FLOAT Left = IncrementButton ? IncrementButton->RenderBounds[UIFACE_Right] : RenderBounds[UIFACE_Left];
		const FLOAT Right = DecrementButton ? DecrementButton->RenderBounds[UIFACE_Left] : RenderBounds[UIFACE_Right];
		FRenderParameters Parameters{};
		Parameters.DrawX = Left;
		Parameters.DrawY = RenderBounds[UIFACE_Top];
		Parameters.DrawXL = Right - Left;
		Parameters.DrawYL = RenderBounds[UIFACE_Bottom] - Parameters.DrawY;
		Parameters.Scaling = FVector2D(1.f, 1.f);
		Parameters.TextAlignment[0] = Parameters.TextAlignment[1] = UIALIGN_Default;
		Parameters.ViewportHeight = GetViewportHeight();
		BackgroundImageComponent->RenderComponent(Canvas, Parameters);
	}
	if (StringRenderComponent)
	{
		StringRenderComponent->RenderString(Canvas);
	}
}

UBOOL UUIOptionListBase::SetEnabled(UBOOL bEnabled, INT PlayerIndex)
{
	const UBOOL bChanged = Super::SetEnabled(bEnabled, PlayerIndex);
	UpdateButtonStates(PlayerIndex);
	return bChanged;
}

UBOOL UUIOptionListBase::ProcessInputKey(const FSubscribedInputEventParameters& Event)
{
	static const FName MoveLeft(TEXT("MoveCursorLeft"));
	static const FName MoveRight(TEXT("MoveCursorRight"));
	if (Event.InputAliasName == MoveLeft || Event.InputAliasName == MoveRight)
	{
		if (Event.EventType == IE_Pressed || Event.EventType == IE_Repeat)
		{
			if (Event.InputAliasName == MoveLeft)
			{
				OnMoveSelectionLeft(Event.PlayerIndex);
			}
			else
			{
				OnMoveSelectionRight(Event.PlayerIndex);
			}
		}
		return TRUE;
	}
	return Super::ProcessInputKey(Event);
}

void UUIOptionListBase::NotifyValueChanged(INT PlayerIndex, INT NotifyFlags)
{
	Super::NotifyValueChanged(PlayerIndex, NotifyFlags);
	if (IsInitialized())
	{
		RefreshOptionText();
		UpdateButtonStates(INDEX_NONE);
	}
}

void UUIOptionListBase::UpdateButtonStates(INT PlayerIndex)
{
	if (DecrementButton)
	{
		DecrementButton->UpdateButtonState(PlayerIndex);
	}
	if (IncrementButton)
	{
		IncrementButton->UpdateButtonState(PlayerIndex);
	}
}

void UUIOptionListBase::SetDataStoreBinding(const FString& MarkupText, INT BindingIndex)
{
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		SetDefaultDataStoreBinding(MarkupText, BindingIndex);
	}
	else if (DataSource.MarkupString != MarkupText)
	{
		Modify(FALSE);
		DataSource.MarkupString = MarkupText;
		RefreshSubscriberValue(BindingIndex);
	}
}

FString UUIOptionListBase::GetDataStoreBinding(INT BindingIndex) const
{
	return BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX
		? GetDefaultDataStoreBinding(BindingIndex) : FString(DataSource.MarkupString);
}

UBOOL UUIOptionListBase::RefreshSubscriberValue(INT BindingIndex)
{
	if (__OnRefreshSubscriberValue__Delegate.IsCallable(this))
	{
		struct { UUIObject* Sender; INT BindingIndex; UBOOL ReturnValue; } Params = { this, BindingIndex, FALSE };
		ProcessDelegate(ENGINE_OnRefreshSubscriberValue, &__OnRefreshSubscriberValue__Delegate, &Params);
		if (Params.ReturnValue)
		{
			return TRUE;
		}
	}
	return BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX
		? RefreshDefaultDataStoreBinding(BindingIndex)
		: DataSource.ResolveMarkup(TScriptInterface<IUIDataStoreSubscriber>(this));
}

void UUIOptionListBase::NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL, FName PropertyTag, UUIDataProvider*, INT)
{
	if (DataSource.ResolvedDataStore == SourceDataStore && (PropertyTag == NAME_None || DataSource.DataStoreField == PropertyTag))
	{
		RefreshSubscriberValue(DataSource.BindingIndex);
	}
}

void UUIOptionListBase::GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores)
{
	GetDefaultBoundDataStores(OutBoundDataStores);
	if (DataSource.ResolvedDataStore)
	{
		OutBoundDataStores.AddUniqueItem(DataSource.ResolvedDataStore);
	}
	if (StringRenderComponent)
	{
		StringRenderComponent->GetResolvedDataStores(OutBoundDataStores);
	}
}

void UUIOptionListBase::ClearBoundDataStores()
{
	TArray<UUIDataStore*> Stores;
	GetBoundDataStores(Stores);

	TArray<FUIDataStoreBinding*> Bindings;
	GetDataStoreBindings(Bindings);
	for (INT Index = 0; Index < Bindings.Num(); ++Index)
	{
		Bindings(Index)->ClearDataBinding();
	}
	const TScriptInterface<IUIDataStoreSubscriber> Subscriber(this);
	for (INT Index = 0; Index < Stores.Num(); ++Index)
	{
		Stores(Index)->eventSubscriberDetached(Subscriber);
	}
}

UBOOL UUIOptionListBase::SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT)
{
	GetBoundDataStores(OutBoundDataStores);
	return FALSE;
}

UBOOL UUIOptionListBase::HasPrevValue() const { return FALSE; }
UBOOL UUIOptionListBase::HasNextValue() const { return FALSE; }
void UUIOptionListBase::OnMoveSelectionLeft(INT) {}
void UUIOptionListBase::OnMoveSelectionRight(INT) {}
void UUIOptionListBase::RefreshOptionText() {}

INT UUIOptionList::GetOptionCount() const
{
	return DataProvider.GetInterface() ? DataProvider->GetElementCount(DataSource.DataStoreField) : 0;
}

UBOOL UUIOptionList::GetListValue(INT ListIndex, FString& OutValue) const
{
	if (!DataProvider.GetInterface())
	{
		return FALSE;
	}
	const TScriptInterface<IUIListElementCellProvider> Cell =
		DataProvider->GetElementCellValueProvider(DataSource.DataStoreField, ListIndex);
	FUIProviderFieldValue Value{};
	if (Cell.GetInterface() && Cell->GetCellFieldValue(DataSource.DataStoreField, DataSource.DataStoreField, ListIndex, Value))
	{
		OutValue = Value.StringValue;
		return TRUE;
	}
	return FALSE;
}

UBOOL UUIOptionList::HasPrevValue() const
{
	return bWrapOptions ? GetOptionCount() > 1 : CurrentIndex > 0;
}

UBOOL UUIOptionList::HasNextValue() const
{
	const INT Count = GetOptionCount();
	return bWrapOptions ? Count > 1 : CurrentIndex + 1 < Count;
}

INT UUIOptionList::GetCurrentIndex() const { return CurrentIndex; }

void UUIOptionList::SetCurrentIndex(INT NewIndex)
{
	if (NewIndex == CurrentIndex || NewIndex < 0 || NewIndex >= GetOptionCount())
	{
		return;
	}
	CurrentIndex = NewIndex;
	TArray<INT> Players;
	GetSupportedPlayerIndexes(Players);
	for (INT Index = 0; Index < Players.Num(); ++Index)
	{
		NotifyValueChanged(Players(Index));
	}
}

void UUIOptionList::SetPrevValue()
{
	const INT Count = GetOptionCount();
	if (Count > 0)
	{
		SetCurrentIndex(bWrapOptions && CurrentIndex <= 0 ? Count - 1 : CurrentIndex - 1);
	}
}
void UUIOptionList::SetNextValue()
{
	const INT Count = GetOptionCount();
	if (Count > 0)
	{
		SetCurrentIndex(bWrapOptions && CurrentIndex + 1 >= Count ? 0 : CurrentIndex + 1);
	}
}

void UUIOptionList::OnMoveSelectionLeft(INT PlayerIndex)
{
	if (HasPrevValue())
	{
		SetPrevValue();
		PlayUISound(DecrementCue, PlayerIndex);
		NotifyValueChanged(PlayerIndex);
	}
}

void UUIOptionList::OnMoveSelectionRight(INT PlayerIndex)
{
	if (HasNextValue())
	{
		SetNextValue();
		PlayUISound(IncrementCue, PlayerIndex);
		NotifyValueChanged(PlayerIndex);
	}
}

void UUIOptionList::RefreshOptionText()
{
	if (StringRenderComponent)
	{
		FString Text;
		GetListValue(CurrentIndex, Text);
		if (StringRenderComponent->GetValue(TRUE) != Text)
		{
			StringRenderComponent->SetValue(Text);
		}
	}
}

void UUIOptionList::NotifyValueChanged(INT PlayerIndex, INT NotifyFlags)
{
	if (PlayerIndex == INDEX_NONE)
	{
		PlayerIndex = GetBestPlayerIndex();
	}
	Super::NotifyValueChanged(PlayerIndex, NotifyFlags);
	if (!IsInitialized())
	{
		return;
	}

	FString Text;
	GetListValue(CurrentIndex, Text);
	TArray<UUIEvent*> Events;
	ActivateEventByClass(PlayerIndex, UUIEvent_OptionListValueChanged::StaticClass(), this, FALSE, NULL, &Events);
	for (INT Index = 0; Index < Events.Num(); ++Index)
	{
		PublishText(Events(Index), Text);
		TArray<INT*> ItemVars, IndexVars;
		Events(Index)->GetIntVars(ItemVars, TEXT("Current Item"));
		Events(Index)->GetIntVars(IndexVars, TEXT("Current List Index"));
		for (INT Item = 0; Item < ItemVars.Num(); ++Item) { *ItemVars(Item) = CurrentIndex; }
		for (INT Item = 0; Item < IndexVars.Num(); ++Item) { *IndexVars(Item) = CurrentIndex; }
	}
}

UBOOL UUIOptionList::RefreshSubscriberValue(INT BindingIndex)
{
	if (!Super::RefreshSubscriberValue(BindingIndex))
	{
		return FALSE;
	}
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		return TRUE;
	}
	DataProvider = DataSource.ResolvedDataStore
		? DataSource.ResolvedDataStore->ResolveListElementProvider(DataSource.DataStoreField.ToString())
		: TScriptInterface<IUIListElementProvider>();
	FUIProviderFieldValue Value{};
	if (DataSource.GetBindingValue(Value))
	{
		if (Value.ArrayValue.Num())
		{
			SetCurrentIndex(Value.ArrayValue(0));
		}
		else if (!Value.StringValue.IsEmpty())
		{
			const INT Count = GetOptionCount();
			for (INT Index = 0; Index < Count; ++Index)
			{
				FString Text;
				if (GetListValue(Index, Text) && Text == Value.StringValue)
				{
					SetCurrentIndex(Index);
					break;
				}
			}
		}
	}
	RefreshOptionText();
	UpdateButtonStates(INDEX_NONE);
	return DataProvider.GetInterface() != NULL;
}

UBOOL UUIOptionList::SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT)
{
	GetBoundDataStores(OutBoundDataStores);
	FUIProviderFieldValue Value{};
	Value.PropertyTag = DataSource.DataStoreField;
	Value.PropertyType = DataSource.RequiredFieldType;
	if (!GetListValue(CurrentIndex, Value.StringValue))
	{
		return FALSE;
	}
	Value.ArrayValue.AddItem(CurrentIndex);
	return DataSource.SetBindingValue(Value);
}

FLOAT UUINumericOptionList::GetValue(UBOOL bPercentageValue) const
{
	const FLOAT Value = RangeValue.GetCurrentValue();
	return bPercentageValue && RangeValue.MaxValue > RangeValue.MinValue
		? (Value - RangeValue.MinValue) / (RangeValue.MaxValue - RangeValue.MinValue)
		: Value;
}

UBOOL UUINumericOptionList::SetValue(FLOAT NewValue, UBOOL bPercentageValue)
{
	const FLOAT Previous = RangeValue.GetCurrentValue();
	if (bPercentageValue == TRUE)
	{
		NewValue = RangeValue.MinValue + (RangeValue.MaxValue - RangeValue.MinValue) * Clamp(NewValue, 0.f, 1.f);
	}
	RangeValue.SetCurrentValue(NewValue, TRUE);
	return Abs(static_cast<DOUBLE>(Previous) - RangeValue.GetCurrentValue()) > ValueTolerance;
}

UBOOL UUINumericOptionList::HasPrevValue() const
{
	return RangeValue.MaxValue - RangeValue.MinValue > RangeValue.GetNudgeValue()
		&& (bWrapOptions || RangeValue.GetCurrentValue() - RangeValue.GetNudgeValue() >= RangeValue.MinValue);
}
UBOOL UUINumericOptionList::HasNextValue() const
{
	return RangeValue.MaxValue - RangeValue.MinValue > RangeValue.GetNudgeValue()
		&& (bWrapOptions || RangeValue.GetCurrentValue() + RangeValue.GetNudgeValue() <= RangeValue.MaxValue);
}
void UUINumericOptionList::OnMoveSelectionLeft(INT PlayerIndex)
{
	if (HasPrevValue())
	{
		const FLOAT Value = RangeValue.GetCurrentValue() - RangeValue.GetNudgeValue();
		if (SetValue(bWrapOptions && Value < RangeValue.MinValue ? RangeValue.MaxValue : Value, FALSE))
		{
			PlayUISound(DecrementCue, PlayerIndex);
			NotifyValueChanged(PlayerIndex);
		}
	}
}
void UUINumericOptionList::OnMoveSelectionRight(INT PlayerIndex)
{
	if (HasNextValue())
	{
		const FLOAT Value = RangeValue.GetCurrentValue() + RangeValue.GetNudgeValue();
		if (SetValue(bWrapOptions && Value > RangeValue.MaxValue ? RangeValue.MinValue : Value, FALSE))
		{
			PlayUISound(IncrementCue, PlayerIndex);
			NotifyValueChanged(PlayerIndex);
		}
	}
}

void UUINumericOptionList::RefreshOptionText()
{
	if (StringRenderComponent)
	{
		const FString Text = FormatRangeValue(RangeValue);
		if (StringRenderComponent->GetValue(TRUE) != Text)
		{
			StringRenderComponent->SetValue(Text);
		}
	}
}

void UUINumericOptionList::NotifyValueChanged(INT PlayerIndex, INT NotifyFlags)
{
	if (PlayerIndex == INDEX_NONE)
	{
		PlayerIndex = GetBestPlayerIndex();
	}
	Super::NotifyValueChanged(PlayerIndex, NotifyFlags);
	if (!IsInitialized())
	{
		return;
	}
	const FString Text = FormatRangeValue(RangeValue);
	TArray<UUIEvent*> Events;
	ActivateEventByClass(PlayerIndex, UUIEvent_NumericOptionListValueChanged::StaticClass(), this, FALSE, NULL, &Events);
	for (INT Index = 0; Index < Events.Num(); ++Index)
	{
		PublishText(Events(Index), Text);
		TArray<FLOAT*> Variables;
		Events(Index)->GetFloatVars(Variables, TEXT("Numeric Value"));
		for (INT Value = 0; Value < Variables.Num(); ++Value)
		{
			*Variables(Value) = RangeValue.GetCurrentValue();
		}
	}
}

UBOOL UUINumericOptionList::RefreshSubscriberValue(INT BindingIndex)
{
	if (!Super::RefreshSubscriberValue(BindingIndex))
	{
		return FALSE;
	}
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		return TRUE;
	}

	FUIProviderFieldValue Value{};
	if (!DataSource.GetBindingValue(Value))
	{
		return FALSE;
	}
	if (Value.PropertyType == DATATYPE_RangeProperty && Value.RangeValue.HasValue())
	{
		RangeValue = Value.RangeValue;
	}
	else if (Value.StringValue.Len())
	{
		SetValue(appAtof(*Value.StringValue), FALSE);
	}
	else
	{
		return FALSE;
	}
	RefreshOptionText();
	UpdateButtonStates(INDEX_NONE);
	return TRUE;
}

UBOOL UUINumericOptionList::SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT)
{
	GetBoundDataStores(OutBoundDataStores);
	FUIProviderFieldValue Value{};
	Value.PropertyTag = DataSource.DataStoreField;
	Value.PropertyType = DATATYPE_RangeProperty;
	Value.RangeValue = RangeValue;
	Value.StringValue = RangeValue.bIntRange
		? FString::Printf(TEXT("%i"), static_cast<INT>(RangeValue.GetCurrentValue()))
		: FString::Printf(TEXT("%f"), RangeValue.GetCurrentValue());
	return DataSource.SetBindingValue(Value);
}

void UUINumericOptionList::execGetValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bPercentageValue, FALSE);
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetValue(bPercentageValue);
}

void UUINumericOptionList::execSetValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(NewValue);
	P_GET_UBOOL_OPTX(bPercentageValue, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetValue(NewValue, bPercentageValue);
}

namespace
{
const Native* FindUINumericOptionListNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Key; Native Function; } Bindings[] =
	{
		{ TEXT("intUUINumericOptionListexecGetValue"), static_cast<Native>(&UUINumericOptionList::execGetValue) },
		{ TEXT("intUUINumericOptionListexecSetValue"), static_cast<Native>(&UUINumericOptionList::execSetValue) },
	};
	for (const auto& Binding : Bindings)
	{
		if (appStrcmp(Name, Binding.Key) == 0)
		{
			return &Binding.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailUINumericOptionListRegistrant(INT& Lookup)
{
	UUINumericOptionList::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUINumericOptionListNative);
}

void UUIOptionList::execSetCurrentIndex(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(NewIndex);
	P_FINISH;
	SetCurrentIndex(NewIndex);
}

void UUIOptionList::execGetCurrentIndex(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<INT*>(Result) = GetCurrentIndex();
}

void UUIOptionList::execSetNextValue(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	SetNextValue();
}

void UUIOptionList::execSetPrevValue(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	SetPrevValue();
}

void UUIOptionList::execGetListValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(ListIndex);
	P_GET_STR_REF(OutValue);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = GetListValue(ListIndex, OutValue);
}

namespace
{
const Native* FindUIOptionListNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Key; Native Function; } Bindings[] =
	{
		{ TEXT("intUUIOptionListexecSetCurrentIndex"), static_cast<Native>(&UUIOptionList::execSetCurrentIndex) },
		{ TEXT("intUUIOptionListexecGetCurrentIndex"), static_cast<Native>(&UUIOptionList::execGetCurrentIndex) },
		{ TEXT("intUUIOptionListexecSetNextValue"), static_cast<Native>(&UUIOptionList::execSetNextValue) },
		{ TEXT("intUUIOptionListexecSetPrevValue"), static_cast<Native>(&UUIOptionList::execSetPrevValue) },
		{ TEXT("intUUIOptionListexecGetListValue"), static_cast<Native>(&UUIOptionList::execGetListValue) },
	};
	for (const auto& Binding : Bindings)
	{
		if (appStrcmp(Name, Binding.Key) == 0)
		{
			return &Binding.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailUIOptionListRegistrant(INT& Lookup)
{
	UUIOptionList::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIOptionListNative);
}

void UUIOptionListBase::execOnMoveSelectionRight(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(PlayerIndex);
	P_FINISH;
	OnMoveSelectionRight(PlayerIndex);
}

void UUIOptionListBase::execOnMoveSelectionLeft(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(PlayerIndex);
	P_FINISH;
	OnMoveSelectionLeft(PlayerIndex);
}

void UUIOptionListBase::execHasNextValue(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = HasNextValue();
}

void UUIOptionListBase::execHasPrevValue(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = HasPrevValue();
}

void UUIOptionListBase::execSaveSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SaveSubscriberValue(OutBoundDataStores, BindingIndex);
}

void UUIOptionListBase::execClearBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	ClearBoundDataStores();
}

void UUIOptionListBase::execGetBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_FINISH;
	GetBoundDataStores(OutBoundDataStores);
}

void UUIOptionListBase::execNotifyDataStoreValueUpdated(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIDataStore, SourceDataStore);
	P_GET_UBOOL(bValuesInvalidated);
	P_GET_NAME(PropertyTag);
	P_GET_OBJECT(UUIDataProvider, SourceProvider);
	P_GET_INT(ArrayIndex);
	P_FINISH;
	NotifyDataStoreValueUpdated(SourceDataStore, bValuesInvalidated, PropertyTag, SourceProvider, ArrayIndex);
}

void UUIOptionListBase::execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = RefreshSubscriberValue(BindingIndex);
}

void UUIOptionListBase::execGetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<FString*>(Result) = GetDataStoreBinding(BindingIndex);
}

void UUIOptionListBase::execSetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(MarkupText);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	SetDataStoreBinding(MarkupText, BindingIndex);
}

namespace
{
const Native* FindUIOptionListBaseNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Key; Native Function; } Bindings[] =
	{
		{ TEXT("intUUIOptionListBaseexecOnMoveSelectionRight"), static_cast<Native>(&UUIOptionListBase::execOnMoveSelectionRight) },
		{ TEXT("intUUIOptionListBaseexecOnMoveSelectionLeft"), static_cast<Native>(&UUIOptionListBase::execOnMoveSelectionLeft) },
		{ TEXT("intUUIOptionListBaseexecHasNextValue"), static_cast<Native>(&UUIOptionListBase::execHasNextValue) },
		{ TEXT("intUUIOptionListBaseexecHasPrevValue"), static_cast<Native>(&UUIOptionListBase::execHasPrevValue) },
		{ TEXT("intUUIOptionListBaseexecSaveSubscriberValue"), static_cast<Native>(&UUIOptionListBase::execSaveSubscriberValue) },
		{ TEXT("intUUIOptionListBaseexecClearBoundDataStores"), static_cast<Native>(&UUIOptionListBase::execClearBoundDataStores) },
		{ TEXT("intUUIOptionListBaseexecGetBoundDataStores"), static_cast<Native>(&UUIOptionListBase::execGetBoundDataStores) },
		{ TEXT("intUUIOptionListBaseexecNotifyDataStoreValueUpdated"), static_cast<Native>(&UUIOptionListBase::execNotifyDataStoreValueUpdated) },
		{ TEXT("intUUIOptionListBaseexecRefreshSubscriberValue"), static_cast<Native>(&UUIOptionListBase::execRefreshSubscriberValue) },
		{ TEXT("intUUIOptionListBaseexecGetDataStoreBinding"), static_cast<Native>(&UUIOptionListBase::execGetDataStoreBinding) },
		{ TEXT("intUUIOptionListBaseexecSetDataStoreBinding"), static_cast<Native>(&UUIOptionListBase::execSetDataStoreBinding) },
	};
	for (const auto& Binding : Bindings)
	{
		if (appStrcmp(Name, Binding.Key) == 0)
		{
			return &Binding.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailUIOptionListBaseRegistrant(INT& Lookup)
{
	UUIOptionListBase::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIOptionListBaseNative);
}

void UUIOptionListButton::execUpdateButtonState(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(PlayerIndex, INDEX_NONE);
	P_FINISH;
	UpdateButtonState(PlayerIndex);
}

namespace
{
const Native* FindUIOptionListButtonNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Key; Native Function; } Bindings[] =
	{
		{ TEXT("intUUIOptionListButtonexecUpdateButtonState"), static_cast<Native>(&UUIOptionListButton::execUpdateButtonState) },
	};
	for (const auto& Binding : Bindings)
	{
		if (appStrcmp(Name, Binding.Key) == 0)
		{
			return &Binding.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailUIOptionListButtonRegistrant(INT& Lookup)
{
	UUIOptionListButton::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIOptionListButtonNative);
}
#endif
