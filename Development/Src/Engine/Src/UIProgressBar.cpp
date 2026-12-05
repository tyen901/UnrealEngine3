#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"
#include "UIProgressBar.h"

#if UE3_RETAIL_TD
#include "UIEvent.h"
#include "UITexture.h"
#include "UnCoreNative.h"

IMPLEMENT_CLASS(UUIProgressBar)

static_assert(sizeof(UUIProgressBar) == 0x440);
static_assert(offsetof(UUIProgressBar, BackgroundImageComponent) == 0x3e0);
static_assert(offsetof(UUIProgressBar, FillImageComponent) == 0x3e4);
static_assert(offsetof(UUIProgressBar, OverlayImageComponent) == 0x3e8);
static_assert(offsetof(UUIProgressBar, DataSource) == 0x3f0);
static_assert(offsetof(UUIProgressBar, ProgressBarValue) == 0x420);
static_assert(offsetof(UUIProgressBar, ProgressBarOrientation) == 0x434);

void UUIProgressBar::InitializeWidgetComponents()
{
	UUIComp_DrawImage* Images[] = { BackgroundImageComponent, FillImageComponent, OverlayImageComponent };
	for (UUIComp_DrawImage* Image : Images)
	{
		if (Image)
		{
			TScriptInterface<IUIStyleResolver> Entry;
			Entry.SetObject(Image);
			Entry.SetInterface(Image);
			StyleSubscribers.AddUniqueItem(Entry);
		}
	}
}

UBOOL UUIProgressBar::SetValue(FLOAT NewValue, UBOOL bPercentageValue)
{
	const FLOAT PreviousValue = GetValue(FALSE);
	if (bPercentageValue == TRUE)
	{
		NewValue = ProgressBarValue.MinValue
			+ (ProgressBarValue.MaxValue - ProgressBarValue.MinValue) * Clamp(NewValue, 0.f, 1.f);
	}
	ProgressBarValue.SetCurrentValue(NewValue, TRUE);
	constexpr DOUBLE ValueChangeTolerance = 0.0001;
	if (Abs(static_cast<DOUBLE>(PreviousValue) - GetValue(FALSE)) <= ValueChangeTolerance)
	{
		return FALSE;
	}

	NotifyValueChanged(INDEX_NONE);
	return TRUE;
}

void UUIProgressBar::Render_Widget(FCanvas* Canvas)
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
	if (FillImageComponent)
	{
		const FLOAT Fraction = GetValue(TRUE);
		FRenderParameters Fill = Bounds;
		if (ProgressBarOrientation == UIORIENT_Horizontal)
		{
			Fill.DrawXL *= Fraction;
		}
		else
		{
			Fill.DrawYL *= Fraction;
			Fill.DrawY = RenderBounds[UIFACE_Bottom] - Fill.DrawYL;
		}
		FillImageComponent->RenderComponent(Canvas, Fill);
	}
	if (bDrawOverlay && OverlayImageComponent)
	{
		OverlayImageComponent->RenderComponent(Canvas, Bounds);
	}
}

void UUIProgressBar::NotifyValueChanged(INT PlayerIndex, INT NotifyFlags)
{
	if (PlayerIndex == INDEX_NONE)
	{
		PlayerIndex = GetBestPlayerIndex();
	}
	Super::NotifyValueChanged(PlayerIndex, NotifyFlags);
	const FLOAT Value = GetValue(FALSE);
	TArray<UUIEvent*> Events;
	ActivateEventByClass(PlayerIndex, UUIEvent_ProgressBarValueChanged::StaticClass(), this, FALSE, NULL, &Events);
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

FLOAT UUIProgressBar::GetValue(UBOOL bPercentageValue) const
{
	const FLOAT Value = ProgressBarValue.GetCurrentValue();
	if (bPercentageValue && ProgressBarValue.MaxValue > ProgressBarValue.MinValue)
	{
		return (Value - ProgressBarValue.MinValue) / (ProgressBarValue.MaxValue - ProgressBarValue.MinValue);
	}
	return Value;
}

void UUIProgressBar::SetDataStoreBinding(const FString& MarkupText, INT BindingIndex)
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

FString UUIProgressBar::GetDataStoreBinding(INT BindingIndex) const
{
	return BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX
		? GetDefaultDataStoreBinding(BindingIndex) : FString(DataSource.MarkupString);
}

UBOOL UUIProgressBar::RefreshSubscriberValue(INT BindingIndex)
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
		ProgressBarValue = Value.RangeValue;
		return TRUE;
	}
	if (Value.StringValue.Len())
	{
		SetValue(appAtof(*Value.StringValue), FALSE);
		return TRUE;
	}
	return FALSE;
}

