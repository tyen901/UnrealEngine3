#include "EnginePrivate.h"
#include "UILabel.h"
#include "UICompDrawString.h"
#include "UIScene.h"
#include "UnCoreNative.h"
#include "UITexture.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIStringRenderer)
IMPLEMENT_CLASS(UUILabel)

static_assert(sizeof(UUILabel) == 0x420);
static_assert(offsetof(UUILabel, DataSource) == 0x3e4);
static_assert(offsetof(UUILabel, StringRenderComponent) == 0x414);
static_assert(offsetof(UUILabel, LabelBackground) == 0x418);

namespace
{
TScriptInterface<IUIDataStoreSubscriber> LabelSubscriber(UUILabel& Label)
{
	TScriptInterface<IUIDataStoreSubscriber> Subscriber;
	Subscriber.SetObject(&Label);
	Subscriber.SetInterface(&Label);
	return Subscriber;
}

void AddStyleComponent(UUIObject& Owner, UObject* Object, IUIStyleResolver* Interface)
{
	if (Object)
	{
		TScriptInterface<IUIStyleResolver> Resolver;
		Resolver.SetObject(Object);
		Resolver.SetInterface(Interface);
		Owner.StyleSubscribers.AddUniqueItem(Resolver);
	}
}
}

void UUILabel::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	if (StringRenderComponent)
	{
		StringRenderComponent->InitializeComponent(LabelSubscriber(*this));
	}
	Super::Initialize(InOwnerScene, InOwner);
}

void UUILabel::InitializeWidgetComponents()
{
	AddStyleComponent(*this, StringRenderComponent, StringRenderComponent);
	AddStyleComponent(*this, LabelBackground, LabelBackground);
}

void UUILabel::ResolveFacePosition(EUIWidgetFace Face)
{
	Super::ResolveFacePosition(Face);
	if (StringRenderComponent)
	{
		StringRenderComponent->ApplyFormatting(Face);
	}
}

void UUILabel::SetValue(const FString& Value)
{
	if (StringRenderComponent && StringRenderComponent->GetValue(FALSE) != Value)
	{
		StringRenderComponent->SetValue(Value);
	}
}

void UUILabel::SetDataStoreBinding(const FString& MarkupText, INT BindingIndex)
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

FString UUILabel::GetDataStoreBinding(INT BindingIndex) const
{
	return BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX
		? GetDefaultDataStoreBinding(BindingIndex) : FString(DataSource.MarkupString);
}

UBOOL UUILabel::RefreshSubscriberValue(INT BindingIndex)
{
	if (__OnRefreshSubscriberValue__Delegate.IsCallable(this))
	{
		struct
		{
			UUIObject* Sender;
			INT BindingIndex;
			UBOOL ReturnValue;
		} Params = { this, BindingIndex, FALSE };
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
		DataSource.ResolveMarkup(LabelSubscriber(*this));
		StringRenderComponent->SetValue(DataSource.MarkupString);
		StringRenderComponent->RequestFormatting(FALSE, TRUE, FALSE, FALSE);
		return TRUE;
	}
	return FALSE;
}

void UUILabel::NotifyDataStoreValueUpdated(UUIDataStore*, UBOOL, FName, UUIDataProvider*, INT)
{
	RefreshSubscriberValue(DataSource.BindingIndex);
}

void UUILabel::GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores)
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

void UUILabel::ClearBoundDataStores()
{
	TArray<FUIDataStoreBinding*> Bindings;
	GetDataStoreBindings(Bindings);
	for (INT Index = 0; Index < Bindings.Num(); ++Index)
	{
		Bindings(Index)->ClearDataBinding();
	}

	TArray<UUIDataStore*> BoundDataStores;
	GetBoundDataStores(BoundDataStores);
	const TScriptInterface<IUIDataStoreSubscriber> Subscriber = LabelSubscriber(*this);
	for (INT Index = 0; Index < BoundDataStores.Num(); ++Index)
	{
		BoundDataStores(Index)->eventSubscriberDetached(Subscriber);
	}
}

