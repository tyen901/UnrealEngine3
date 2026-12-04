#include "EnginePrivate.h"
#include "UIImage.h"
#include "UIString.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIImage)

static_assert(sizeof(UUIImage) == 0x420);
static_assert(offsetof(UUIImage, ImageDataSource) == 0x3e0);
static_assert(offsetof(UUIImage, ImageComponent) == 0x410);

namespace
{
TScriptInterface<IUIDataStoreSubscriber> ImageSubscriber(UUIImage& Image)
{
	TScriptInterface<IUIDataStoreSubscriber> Subscriber;
	Subscriber.SetObject(&Image);
	Subscriber.SetInterface(&Image);
	return Subscriber;
}
}

void UUIImage::InitializeWidgetComponents()
{
	if (ImageComponent)
	{
		TScriptInterface<IUIStyleResolver> Resolver;
		Resolver.SetObject(ImageComponent);
		Resolver.SetInterface(ImageComponent);
		StyleSubscribers.AddUniqueItem(Resolver);
	}
}

void UUIImage::Render_Widget(FCanvas* Canvas)
{
	if (ImageComponent)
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
		ImageComponent->RenderComponent(Canvas, Parameters);
	}
}

void UUIImage::SetImageValue(USurface* Surface)
{
	if (ImageComponent)
	{
		ImageComponent->SetImage(Surface);
	}
}

void UUIImage::SetDataStoreBinding(const FString& MarkupText, INT BindingIndex)
{
	if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
	{
		SetDefaultDataStoreBinding(MarkupText, BindingIndex);
	}
	else if (ImageDataSource.MarkupString != MarkupText)
	{
		Modify(FALSE);
		ImageDataSource.MarkupString = MarkupText;
		RefreshSubscriberValue(BindingIndex);
	}
}

FString UUIImage::GetDataStoreBinding(INT BindingIndex) const
{
	return BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX
		? GetDefaultDataStoreBinding(BindingIndex) : FString(ImageDataSource.MarkupString);
}

UBOOL UUIImage::RefreshSubscriberValue(INT BindingIndex)
{
	if (__OnRefreshSubscriberValue__Delegate.IsCallable(this))
	{
		struct
		{
			UUIObject* Sender;
			INT BindingIndex;
			UBOOL ReturnValue;
		} Params = {this, BindingIndex, FALSE};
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
	if (!ImageDataSource.ResolveMarkup(ImageSubscriber(*this)))
	{
		return FALSE;
	}

	FUIProviderFieldValue Value;
	const UBOOL bHasImage = ImageDataSource.GetBindingValue(Value) && Value.ImageValue != NULL;
	if (bHasImage)
	{
		SetImageValue(Value.ImageValue);
	}
	// The component uses the surface; the optional markup node is for the string path.
	delete Value.CustomStringNode;
	return bHasImage;
}

void UUIImage::NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL,
	FName PropertyTag, UUIDataProvider*, INT)
{
	if (SourceDataStore == ImageDataSource.ResolvedDataStore
		&& (PropertyTag == NAME_None || PropertyTag == ImageDataSource.DataStoreField))
	{
		RefreshSubscriberValue(ImageDataSource.BindingIndex);
	}
}

void UUIImage::GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores)
{
	GetDefaultBoundDataStores(OutBoundDataStores);
	if (ImageDataSource.ResolvedDataStore)
	{
		OutBoundDataStores.AddUniqueItem(ImageDataSource.ResolvedDataStore);
	}
}

void UUIImage::ClearBoundDataStores()
{
	TArray<FUIDataStoreBinding*> Bindings;
	GetDataStoreBindings(Bindings);
	for (INT Index = 0; Index < Bindings.Num(); ++Index)
	{
		Bindings(Index)->ClearDataBinding();
	}

	TArray<UUIDataStore*> BoundDataStores;
	GetBoundDataStores(BoundDataStores);
	const TScriptInterface<IUIDataStoreSubscriber> Subscriber = ImageSubscriber(*this);
	for (INT Index = 0; Index < BoundDataStores.Num(); ++Index)
	{
		BoundDataStores(Index)->eventSubscriberDetached(Subscriber);
	}
}

UBOOL UUIImage::SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT)
{
	FUIProviderFieldValue Value;
	Value.PropertyTag = ImageDataSource.DataStoreField;
	Value.ImageValue = ImageComponent ? ImageComponent->GetImage() : NULL;
	GetBoundDataStores(OutBoundDataStores);
	return ImageDataSource.SetBindingValue(Value);
}

DECLARE_FUNCTION(UUIImage::execSetDataStoreBinding)
{
	P_GET_STR(MarkupText);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	SetDataStoreBinding(MarkupText, BindingIndex);
}

DECLARE_FUNCTION(UUIImage::execGetDataStoreBinding)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<FString*>(Result) = GetDataStoreBinding(BindingIndex);
}

DECLARE_FUNCTION(UUIImage::execRefreshSubscriberValue)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = RefreshSubscriberValue(BindingIndex);
}

DECLARE_FUNCTION(UUIImage::execNotifyDataStoreValueUpdated)
{
	P_GET_OBJECT(UUIDataStore, SourceDataStore);
	P_GET_UBOOL(bValuesInvalidated);
	P_GET_NAME(PropertyTag);
	P_GET_OBJECT(UUIDataProvider, SourceProvider);
	P_GET_INT(ArrayIndex);
	P_FINISH;
	NotifyDataStoreValueUpdated(SourceDataStore, bValuesInvalidated, PropertyTag, SourceProvider, ArrayIndex);
}

DECLARE_FUNCTION(UUIImage::execGetBoundDataStores)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_FINISH;
	GetBoundDataStores(OutBoundDataStores);
}

DECLARE_FUNCTION(UUIImage::execClearBoundDataStores)
{
	P_FINISH;
	ClearBoundDataStores();
}

DECLARE_FUNCTION(UUIImage::execSaveSubscriberValue)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SaveSubscriberValue(OutBoundDataStores, BindingIndex);
}

namespace
{
const Native* FindImageNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIImageexecSaveSubscriberValue"), static_cast<Native>(&UUIImage::execSaveSubscriberValue) },
		{ TEXT("intUUIImageexecClearBoundDataStores"), static_cast<Native>(&UUIImage::execClearBoundDataStores) },
		{ TEXT("intUUIImageexecGetBoundDataStores"), static_cast<Native>(&UUIImage::execGetBoundDataStores) },
		{ TEXT("intUUIImageexecNotifyDataStoreValueUpdated"), static_cast<Native>(&UUIImage::execNotifyDataStoreValueUpdated) },
		{ TEXT("intUUIImageexecRefreshSubscriberValue"), static_cast<Native>(&UUIImage::execRefreshSubscriberValue) },
		{ TEXT("intUUIImageexecGetDataStoreBinding"), static_cast<Native>(&UUIImage::execGetDataStoreBinding) },
		{ TEXT("intUUIImageexecSetDataStoreBinding"), static_cast<Native>(&UUIImage::execSetDataStoreBinding) },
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

void InitializeRetailUIImageRegistrant(INT& Lookup)
{
	UUIImage::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindImageNative);
}
#endif