void UUIProgressBar::NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL, FName PropertyTag,
	UUIDataProvider*, INT)
{
	if (DataSource.ResolvedDataStore == SourceDataStore
		&& (PropertyTag == NAME_None || DataSource.DataStoreField == PropertyTag))
	{
		RefreshSubscriberValue(DataSource.BindingIndex);
	}
}

void UUIProgressBar::GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores)
{
	GetDefaultBoundDataStores(OutBoundDataStores);
	if (DataSource.ResolvedDataStore)
	{
		OutBoundDataStores.AddUniqueItem(DataSource.ResolvedDataStore);
	}
}

void UUIProgressBar::ClearBoundDataStores()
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

UBOOL UUIProgressBar::SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT)
{
	FUIProviderFieldValue Value;
	Value.PropertyTag = DataSource.DataStoreField;
	Value.PropertyType = DATATYPE_RangeProperty;
	Value.StringValue = ProgressBarValue.bIntRange ? FString::Printf(TEXT("%d"), static_cast<INT>(ProgressBarValue.GetCurrentValue()))
		: FString::Printf(TEXT("%f"), ProgressBarValue.GetCurrentValue());
	Value.RangeValue = ProgressBarValue;
	GetBoundDataStores(OutBoundDataStores);
	return DataSource.SetBindingValue(Value);
}

void UUIProgressBar::execGetValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bPercentageValue, FALSE);
	P_FINISH;
	*static_cast<FLOAT*>(Result) = GetValue(bPercentageValue);
}

void UUIProgressBar::execSetValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(NewValue);
	P_GET_UBOOL_OPTX(bPercentageValue, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetValue(NewValue, bPercentageValue);
}

void UUIProgressBar::execSaveSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SaveSubscriberValue(OutBoundDataStores, BindingIndex);
}

void UUIProgressBar::execClearBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	ClearBoundDataStores();
}

void UUIProgressBar::execGetBoundDataStores(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_FINISH;
	GetBoundDataStores(OutBoundDataStores);
}

void UUIProgressBar::execNotifyDataStoreValueUpdated(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIDataStore, SourceDataStore);
	P_GET_UBOOL(bValuesInvalidated);
	P_GET_NAME(PropertyTag);
	P_GET_OBJECT(UUIDataProvider, SourceProvider);
	P_GET_INT(ArrayIndex);
	P_FINISH;
	NotifyDataStoreValueUpdated(SourceDataStore, bValuesInvalidated, PropertyTag, SourceProvider, ArrayIndex);
}

void UUIProgressBar::execRefreshSubscriberValue(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = RefreshSubscriberValue(BindingIndex);
}

void UUIProgressBar::execGetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<FString*>(Result) = GetDataStoreBinding(BindingIndex);
}

void UUIProgressBar::execSetDataStoreBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(MarkupText);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	SetDataStoreBinding(MarkupText, BindingIndex);
}

namespace
{
const Native* FindProgressBarNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIProgressBarexecGetValue"), static_cast<Native>(&UUIProgressBar::execGetValue) },
		{ TEXT("intUUIProgressBarexecSetValue"), static_cast<Native>(&UUIProgressBar::execSetValue) },
		{ TEXT("intUUIProgressBarexecSaveSubscriberValue"), static_cast<Native>(&UUIProgressBar::execSaveSubscriberValue) },
		{ TEXT("intUUIProgressBarexecClearBoundDataStores"), static_cast<Native>(&UUIProgressBar::execClearBoundDataStores) },
		{ TEXT("intUUIProgressBarexecGetBoundDataStores"), static_cast<Native>(&UUIProgressBar::execGetBoundDataStores) },
		{ TEXT("intUUIProgressBarexecNotifyDataStoreValueUpdated"), static_cast<Native>(&UUIProgressBar::execNotifyDataStoreValueUpdated) },
		{ TEXT("intUUIProgressBarexecRefreshSubscriberValue"), static_cast<Native>(&UUIProgressBar::execRefreshSubscriberValue) },
		{ TEXT("intUUIProgressBarexecGetDataStoreBinding"), static_cast<Native>(&UUIProgressBar::execGetDataStoreBinding) },
		{ TEXT("intUUIProgressBarexecSetDataStoreBinding"), static_cast<Native>(&UUIProgressBar::execSetDataStoreBinding) },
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

void InitializeRetailUIProgressBarRegistrant(INT& Lookup)
{
	UUIProgressBar::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindProgressBarNative);
}

#endif
