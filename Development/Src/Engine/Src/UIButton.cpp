#include "EnginePrivate.h"
#include "UIButton.h"
#include "UIEvent.h"
#include "UIScene.h"
#include "UIState.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIButton)
IMPLEMENT_CLASS(UUILabelButton)
IMPLEMENT_CLASS(UUITabButton)

static_assert(sizeof(UUIButton) == 0x3f0);
static_assert(offsetof(UUIButton, BackgroundImageComponent) == 0x3dc);
static_assert(offsetof(UUIButton, ClickedCue) == 0x3e0);
static_assert(sizeof(UUILabelButton) == 0x420);
static_assert(offsetof(UUILabelButton, CaptionDataSource) == 0x3ec);
static_assert(offsetof(UUILabelButton, StringRenderComponent) == 0x41c);
static_assert(sizeof(UUITabButton) == 0x430);
static_assert(offsetof(UUITabButton, TabPage) == 0x420);
static_assert(offsetof(UUITabButton, __IsActivationAllowed__Delegate) == 0x424);

namespace
{
template<class ComponentType>
void AddButtonStyleComponent(UUIObject& Button, ComponentType* Component)
{
	if (Component)
	{
		TScriptInterface<IUIStyleResolver> Resolver;
		Resolver.SetObject(Component);
		Resolver.SetInterface(Component);
		Button.StyleSubscribers.AddUniqueItem(Resolver);
	}
}

TScriptInterface<IUIDataStoreSubscriber> CaptionSubscriber(UUILabelButton& Button)
{
	TScriptInterface<IUIDataStoreSubscriber> Subscriber;
	Subscriber.SetObject(&Button);
	Subscriber.SetInterface(&Button);
	return Subscriber;
}

void CallButtonDelegate(UUIButton& Button, FName Name, FScriptDelegate& Delegate, INT PlayerIndex)
{
	if (Delegate.IsCallable(&Button))
	{
		struct { UUIScreenObject* EventObject; INT PlayerIndex; } Params = {&Button, PlayerIndex};
		Button.ProcessDelegate(Name, &Delegate, &Params);
	}
}
}

void UUIButton::InitializeWidgetComponents()
{
	AddButtonStyleComponent(*this, BackgroundImageComponent);
}

void UUIButton::Render_Widget(FCanvas* Canvas)
{
	if (BackgroundImageComponent)
	{
		BackgroundImageComponent->RenderWidgetImage(*this, Canvas);
	}
}

UBOOL UUIButton::ProcessInputKey(const FSubscribedInputEventParameters& EventParms)
{
	static const FName Clicked(TEXT("Clicked"));
	if (EventParms.InputAliasName != Clicked)
	{
		return Super::ProcessInputKey(EventParms);
	}

	const INT PlayerIndex = EventParms.PlayerIndex;
	UClass* Pressed = UUIState_Pressed::StaticClass();
	switch (EventParms.EventType)
	{
	case IE_Pressed:
	case IE_DoubleClick:
		CallButtonDelegate(*this, ENGINE_OnPressed, __OnPressed__Delegate, PlayerIndex);
		if (EventParms.EventType == IE_DoubleClick)
		{
			CallButtonDelegate(*this, ENGINE_OnDoubleClick, __OnDoubleClick__Delegate, PlayerIndex);
		}
		ActivateStateByClass(Pressed, PlayerIndex);
		if (EventParms.EventType == IE_DoubleClick)
		{
			ActivateEventByClass(PlayerIndex, UUIEvent_OnDoubleClick::StaticClass(), this, FALSE, NULL, NULL);
		}
		return TRUE;

	case IE_Repeat:
		CallButtonDelegate(*this, ENGINE_OnPressRepeat, __OnPressRepeat__Delegate, PlayerIndex);
		return TRUE;

	case IE_Released:
	{
		CallButtonDelegate(*this, ENGINE_OnPressRelease, __OnPressRelease__Delegate, PlayerIndex);
		if (!HasActiveStateOfClass(Pressed, PlayerIndex, NULL))
		{
			return TRUE;
		}

		static const FName LeftMouse(TEXT("LeftMouseButton"));
		static const FName MiddleMouse(TEXT("MiddleMouseButton"));
		static const FName RightMouse(TEXT("RightMouseButton"));
		const UBOOL bMouseButton = EventParms.InputKeyName == LeftMouse || EventParms.InputKeyName == MiddleMouse
			|| EventParms.InputKeyName == RightMouse;
		FVector2D Cursor(0.f, 0.f);
		if (!bMouseButton || !GetCursorPosition(Cursor, GetScene()) || ContainsPoint(Cursor))
		{
			if (UUIInteraction* Controller = GetCurrentUIController())
			{
				Controller->PlayUISound(ClickedCue, PlayerIndex);
			}

			struct { UUIScreenObject* EventObject; INT PlayerIndex; UBOOL ReturnValue; } Params = {this, PlayerIndex, FALSE};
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
		return TRUE;
	}
	default:
		return Super::ProcessInputKey(EventParms);
	}
}

void UUILabelButton::InitializeWidgetComponents()
{
	Super::InitializeWidgetComponents();
	AddButtonStyleComponent(*this, StringRenderComponent);
}

void UUILabelButton::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	if (StringRenderComponent)
	{
		StringRenderComponent->InitializeComponent(CaptionSubscriber(*this));
	}
	Super::Initialize(InOwnerScene, InOwner);
}

