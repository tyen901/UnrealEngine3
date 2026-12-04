#include "EnginePrivate.h"
#include "UISlider.h"

#if UE3_RETAIL_TD
#include "UIEvent.h"
#include "UIScene.h"
#include "UIState.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(UUISlider)
IMPLEMENT_CLASS(UUIComp_DrawStringSlider)

static_assert(sizeof(UUIComp_DrawStringSlider) == 0x16c);
static_assert(sizeof(UUISlider) == 0x470);
static_assert(offsetof(UUISlider, BackgroundImageComponent) == 0x3e0);
static_assert(offsetof(UUISlider, SliderBarImageComponent) == 0x3e4);
static_assert(offsetof(UUISlider, MarkerImageComponent) == 0x3e8);
static_assert(offsetof(UUISlider, DataSource) == 0x3ec);
static_assert(offsetof(UUISlider, CaptionRenderComponent) == 0x41c);
static_assert(offsetof(UUISlider, SliderValue) == 0x420);
static_assert(offsetof(UUISlider, SliderOrientation) == 0x438);
static_assert(offsetof(UUISlider, BarSize) == 0x43c);
static_assert(offsetof(UUISlider, MarkerHeight) == 0x444);
static_assert(offsetof(UUISlider, MarkerWidth) == 0x44c);
static_assert(offsetof(UUISlider, IncrementCue) == 0x454);
static_assert(offsetof(UUISlider, DecrementCue) == 0x45c);

void UUISlider::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	if (CaptionRenderComponent)
	{
		CaptionRenderComponent->InitializeComponent(TScriptInterface<IUIDataStoreSubscriber>(this));
	}
	Super::Initialize(InOwnerScene, InOwner);
}

void UUISlider::ResolveFacePosition(EUIWidgetFace Face)
{
	Super::ResolveFacePosition(Face);
	if (CaptionRenderComponent)
	{
		CaptionRenderComponent->ApplyFormatting(Face);
	}
}

void UUISlider::InitializeWidgetComponents()
{
	auto AddComponent = [this](UUIComponent* Component, IUIStyleResolver* Resolver)
	{
		if (Component)
		{
			TScriptInterface<IUIStyleResolver> Entry;
			Entry.SetObject(Component);
			Entry.SetInterface(Resolver);
			StyleSubscribers.AddUniqueItem(Entry);
		}
	};
	AddComponent(CaptionRenderComponent, CaptionRenderComponent);
	AddComponent(BackgroundImageComponent, BackgroundImageComponent);
	AddComponent(SliderBarImageComponent, SliderBarImageComponent);
	AddComponent(MarkerImageComponent, MarkerImageComponent);
}

namespace
{
constexpr DOUBLE SliderValueTolerance = 0.0001;

void NotifySliderPress(UUISlider& Slider, FName Name, FScriptDelegate& Delegate, INT PlayerIndex)
{
	if (Slider.GetPlayerOwner(PlayerIndex) && Delegate.IsCallable(&Slider))
	{
		struct { UUIScreenObject* Sender; INT PlayerIndex; } Params = { &Slider, PlayerIndex };
		Slider.ProcessDelegate(Name, &Delegate, &Params);
	}
}

void PlaySliderCue(FName Cue, INT PlayerIndex)
{
	if (UUIInteraction* Controller = UUIRoot::GetCurrentUIController())
	{
		Controller->PlayUISound(Cue, PlayerIndex);
	}
}

UBOOL IsMouseButton(FName Key)
{
	static const FName Left(TEXT("LeftMouseButton"));
	static const FName Middle(TEXT("MiddleMouseButton"));
	static const FName Right(TEXT("RightMouseButton"));
	return Key == Left || Key == Middle || Key == Right;
}
}

UBOOL UUISlider::SetValue(FLOAT NewValue, UBOOL bPercentageValue)
{
	const FLOAT PreviousValue = GetValue(FALSE);
	if (bPercentageValue == TRUE)
	{
		NewValue = SliderValue.MinValue + (SliderValue.MaxValue - SliderValue.MinValue) * Clamp(NewValue, 0.f, 1.f);
	}
	SliderValue.SetCurrentValue(NewValue, TRUE);
	return Abs(static_cast<DOUBLE>(PreviousValue) - GetValue(FALSE)) > SliderValueTolerance;
}

FLOAT UUISlider::GetMarkerOrigin()
{
	const FLOAT Left = RenderBounds[UIFACE_Left];
	const FLOAT Width = RenderBounds[UIFACE_Right] - Left;
	const FLOAT Origin = SliderOrientation == UIORIENT_Horizontal ? Left : RenderBounds[UIFACE_Bottom];
	return Origin + (Width - MarkerWidth.GetValue(this)) * GetValue(TRUE);
}