void UUILabel::Render_Widget(FCanvas* Canvas)
{
	if (LabelBackground)
	{
		FRenderParameters Parameters{};
		Parameters.DrawX = RenderBounds[UIFACE_Left];
		Parameters.DrawY = RenderBounds[UIFACE_Top];
		Parameters.DrawXL = RenderBounds[UIFACE_Right] - Parameters.DrawX;
		Parameters.DrawYL = RenderBounds[UIFACE_Bottom] - Parameters.DrawY;
		Parameters.Scaling = FVector2D(1.f, 1.f);
		Parameters.TextAlignment[UIORIENT_Horizontal] = UIALIGN_Default;
		Parameters.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
		Parameters.ImageExtent = FVector2D(0.f, 0.f);
		Parameters.DrawCoords = FTextureCoordinates(0.f, 0.f, 0.f, 0.f);
		Parameters.SpacingAdjust = FVector2D(0.f, 0.f);
		Parameters.ViewportHeight = GetViewportHeight();
		Parameters.ForcedColor = FLinearColor(0.f, 0.f, 0.f, 0.f);
		LabelBackground->RenderComponent(Canvas, Parameters);
	}
	if (StringRenderComponent)
	{
		StringRenderComponent->RenderString(Canvas);
	}
}

void UUILabel::SetTextAlignment(EUIAlignment Horizontal, EUIAlignment Vertical)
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

DECLARE_FUNCTION(UUILabel::execSetValue)
{
	P_GET_STR(NewText);
	P_FINISH;
	SetValue(NewText);
}

DECLARE_FUNCTION(UUILabel::execSetTextAlignment)
{
	P_GET_BYTE(Horizontal);
	P_GET_BYTE(Vertical);
	P_FINISH;
	SetTextAlignment(static_cast<EUIAlignment>(Horizontal), static_cast<EUIAlignment>(Vertical));
}

DECLARE_FUNCTION(UUILabel::execSetDataStoreBinding)
{
	P_GET_STR(MarkupText);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	SetDataStoreBinding(MarkupText, BindingIndex);
}

DECLARE_FUNCTION(UUILabel::execGetDataStoreBinding)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*(FString*)Result = GetDataStoreBinding(BindingIndex);
}

DECLARE_FUNCTION(UUILabel::execRefreshSubscriberValue)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*(UBOOL*)Result = RefreshSubscriberValue(BindingIndex);
}

DECLARE_FUNCTION(UUILabel::execNotifyDataStoreValueUpdated)
{
	P_GET_OBJECT(UUIDataStore, SourceDataStore);
	P_GET_UBOOL(bValuesInvalidated);
	P_GET_NAME(PropertyTag);
	P_GET_OBJECT(UUIDataProvider, SourceProvider);
	P_GET_INT(ArrayIndex);
	P_FINISH;
	NotifyDataStoreValueUpdated(SourceDataStore, bValuesInvalidated, PropertyTag, SourceProvider, ArrayIndex);
}

DECLARE_FUNCTION(UUILabel::execGetBoundDataStores)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_FINISH;
	GetBoundDataStores(OutBoundDataStores);
}

DECLARE_FUNCTION(UUILabel::execClearBoundDataStores)
{
	P_FINISH;
	ClearBoundDataStores();
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIStringRenderer()
{
	return UUIStringRenderer::StaticClass();
}
}

namespace
{
const Native* FindLabelNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUILabelexecClearBoundDataStores"), static_cast<Native>(&UUILabel::execClearBoundDataStores) },
		{ TEXT("intUUILabelexecGetBoundDataStores"), static_cast<Native>(&UUILabel::execGetBoundDataStores) },
		{ TEXT("intUUILabelexecNotifyDataStoreValueUpdated"), static_cast<Native>(&UUILabel::execNotifyDataStoreValueUpdated) },
		{ TEXT("intUUILabelexecRefreshSubscriberValue"), static_cast<Native>(&UUILabel::execRefreshSubscriberValue) },
		{ TEXT("intUUILabelexecGetDataStoreBinding"), static_cast<Native>(&UUILabel::execGetDataStoreBinding) },
		{ TEXT("intUUILabelexecSetDataStoreBinding"), static_cast<Native>(&UUILabel::execSetDataStoreBinding) },
		{ TEXT("intUUILabelexecSetTextAlignment"), static_cast<Native>(&UUILabel::execSetTextAlignment) },
		{ TEXT("intUUILabelexecSetValue"), static_cast<Native>(&UUILabel::execSetValue) },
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

void InitializeRetailUILabelRegistrant(INT& Lookup)
{
	UUILabel::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindLabelNative);
}

#endif