void UUILabelButton::Render_Widget(FCanvas* Canvas)
{
	Super::Render_Widget(Canvas);
	if (StringRenderComponent)
	{
		StringRenderComponent->RenderString(Canvas);
	}
}

void UUILabelButton::ResolveFacePosition(EUIWidgetFace Face)
{
	Super::ResolveFacePosition(Face);
	if (StringRenderComponent)
	{
		StringRenderComponent->ApplyFormatting(Face);
	}
}

void UUILabelButton::SetCaption(const FString& NewText)
{
	if (StringRenderComponent && StringRenderComponent->GetValue(FALSE) != NewText)
	{
		StringRenderComponent->SetValue(NewText);
	}
}

void UUILabelButton::SetTextAlignment(EUIAlignment Horizontal, EUIAlignment Vertical)
{
	if (StringRenderComponent)
	{
		if (Horizontal != UIALIGN_MAX)
		{
			StringRenderComponent->SetAlignment(UIORIENT_Horizontal, Horizontal);
		}
		if (Vertical != UIALIGN_MAX)
		{
			StringRenderComponent->SetAlignment(UIORIENT_Vertical, Vertical);
		}
	}
}

void UUILabelButton::SetDataStoreBinding(const FString& MarkupText, INT BindingIndex)
{
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		SetDefaultDataStoreBinding(MarkupText, BindingIndex);
	}
	else if (CaptionDataSource.MarkupString != MarkupText)
	{
		Modify(FALSE);
		CaptionDataSource.MarkupString = MarkupText;
		RefreshSubscriberValue(BindingIndex);
	}
}

FString UUILabelButton::GetDataStoreBinding(INT BindingIndex) const
{
	return BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX
		? GetDefaultDataStoreBinding(BindingIndex) : FString(CaptionDataSource.MarkupString);
}

UBOOL UUILabelButton::RefreshSubscriberValue(INT BindingIndex)
{
	if (__OnRefreshSubscriberValue__Delegate.IsCallable(this))
	{
		struct { UUIObject* Sender; INT BindingIndex; UBOOL ReturnValue; } Params = {this, BindingIndex, FALSE};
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
	if (StringRenderComponent && IsInitialized())
	{
		StringRenderComponent->SetValue(CaptionDataSource.MarkupString);
		StringRenderComponent->RequestFormatting(FALSE, TRUE, FALSE, FALSE);
		return TRUE;
	}
	return FALSE;
}

void UUILabelButton::NotifyDataStoreValueUpdated(UUIDataStore*, UBOOL, FName, UUIDataProvider*, INT)
{
	RefreshSubscriberValue(INDEX_NONE);
}

void UUILabelButton::GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores)
{
	GetDefaultBoundDataStores(OutBoundDataStores);
	if (CaptionDataSource.ResolvedDataStore)
	{
		OutBoundDataStores.AddUniqueItem(CaptionDataSource.ResolvedDataStore);
	}
	if (StringRenderComponent)
	{
		StringRenderComponent->GetResolvedDataStores(OutBoundDataStores);
	}
}

void UUILabelButton::ClearBoundDataStores()
{
	TArray<FUIDataStoreBinding*> Bindings;
	GetDataStoreBindings(Bindings);
	for (INT Index = 0; Index < Bindings.Num(); ++Index)
	{
		Bindings(Index)->ClearDataBinding();
	}

	TArray<UUIDataStore*> BoundDataStores;
	GetBoundDataStores(BoundDataStores);
	const TScriptInterface<IUIDataStoreSubscriber> Subscriber = CaptionSubscriber(*this);
	for (INT Index = 0; Index < BoundDataStores.Num(); ++Index)
	{
		BoundDataStores(Index)->eventSubscriberDetached(Subscriber);
	}
}

UBOOL UUILabelButton::SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT)
{
	FUIProviderFieldValue Value;
	Value.PropertyTag = CaptionDataSource.DataStoreField;
	if (StringRenderComponent)
	{
		Value.StringValue = StringRenderComponent->GetValue(TRUE);
		GetBoundDataStores(OutBoundDataStores);
	}
	if (CaptionDataSource.ResolvedDataStore)
	{
		OutBoundDataStores.AddUniqueItem(CaptionDataSource.ResolvedDataStore);
	}
	return CaptionDataSource.SetBindingValue(Value);
}

UBOOL UUITabButton::CanActivateButton(INT PlayerIndex)
{
	if (!GIsGame || !IsEnabled(PlayerIndex, TRUE) || !TabPage)
	{
		return FALSE;
	}
	if (!__IsActivationAllowed__Delegate.IsCallable(this))
	{
		return TRUE;
	}

	struct { UUITabButton* Sender; INT PlayerIndex; UBOOL ReturnValue; } Params = {this, PlayerIndex, FALSE};
	ProcessDelegate(ENGINE_IsActivationAllowed, &__IsActivationAllowed__Delegate, &Params);
	return Params.ReturnValue;
}