void UUISlider::Render_Widget(FCanvas* Canvas)
{
	FRenderParameters Bounds{};
	Bounds.DrawX = RenderBounds[UIFACE_Left];
	Bounds.DrawY = RenderBounds[UIFACE_Top];
	Bounds.DrawXL = RenderBounds[UIFACE_Right] - Bounds.DrawX;
	Bounds.DrawYL = RenderBounds[UIFACE_Bottom] - Bounds.DrawY;
	Bounds.Scaling = FVector2D(1.f, 1.f);
	Bounds.TextAlignment[UIORIENT_Horizontal] = UIALIGN_Default;
	Bounds.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
	Bounds.ImageExtent = FVector2D(0.f, 0.f);
	Bounds.DrawCoords = FTextureCoordinates(0.f, 0.f, 0.f, 0.f);
	Bounds.SpacingAdjust = FVector2D(0.f, 0.f);
	Bounds.ViewportHeight = GetViewportHeight();

	if (BackgroundImageComponent)
	{
		BackgroundImageComponent->RenderComponent(Canvas, Bounds);
	}
	const UBOOL bHorizontal = SliderOrientation == UIORIENT_Horizontal;
	if (SliderBarImageComponent)
	{
		FRenderParameters Bar = Bounds;
		if (bHorizontal)
		{
			Bar.ImageExtent.Y = BarSize.GetValue(this);
		}
		else
		{
			Bar.ImageExtent.X = BarSize.GetValue(this);
		}
		SliderBarImageComponent->RenderComponent(Canvas, Bar);
	}
	if (MarkerImageComponent)
	{
		FRenderParameters Marker = Bounds;
		const FLOAT MarkerOrigin = GetMarkerOrigin();
		if (bHorizontal)
		{
			Marker.DrawX = MarkerOrigin;
			Marker.DrawXL = MarkerWidth.GetValue(this);
			Marker.ImageExtent.Y = MarkerHeight.GetValue(this);
		}
		else
		{
			Marker.DrawYL = MarkerHeight.GetValue(this);
			Marker.DrawY = MarkerOrigin + Marker.DrawYL;
			Marker.ImageExtent.X = MarkerWidth.GetValue(this);
		}
		MarkerImageComponent->RenderComponent(Canvas, Marker);
	}
	if (bRenderCaption && CaptionRenderComponent)
	{
		CaptionRenderComponent->RenderString(Canvas);
	}
}

UBOOL UUISlider::GetCursorValue(FLOAT& OutPercent)
{
	const UGameUISceneClient* CurrentClient = GetSceneClient();
	if (!CurrentClient)
	{
		return FALSE;
	}
	const FLOAT X = static_cast<FLOAT>(CurrentClient->MousePosition.X) - 0.5f;
	const FLOAT Y = static_cast<FLOAT>(CurrentClient->MousePosition.Y) - 0.5f;
	const FVector Position = Project(FVector(X, Y, 0.f));
	const FLOAT Left = RenderBounds[UIFACE_Left];
	const FLOAT Right = RenderBounds[UIFACE_Right];
	if (SliderOrientation == UIORIENT_Horizontal)
	{
		if (Position.X < Left || Position.X > Right)
		{
			return FALSE;
		}
	}
	else if (Position.Y < RenderBounds[UIFACE_Top] || Position.Y > RenderBounds[UIFACE_Bottom])
	{
		return FALSE;
	}
	const FLOAT Width = MarkerWidth.GetValue(this);
	OutPercent = (Position.X - (Left + 0.5f * Width)) / (Right - Left - Width);
	return TRUE;
}

void UUISlider::UpdateFromCursor(INT PlayerIndex)
{
	FLOAT NewPercent;
	if (GetCursorValue(NewPercent))
	{
		const FLOAT OldValue = GetValue(FALSE);
		if (SetValue(NewPercent, TRUE))
		{
			NotifyValueChanged(PlayerIndex);
			PlaySliderCue(OldValue > NewPercent ? DecrementCue : IncrementCue, PlayerIndex);
		}
	}
}

UBOOL UUISlider::ProcessInputAxis(const FSubscribedInputEventParameters& Event)
{
	static const FName DragSlider(TEXT("DragSlider"));
	if (Event.InputAliasName != DragSlider)
	{
		return FALSE;
	}
	UpdateFromCursor(Event.PlayerIndex);
	return TRUE;
}