UBOOL UUITabButton::IsTargeted(INT PlayerIndex, INT* StateIndex) const
{
	return HasActiveStateOfClass(UUIState_TargetedTab::StaticClass(), PlayerIndex, StateIndex);
}

DECLARE_FUNCTION(UUITabButton::execCanActivateButton)
{
	P_GET_INT(PlayerIndex);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = CanActivateButton(PlayerIndex);
}

DECLARE_FUNCTION(UUITabButton::execIsTargeted)
{
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_GET_INT_OPTX_REF(StateIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsTargeted(PlayerIndex, pStateIndex);
}

DECLARE_FUNCTION(UUILabelButton::execSetCaption)
{
	P_GET_STR(NewText);
	P_FINISH;
	SetCaption(NewText);
}

DECLARE_FUNCTION(UUILabelButton::execSetTextAlignment)
{
	P_GET_BYTE(Horizontal);
	P_GET_BYTE(Vertical);
	P_FINISH;
	SetTextAlignment(static_cast<EUIAlignment>(Horizontal), static_cast<EUIAlignment>(Vertical));
}

DECLARE_FUNCTION(UUILabelButton::execSetDataStoreBinding)
{
	P_GET_STR(MarkupText);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	SetDataStoreBinding(MarkupText, BindingIndex);
}

DECLARE_FUNCTION(UUILabelButton::execGetDataStoreBinding)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<FString*>(Result) = GetDataStoreBinding(BindingIndex);
}

DECLARE_FUNCTION(UUILabelButton::execRefreshSubscriberValue)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = RefreshSubscriberValue(BindingIndex);
}

DECLARE_FUNCTION(UUILabelButton::execNotifyDataStoreValueUpdated)
{
	P_GET_OBJECT(UUIDataStore, SourceDataStore);
	P_GET_UBOOL(bValuesInvalidated);
	P_GET_NAME(PropertyTag);
	P_GET_OBJECT(UUIDataProvider, SourceProvider);
	P_GET_INT(ArrayIndex);
	P_FINISH;
	NotifyDataStoreValueUpdated(SourceDataStore, bValuesInvalidated, PropertyTag, SourceProvider, ArrayIndex);
}

DECLARE_FUNCTION(UUILabelButton::execGetBoundDataStores)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_FINISH;
	GetBoundDataStores(OutBoundDataStores);
}

DECLARE_FUNCTION(UUILabelButton::execClearBoundDataStores)
{
	P_FINISH;
	ClearBoundDataStores();
}

DECLARE_FUNCTION(UUILabelButton::execSaveSubscriberValue)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SaveSubscriberValue(OutBoundDataStores, BindingIndex);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIButton()
{
	return UUIButton::StaticClass();
}
}

namespace
{
const Native* FindLabelButtonNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUILabelButtonexecSaveSubscriberValue"), static_cast<Native>(&UUILabelButton::execSaveSubscriberValue) },
		{ TEXT("intUUILabelButtonexecClearBoundDataStores"), static_cast<Native>(&UUILabelButton::execClearBoundDataStores) },
		{ TEXT("intUUILabelButtonexecGetBoundDataStores"), static_cast<Native>(&UUILabelButton::execGetBoundDataStores) },
		{ TEXT("intUUILabelButtonexecNotifyDataStoreValueUpdated"), static_cast<Native>(&UUILabelButton::execNotifyDataStoreValueUpdated) },
		{ TEXT("intUUILabelButtonexecRefreshSubscriberValue"), static_cast<Native>(&UUILabelButton::execRefreshSubscriberValue) },
		{ TEXT("intUUILabelButtonexecGetDataStoreBinding"), static_cast<Native>(&UUILabelButton::execGetDataStoreBinding) },
		{ TEXT("intUUILabelButtonexecSetDataStoreBinding"), static_cast<Native>(&UUILabelButton::execSetDataStoreBinding) },
		{ TEXT("intUUILabelButtonexecSetTextAlignment"), static_cast<Native>(&UUILabelButton::execSetTextAlignment) },
		{ TEXT("intUUILabelButtonexecSetCaption"), static_cast<Native>(&UUILabelButton::execSetCaption) },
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

const Native* FindTabButtonNative(const TCHAR* Name)
{
	static const Native Targeted = static_cast<Native>(&UUITabButton::execIsTargeted);
	static const Native Activate = static_cast<Native>(&UUITabButton::execCanActivateButton);
	if (appStrcmp(Name, TEXT("intUUITabButtonexecIsTargeted")) == 0)
	{
		return &Targeted;
	}
	return appStrcmp(Name, TEXT("intUUITabButtonexecCanActivateButton")) == 0 ? &Activate : NULL;
}
}

void InitializeRetailUILabelButtonRegistrant(INT& Lookup)
{
	UUILabelButton::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindLabelButtonNative);
}

void InitializeRetailUITabButtonRegistrant(INT& Lookup)
{
	UUITabButton::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindTabButtonNative);
}
#endif