UBOOL UUISlider::ProcessInputKey(const FSubscribedInputEventParameters& Event)
{
	static const FName Clicked(TEXT("Clicked"));
	static const FName Increment(TEXT("IncrementSliderValue"));
	static const FName Decrement(TEXT("DecrementSliderValue"));
	const INT PlayerIndex = Event.PlayerIndex;
	if (Event.InputAliasName == Clicked)
	{
		UClass* Pressed = UUIState_Pressed::StaticClass();
		if (Event.EventType == IE_Pressed || Event.EventType == IE_DoubleClick)
		{
			NotifySliderPress(*this, ENGINE_OnPressed, __OnPressed__Delegate, PlayerIndex);
			if (Event.EventType == IE_DoubleClick)
			{
				NotifySliderPress(*this, ENGINE_OnDoubleClick, __OnDoubleClick__Delegate, PlayerIndex);
			}
			ActivateStateByClass(Pressed, PlayerIndex);
			if (Event.EventType == IE_DoubleClick)
			{
				ActivateEventByClass(PlayerIndex, UUIEvent_OnDoubleClick::StaticClass(), this, FALSE, NULL, NULL);
			}
			UpdateFromCursor(PlayerIndex);
			return TRUE;
		}
		if (Event.EventType == IE_Released)
		{
			NotifySliderPress(*this, ENGINE_OnPressRelease, __OnPressRelease__Delegate, PlayerIndex);
			if (HasActiveStateOfClass(Pressed, PlayerIndex, NULL))
			{
				FVector2D Cursor(0.f, 0.f);
				if (!IsMouseButton(Event.InputKeyName) || !GetCursorPosition(Cursor, GetScene()) || ContainsPoint(Cursor))
				{
					struct { UUIScreenObject* Sender; INT PlayerIndex; UBOOL ReturnValue; } Params =
						{ this, PlayerIndex, FALSE };
					if (GetPlayerOwner(PlayerIndex) && __OnClicked__Delegate.IsCallable(this))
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
	}
	else if (Event.InputAliasName == Increment || Event.InputAliasName == Decrement)
	{
		if (Event.EventType == IE_Pressed || Event.EventType == IE_Repeat)
		{
			const UBOOL bIncrease = Event.InputAliasName == Increment;
			const FLOAT Step = SliderValue.GetNudgeValue();
			if (SetValue(GetValue(FALSE) + (bIncrease ? Step : -Step), FALSE))
			{
				PlaySliderCue(bIncrease ? IncrementCue : DecrementCue, PlayerIndex);
				NotifyValueChanged(PlayerIndex);
			}
		}
		return TRUE;
	}
	return Super::ProcessInputKey(Event);
}

void UUISlider::NotifyValueChanged(INT PlayerIndex, INT NotifyFlags)
{
	if (PlayerIndex == INDEX_NONE)
	{
		PlayerIndex = GetBestPlayerIndex();
	}
	Super::NotifyValueChanged(PlayerIndex, NotifyFlags);
	const FLOAT Value = GetValue(FALSE);
	TArray<UUIEvent*> Events;
	ActivateEventByClass(PlayerIndex, UUIEvent_SliderValueChanged::StaticClass(), this, FALSE, NULL, &Events);
	for (INT Index = 0; Index < Events.Num(); ++Index)
	{
		TArray<FLOAT*> Values;
		Events(Index)->GetFloatVars(Values, TEXT("Value"));
		for (INT ValueIndex = 0; ValueIndex < Values.Num(); ++ValueIndex)
		{
			*Values(ValueIndex) = Value;
		}
	}
}

FLOAT UUISlider::GetValue(UBOOL bPercentageValue) const
{
	const FLOAT Value = SliderValue.GetCurrentValue();
	if (bPercentageValue && SliderValue.MaxValue > SliderValue.MinValue)
	{
		return (Value - SliderValue.MinValue) / (SliderValue.MaxValue - SliderValue.MinValue);
	}
	return Value;
}

void UUISlider::SetDataStoreBinding(const FString& MarkupText, INT BindingIndex)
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

FString UUISlider::GetDataStoreBinding(INT BindingIndex) const
{
	return BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX
		? GetDefaultDataStoreBinding(BindingIndex) : FString(DataSource.MarkupString);
}

UBOOL UUISlider::RefreshSubscriberValue(INT BindingIndex)
{
	if (__OnRefreshSubscriberValue__Delegate.IsCallable(this))
	{
		struct { UUIObject* Sender; INT BindingIndex; UBOOL ReturnValue; } Params =
			{ this, BindingIndex, FALSE };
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

	const TScriptInterface<IUIDataStoreSubscriber> Subscriber(this);
	FUIProviderFieldValue Value;
	if (!DataSource.ResolveMarkup(Subscriber) || !DataSource.GetBindingValue(Value))
	{
		return FALSE;
	}
	if (Value.PropertyType == DATATYPE_RangeProperty && Value.RangeValue.HasValue())
	{
		SliderValue = Value.RangeValue;
		return TRUE;
	}
	if (Value.StringValue.Len())
	{
		SetValue(appAtof(*Value.StringValue), FALSE);
		return TRUE;
	}
	return FALSE;
}

void UUISlider::NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL, FName PropertyTag,
	UUIDataProvider*, INT)
{
	if (DataSource.ResolvedDataStore == SourceDataStore
		&& (PropertyTag == NAME_None || DataSource.DataStoreField == PropertyTag))
	{
		RefreshSubscriberValue(DataSource.BindingIndex);
	}
}

void UUISlider::GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores)
{
	GetDefaultBoundDataStores(OutBoundDataStores);
	if (DataSource.ResolvedDataStore)
	{
		OutBoundDataStores.AddUniqueItem(DataSource.ResolvedDataStore);
	}
	if (CaptionRenderComponent)
	{
		CaptionRenderComponent->GetResolvedDataStores(OutBoundDataStores);
	}
}

void UUISlider::ClearBoundDataStores()
{
	TArray<FUIDataStoreBinding*> Bindings;
	GetDataStoreBindings(Bindings);
	for (INT Index = 0; Index < Bindings.Num(); ++Index)
	{
		Bindings(Index)->ClearDataBinding();
	}

	TArray<UUIDataStore*> Stores;
	GetBoundDataStores(Stores);
	const TScriptInterface<IUIDataStoreSubscriber> Subscriber(this);
	for (INT Index = 0; Index < Stores.Num(); ++Index)
	{
		Stores(Index)->eventSubscriberDetached(Subscriber);
	}
}

UBOOL UUISlider::SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT)
{
	FUIProviderFieldValue Value;
	Value.PropertyTag = DataSource.DataStoreField;
	Value.PropertyType = DATATYPE_RangeProperty;
	Value.StringValue = SliderValue.bIntRange ? FString::Printf(TEXT("%d"), static_cast<INT>(SliderValue.GetCurrentValue()))
		: FString::Printf(TEXT("%f"), SliderValue.GetCurrentValue());
	Value.RangeValue = SliderValue;
	GetBoundDataStores(OutBoundDataStores);
	return DataSource.SetBindingValue(Value);
}

void UUISlider::execGetValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bPercentageValue, FALSE);
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetValue(bPercentageValue);
}

void UUISlider::execSetValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(NewValue);
	P_GET_UBOOL_OPTX(bPercentageValue, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetValue(NewValue, bPercentageValue);
}

void UUISlider::execSaveSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SaveSubscriberValue(OutBoundDataStores, BindingIndex);
}

void UUISlider::execClearBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	ClearBoundDataStores();
}

void UUISlider::execGetBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_FINISH;
	GetBoundDataStores(OutBoundDataStores);
}

void UUISlider::execNotifyDataStoreValueUpdated(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIDataStore, SourceDataStore);
	P_GET_UBOOL(bValuesInvalidated);
	P_GET_NAME(PropertyTag);
	P_GET_OBJECT(UUIDataProvider, SourceProvider);
	P_GET_INT(ArrayIndex);
	P_FINISH;
	NotifyDataStoreValueUpdated(SourceDataStore, bValuesInvalidated, PropertyTag, SourceProvider, ArrayIndex);
}

void UUISlider::execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = RefreshSubscriberValue(BindingIndex);
}

void UUISlider::execGetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<FString*>(Result) = GetDataStoreBinding(BindingIndex);
}

void UUISlider::execSetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(MarkupText);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	SetDataStoreBinding(MarkupText, BindingIndex);
}

namespace
{
const Native* FindSliderNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUISliderexecGetValue"), static_cast<Native>(&UUISlider::execGetValue) },
		{ TEXT("intUUISliderexecSetValue"), static_cast<Native>(&UUISlider::execSetValue) },
		{ TEXT("intUUISliderexecSaveSubscriberValue"), static_cast<Native>(&UUISlider::execSaveSubscriberValue) },
		{ TEXT("intUUISliderexecClearBoundDataStores"), static_cast<Native>(&UUISlider::execClearBoundDataStores) },
		{ TEXT("intUUISliderexecGetBoundDataStores"), static_cast<Native>(&UUISlider::execGetBoundDataStores) },
		{ TEXT("intUUISliderexecNotifyDataStoreValueUpdated"), static_cast<Native>(&UUISlider::execNotifyDataStoreValueUpdated) },
		{ TEXT("intUUISliderexecRefreshSubscriberValue"), static_cast<Native>(&UUISlider::execRefreshSubscriberValue) },
		{ TEXT("intUUISliderexecGetDataStoreBinding"), static_cast<Native>(&UUISlider::execGetDataStoreBinding) },
		{ TEXT("intUUISliderexecSetDataStoreBinding"), static_cast<Native>(&UUISlider::execSetDataStoreBinding) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

void InitializeRetailUISliderRegistrant(INT& Lookup)
{
	UUISlider::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSliderNative);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIComp_DrawStringSlider()
{
	return UUIComp_DrawStringSlider::StaticClass();
}
}
#endif
