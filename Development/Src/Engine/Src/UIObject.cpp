#include "EnginePrivate.h"
#include "UIComponent.h"
#include "UIObject.h"
#include "UIScene.h"
#include "EngineUIPrivateClasses.h"
#include "UISkin.h"
#include "UIState.h"
#include "UIStyle.h"
#include "UIToolTip.h"
#include "UnUIMarkupResolver.h"
#include "UIStyleResolver.h"

#if UE3_RETAIL_TD
static_assert(sizeof(FUIStyleReference) == 0x20);
static_assert(sizeof(FUINavigationData) == 0x24);
static_assert(sizeof(FUIDockingSet) == 0x38);
static_assert(sizeof(FUIRotation) == 0x70);
static_assert(sizeof(FUIDataStoreBinding) == 0x30);
static_assert(sizeof(UUIObject) == 0x3e0);
static_assert(offsetof(UUIObject, OwnerScene) == 0x17c);
static_assert(offsetof(UUIObject, ToolTip) + offsetof(FUIDataStoreBinding, MarkupString) == 0x2bc);
static_assert(offsetof(UUIObject, ContextMenuData) + offsetof(FUIDataStoreBinding, MarkupString) == 0x2ec);
static_assert(offsetof(UUIObject, AnimStack) == 0x320);
static_assert(offsetof(UUIObject, StyleSubscribers) == 0x32c);

IMPLEMENT_CLASS(UUIObject)
IMPLEMENT_CLASS(UUIPrefab)

static_assert(sizeof(UUIPrefab) == 0x3f0);
static_assert(offsetof(UUIPrefab, PrefabVersion) == 0x3dc);
static_assert(offsetof(UUIPrefab, InternalPrefabVersion) == 0x3e0);
static_assert(offsetof(UUIPrefab, PrefabPreview) == 0x3e4);
static_assert(offsetof(UUIPrefab, ModificationCounter) == 0x3e8);

void UUIPrefab::Modify(UBOOL bAlwaysMarkDirty)
{
	Super::Modify(bAlwaysMarkDirty);
	if (PrefabVersion == InternalPrefabVersion && !IsInPIEPackage())
	{
		++PrefabVersion;
	}
}
IMPLEMENT_CLASS(UUIStyleResolver)

static_assert(sizeof(UUIStyleResolver) == 0x3c);
static_assert(sizeof(IUIStyleResolver) == 0x4);
static_assert(offsetof(UUIObject, PrivateFlags) == 0x2ac);
static_assert(offsetof(FUIStyleReference, ResolvedStyle) == 0x1c);

namespace UE3::RetailEngine
{
UClass* StaticClassUIStyleResolver()
{
	return UUIStyleResolver::StaticClass();
}
}

namespace
{
enum EUIWidgetPrivateFlag
{
	PRIVATE_ManagedStyle = 0x020,
};

UBOOL IsCompatibleStyle(const UUIStyle* Style, UClass* RequiredStyleClass)
{
	return Style && Style->StyleDataClass &&
		(!RequiredStyleClass || Style->StyleDataClass->IsChildOf(RequiredStyleClass));
}

const FName& GetDefaultImageStyleName()
{
	static const FName Name(TEXT("DefaultImageStyle"));
	return Name;
}

const FName& GetDefaultTextStyleName()
{
	static const FName Name(TEXT("DefaultTextStyle"));
	return Name;
}

const FName& GetDefaultComboStyleName()
{
	static const FName Name(TEXT("DefaultComboStyle"));
	return Name;
}

using FStylePropertyMap = TMultiMap<FName, FUIStyleReference*>;

FName GetStylePropertyTag(FName ResolverTag, const UProperty* Property)
{
	if (ResolverTag != NAME_None)
	{
		return ResolverTag;
	}
	if (!Property)
	{
		return NAME_None;
	}
	const FString& DisplayName = Property->GetMetaData(TEXT("DisplayName"));
	return DisplayName.Len() ? FName(*DisplayName) : Property->GetFName();
}

void CollectStyleProperties(UUIObject& Widget, FName StyleResolverTag, UProperty* SourceProperty,
	FStylePropertyMap& OutStyles)
{
	static const FName StyleStructName(TEXT("UIStyleReference"));
	static const FName PrimaryStyleName(TEXT("PrimaryStyle"));
	IUIStyleResolver* Resolver = static_cast<IUIStyleResolver*>(
		Widget.GetInterfaceAddress(UUIStyleResolver::StaticClass()));
	const FName ResolverTag = Resolver ? Resolver->GetStyleResolverTag() : NAME_None;
	const FName SourceTag = GetStylePropertyTag(StyleResolverTag, SourceProperty);
	for (TFieldIterator<UProperty> Field(Widget.GetClass()); Field; ++Field)
	{
		UProperty* Property = *Field;
		if (Property->HasAnyPropertyFlags(CPF_Native | CPF_Deprecated))
		{
			continue;
		}
		UArrayProperty* ArrayProperty = Cast<UArrayProperty>(Property);
		UStructProperty* StyleProperty = Cast<UStructProperty>(ArrayProperty ? ArrayProperty->Inner : Property);
		if (!StyleProperty || StyleProperty->Struct->GetFName() != StyleStructName ||
			(!Widget.bSupportsPrimaryStyle && StyleProperty->GetFName() == PrimaryStyleName))
		{
			continue;
		}
		if (SourceProperty && (SourceTag == NAME_None || GetStylePropertyTag(ResolverTag, StyleProperty) != SourceTag))
		{
			continue;
		}

		const FName Key = ResolverTag != NAME_None ? ResolverTag
			: (StyleResolverTag != NAME_None ? StyleResolverTag : StyleProperty->GetFName());
		BYTE* Value = reinterpret_cast<BYTE*>(&Widget) + Property->Offset;
		INT StyleCount = StyleProperty->ArrayDim;
		if (ArrayProperty)
		{
			FScriptArray& Array = *reinterpret_cast<FScriptArray*>(Value);
			Value = static_cast<BYTE*>(Array.GetData());
			StyleCount = Array.Num();
		}
		check(StyleProperty->ElementSize == sizeof(FUIStyleReference));
		for (INT Index = 0; Index < StyleCount; ++Index)
		{
			OutStyles.Add(Key, reinterpret_cast<FUIStyleReference*>(Value) + Index);
		}
	}
}
}

FName FUIStyleReference::GetDefaultStyleTag(const UUISkin* Skin) const
{
	if (DefaultStyleTag != NAME_None && Skin && Skin->FindStyle(DefaultStyleTag))
	{
		return DefaultStyleTag;
	}
	if (RequiredStyleClass)
	{
		if (RequiredStyleClass->IsChildOf(UUIStyle_Text::StaticClass()))
		{
			return GetDefaultTextStyleName();
		}
		if (RequiredStyleClass->IsChildOf(UUIStyle_Image::StaticClass()))
		{
			return GetDefaultImageStyleName();
		}
		if (RequiredStyleClass->IsChildOf(UUIStyle_Combo::StaticClass()))
		{
			return GetDefaultComboStyleName();
		}
	}
	return NAME_None;
}

UBOOL FUIStyleReference::IsDefaultStyle(const UUIStyle* Style) const
{
	if (!Style)
	{
		return FALSE;
	}
	const UUISkin* Skin = Cast<UUISkin>(Style->GetOuter());
	if (Style->StyleTag == GetDefaultStyleTag(Skin))
	{
		return TRUE;
	}
	if (DefaultStyleTag != NAME_None && Skin && Skin->FindStyle(DefaultStyleTag))
	{
		return FALSE;
	}
	return Style->StyleTag == GetDefaultImageStyleName() || Style->StyleTag == GetDefaultTextStyleName()
		|| Style->StyleTag == GetDefaultComboStyleName();
}

UUIStyle* FUIStyleReference::GetResolvedStyle(UUISkin* Skin, UBOOL& bChanged)
{
	UUIStyle* Previous = ResolvedStyle;
	if (Skin && (!ResolvedStyle || ResolvedStyle->GetOuter() != Skin))
	{
		UUIStyle* Style = AssignedStyleID.IsValid() ? Skin->FindStyle(AssignedStyleID) : NULL;
		if (!IsCompatibleStyle(Style, RequiredStyleClass))
		{
			const FName FallbackTag = GetDefaultStyleTag(Skin);
			Style = FallbackTag != NAME_None ? Skin->FindStyle(FallbackTag) : NULL;
		}
		ResolvedStyle = IsCompatibleStyle(Style, RequiredStyleClass) ? Style : NULL;
	}
	bChanged = Previous != ResolvedStyle;
	return ResolvedStyle;
}

UBOOL UUIObject::HasManagedStyle() const
{
	return (PrivateFlags & PRIVATE_ManagedStyle) != 0;
}

UBOOL UUIObject::ResolveStyles(UBOOL bClearExistingValue, FName StyleResolverTag, UProperty* SourceProperty)
{
	UUISkin* ActiveSkin = GetScene()->SceneClient->ActiveSkin;
	FStylePropertyMap Styles;
	CollectStyleProperties(*this, StyleResolverTag, SourceProperty, Styles);

	const UBOOL bManagedStyle = HasManagedStyle();
	if (bClearExistingValue && !bManagedStyle)
	{
		for (FStylePropertyMap::TIterator It(Styles); It; ++It)
		{
			It.Value()->ResolvedStyle = NULL;
		}
	}

	UBOOL bResolved = FALSE;
	TLookupMap<FName> StyleNames;
	Styles.GetKeys(StyleNames);
	for (INT KeyIndex = 0; KeyIndex < StyleNames.Num(); ++KeyIndex)
	{
		const FName StyleName = StyleNames(KeyIndex);
		TArray<FUIStyleReference*> References;
		Styles.MultiFind(StyleName, References);
		for (INT Index = References.Num() - 1; Index >= 0; --Index)
		{
			UBOOL bChanged = FALSE;
			UUIStyle* Style = References(Index)->GetResolvedStyle(bManagedStyle ? NULL : ActiveSkin, bChanged);
			OnStyleResolved(Style, StyleName, References.Num() - 1 - Index, bChanged);
			bResolved = TRUE;
		}
	}

	const FName PropertyName = SourceProperty ? SourceProperty->GetFName() : NAME_None;
	for (INT Index = 0; Index < StyleSubscribers.Num(); ++Index)
	{
		const TScriptInterface<IUIStyleResolver>& Subscriber = StyleSubscribers(Index);
		if (Subscriber)
		{
			bResolved |= Subscriber->NotifyResolveStyle(ActiveSkin, bClearExistingValue, NULL, PropertyName);
		}
	}
	return bResolved;
}

void UUIObject::SetStyleDirtiness(UBOOL bDirty, UUIState* State)
{
	FStylePropertyMap Styles;
	CollectStyleProperties(*this, NAME_None, NULL, Styles);
	State = State ? State : GetCurrentState(INDEX_NONE);
	for (FStylePropertyMap::TIterator It(Styles); It; ++It)
	{
		check(It.Value()->ResolvedStyle);
		UUIStyle_Data* Data = It.Value()->ResolvedStyle->GetStyleForState(State);
		check(Data);
		Data->SetDirtiness(bDirty);
	}
}

void UUIObject::OnStyleResolved(UUIStyle*, const FName&, INT, UBOOL)
{
}

UBOOL UUIObject::AddDockingNodes(TArray<FUIDockingNode>& Stack)
{
	UBOOL bValid = TRUE;
	for (INT FaceIndex = 0; FaceIndex < UIFACE_MAX; ++FaceIndex)
	{
		if (!AddDockingNode(Stack, static_cast<EUIWidgetFace>(FaceIndex)))
		{
			bValid = FALSE;
		}
		DockTargets.bResolved[FaceIndex] = FALSE;
	}
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		if (Children(Index)->AddDockingNodes(Stack))
		{
			bValid = FALSE;
		}
	}
	return bValid;
}

UBOOL UUIObject::AddDockingNode(TArray<FUIDockingNode>& Stack, EUIWidgetFace Face)
{
	for (INT Index = 0; Index < Stack.Num(); ++Index)
	{
		if (Stack(Index).Widget == this && Stack(Index).Face == Face)
		{
			return TRUE;
		}
	}

	if (DockTargets.bLinking[Face])
	{
		if (GIsGame)
		{
			UUIScene* Scene = GetScene();
			Scene->ProcessEvent(Scene->FindFunctionChecked(ENGINE_LogDockingStack), NULL);
		}
		return FALSE;
	}

	DockTargets.bLinking[Face] = TRUE;
	UBOOL bValid = TRUE;
	UUIObject* Target = DockTargets.TargetWidget[Face];
	if (Target && Target != DockTargets.OwnerWidget)
	{
		bValid = Target->AddDockingNode(Stack, static_cast<EUIWidgetFace>(DockTargets.TargetFace[Face]));
	}
	else if (DockTargets.TargetFace[Face] >= UIFACE_MAX)
	{
		if (Face == UIFACE_Right)
		{
			bValid = AddDockingNode(Stack, UIFACE_Left);
		}
		else if (Face == UIFACE_Bottom)
		{
			bValid = AddDockingNode(Stack, UIFACE_Top);
		}
		else
		{
			const EUIWidgetFace Opposite = Face == UIFACE_Left ? UIFACE_Right : UIFACE_Bottom;
			if (DockTargets.TargetFace[Opposite] < UIFACE_MAX)
			{
				bValid = AddDockingNode(Stack, Opposite);
			}
		}
	}
	Stack.AddItem(FUIDockingNode{ this, Face });
	DockTargets.bLinking[Face] = FALSE;
	return bValid;
}

namespace UE3::RetailEngine
{
void ResolveDockingFace(UUIObject& Widget, EUIWidgetFace Face);
}

UUIToolTip* UUIObject::GetToolTip()
{
	UUIToolTip* ToolTipWidget = NULL;
	if (__OnQueryToolTip__Delegate.IsCallable(this))
	{
		struct
		{
			UUIObject* Sender;
			UUIToolTip* CustomToolTip;
			UBOOL ReturnValue;
		} Params = { this, NULL, FALSE };
		ProcessDelegate(ENGINE_OnQueryToolTip, &__OnQueryToolTip__Delegate, &Params);
		ToolTipWidget = Params.CustomToolTip;
		if (!Params.ReturnValue)
		{
			return ToolTipWidget;
		}
	}

	if (ToolTip.MarkupString.Len() == 0)
	{
		return Owner ? Owner->GetToolTip() : ToolTipWidget;
	}
	if (!ToolTipWidget)
	{
		if (UUIScene* Scene = GetScene())
		{
			ToolTipWidget = Scene->GetDefaultToolTip();
		}
	}
	if (ToolTipWidget)
	{
		ToolTipWidget = ToolTipWidget->ActivateToolTip(ToolTipWidget);
		if (ToolTipWidget)
		{
			ToolTipWidget->SetToolTipBinding(ToolTip);
		}
	}
	return ToolTipWidget;
}

void UUIObject::ResolveFacePosition(EUIWidgetFace Face)
{
	UE3::RetailEngine::ResolveDockingFace(*this, Face);
}

UBOOL FUIDataStoreBinding::ResolveMarkup(const TScriptInterface<IUIDataStoreSubscriber>& InSubscriber)
{
	if (ResolvedDataStore && Subscriber.GetInterface())
	{
		ResolvedDataStore->eventSubscriberDetached(Subscriber);
	}
	Subscriber = InSubscriber;

	UUIScreenObject* Widget = Cast<UUIScreenObject>(Subscriber.GetObject());
	if (!Subscriber.GetInterface() || !Widget || !MarkupString.Len())
	{
		return FALSE;
	}
	FUIStringParser Parser;
	Parser.ScanString(MarkupString);
	const TIndirectArray<FTextChunk>& Chunks = *Parser.GetTextChunks();
	FString StoreName, FieldName;
	if (Chunks.Num() != 1 || !Chunks(0).GetDataStoreMarkup(StoreName, FieldName))
	{
		return FALSE;
	}

	UUIScene* Scene = Widget->GetScene();
	ResolvedDataStore = Scene ? Scene->FindDataStore(FName(*StoreName)) : NULL;
	if (!ResolvedDataStore)
	{
		return FALSE;
	}
	DataStoreName = FName(*StoreName);
	DataStoreField = FName(*FieldName);
	ResolvedDataStore->eventSubscriberAttached(Subscriber);
	return TRUE;
}

UBOOL FUIDataStoreBinding::ClearDataBinding()
{
	const UBOOL bWasBound = Subscriber.GetInterface() != NULL || ResolvedDataStore != NULL;
	if (ResolvedDataStore && Subscriber.GetInterface())
	{
		ResolvedDataStore->eventSubscriberDetached(Subscriber);
	}
	ResolvedDataStore = NULL;
	return bWasBound;
}

void UUIObject::SetDefaultDataStoreBinding(const FString& MarkupText, INT BindingIndex)
{
	FUIDataStoreBinding* Binding = BindingIndex == TOOLTIP_BINDING_INDEX ? &ToolTip
		: (BindingIndex == CONTEXTMENU_BINDING_INDEX ? &ContextMenuData : NULL);
	if (Binding && Binding->MarkupString != MarkupText)
	{
		Modify(FALSE);
		Binding->MarkupString = MarkupText;
		RefreshDefaultDataStoreBinding(BindingIndex);
	}
}

UBOOL FUIDataStoreBinding::GetBindingValue(FUIProviderFieldValue& OutValue) const
{
	return ResolvedDataStore && DataStoreField != NAME_None &&
		ResolvedDataStore->GetDataStoreValue(DataStoreField.ToString(), OutValue);
}

UBOOL FUIDataStoreBinding::SetBindingValue(const FUIProviderFieldValue& Value) const
{
	return ResolvedDataStore && DataStoreField != NAME_None &&
		ResolvedDataStore->SetDataStoreValue(DataStoreField.ToString(), Value);
}

FString UUIObject::GetDefaultDataStoreBinding(INT BindingIndex) const
{
	if (BindingIndex == TOOLTIP_BINDING_INDEX)
	{
		return ToolTip.MarkupString;
	}
	return BindingIndex == CONTEXTMENU_BINDING_INDEX ? FString(ContextMenuData.MarkupString) : FString();
}

UBOOL UUIObject::RefreshDefaultDataStoreBinding(INT BindingIndex)
{
	if (IsA(UUIPrefab::StaticClass()) || IsAPrefabArchetype())
	{
		return FALSE;
	}
	IUIDataStoreSubscriber* Interface = static_cast<IUIDataStoreSubscriber*>(
		GetInterfaceAddress(UUIDataStoreSubscriber::StaticClass()));
	if (!Interface)
	{
		return FALSE;
	}
	TScriptInterface<IUIDataStoreSubscriber> Subscriber;
	Subscriber.SetObject(this);
	Subscriber.SetInterface(Interface);
	if (BindingIndex == TOOLTIP_BINDING_INDEX)
	{
		return ToolTip.ResolveMarkup(Subscriber);
	}
	return BindingIndex == CONTEXTMENU_BINDING_INDEX && ContextMenuData.ResolveMarkup(Subscriber);
}

void UUIObject::GetDefaultBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores) const
{
	if (ToolTip.ResolvedDataStore)
	{
		OutBoundDataStores.AddUniqueItem(ToolTip.ResolvedDataStore);
	}
	if (ContextMenuData.ResolvedDataStore)
	{
		OutBoundDataStores.AddUniqueItem(ContextMenuData.ResolvedDataStore);
	}
}

void UUIObject::GetDataStoreBindings(TArray<FUIDataStoreBinding*>& OutBindings, FName PropertyName)
{
	const UScriptStruct* BindingStruct = FindObject<UScriptStruct>(UUIRoot::StaticClass(), TEXT("UIDataStoreBinding"));
	if (!BindingStruct)
	{
		return;
	}
	for (UProperty* Property = GetClass()->PropertyLink; Property; Property = Property->PropertyLinkNext)
	{
		if (PropertyName != NAME_None && Property->GetFName() != PropertyName)
		{
			continue;
		}
		UArrayProperty* ArrayProperty = Cast<UArrayProperty>(Property);
		UStructProperty* BindingProperty = Cast<UStructProperty>(ArrayProperty ? ArrayProperty->Inner : Property);
		if (!BindingProperty || !BindingProperty->Struct->IsChildOf(BindingStruct))
		{
			continue;
		}

		BYTE* Value = reinterpret_cast<BYTE*>(this) + Property->Offset;
		INT Count = Property->ArrayDim;
		if (ArrayProperty)
		{
			FScriptArray& Array = *reinterpret_cast<FScriptArray*>(Value);
			Value = static_cast<BYTE*>(Array.GetData());
			Count = Array.Num();
		}
		for (INT Index = 0; Index < Count; ++Index)
		{
			OutBindings.AddItem(reinterpret_cast<FUIDataStoreBinding*>(Value + Index * BindingProperty->ElementSize));
		}
	}
}

void UUIObject::NotifyValueChanged(INT PlayerIndex, INT)
{
	if (__OnValueChanged__Delegate.IsCallable(this))
	{
		struct
		{
			UUIObject* Sender;
			INT PlayerIndex;
		} Parms = { this, PlayerIndex == INDEX_NONE ? GetBestPlayerIndex() : PlayerIndex };
		ProcessDelegate(ENGINE_OnValueChanged, &__OnValueChanged__Delegate, &Parms);
	}
}

void UUIObject::InitializeWidgetID()
{
	if (!WidgetID.IsValid() && !IsTemplate())
	{
		MarkPackageDirty(TRUE);
		WidgetID = appCreateGuid();
	}
}

void UUIObject::Created(UUIScreenObject* CreatorContainer)
{
	InitializeWidgetID();
	if (WidgetTag == NAME_None)
	{
		WidgetTag = GetFName();
	}
	Super::Created(CreatorContainer);
	if (__OnCreate__Delegate.IsCallable(this))
	{
		struct
		{
			UUIObject* CreatedWidget;
			UUIScreenObject* CreatorContainer;
		} Parms = { this, CreatorContainer };
		ProcessDelegate(ENGINE_OnCreate, &__OnCreate__Delegate, &Parms);
	}
}

void UUIObject::InitializeWidgetComponents()
{
}

FString UUIObject::GetDefaultDataStoreBindingMarkup(const FString&) const
{
	return FString();
}

void UUIObject::Initialize(UUIScene* InOwnerScene, UUIObject* InOwner)
{
	DockTargets.OwnerWidget = this;
	InitializeWidgetID();
	OwnerScene = InOwnerScene;
	Owner = InOwner;
	if (!IsInitialized())
	{
		InitializeWidgetComponents();
		InitializeDefaultStates();
		Super::Initialize(InOwnerScene, InOwner);
		bInitialized = TRUE;
		if (!IsAPrefabArchetype() && !IsA(UUIPrefab::StaticClass()))
		{
			const FString DefaultBinding = GetDefaultDataStoreBindingMarkup(TEXT("ContextMenuItems"));
			const INT PrefixLength = Max(DefaultBinding.InStr(TEXT("."), TRUE), 0);
			if (ContextMenuData.MarkupString.Len() == 0 ||
				appStrncmp(*ContextMenuData.MarkupString, *DefaultBinding, PrefixLength) != 0)
			{
				ContextMenuData.MarkupString = DefaultBinding;
			}
		}
	}

	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		UUIObject* Child = Children(Index);
		Child->PreInitialize();
		if (PlayerInputMask != MAXBYTE)
		{
			struct
			{
				BYTE Mask;
				UBOOL bRecurse;
			} Parms = { PlayerInputMask, TRUE };
			Child->ProcessEvent(Child->FindFunctionChecked(ENGINE_SetInputMask), &Parms);
		}
		Child->Initialize(OwnerScene, this);
		Child->eventPostInitialize();
	}
}

UUIScreenObject* UUIObject::GetParent()
{
	if (Owner)
	{
		return Owner;
	}
	return OwnerScene;
}

UBOOL UUIObject::CanAcceptFocus(INT PlayerIndex)
{
	const INT PRIVATE_NotFocusable = 0x04;
	return !(PrivateFlags & PRIVATE_NotFocusable) && Super::CanAcceptFocus(PlayerIndex);
}

const UUIScene* UUIObject::GetScene() const
{
	return OwnerScene;
}

FName UUIObject::GetWidgetTag() const
{
	return WidgetTag;
}

FString UUIObject::GetWidgetPathName()
{
	FString Path;
	if (UUIScreenObject* Parent = GetParent())
	{
		Path = Parent->GetWidgetPathName() + TEXT(".");
	}
	Path += WidgetTag.ToString();
	return Path;
}

UUIScene* UUIObject::GetScene()
{
	return OwnerScene;
}

UBOOL UUIObject::ActivateState(UUIState* State, INT PlayerIndex)
{
	const UUIState* PreviousState = GetCurrentState(INDEX_NONE);
	const UBOOL bActivated = Super::ActivateState(State, PlayerIndex);
	if (bActivated && (StateStack.Num() == 0 || PreviousState != GetCurrentState(INDEX_NONE)))
	{
		ResolveStyles(FALSE, NAME_None, NULL);
	}
	return bActivated;
}

UBOOL UUIObject::DeactivateState(UUIState* State, INT PlayerIndex)
{
	const UUIState* PreviousState = GetCurrentState(INDEX_NONE);
	const UBOOL bDeactivated = Super::DeactivateState(State, PlayerIndex);
	if (bDeactivated && (StateStack.Num() == 0 || PreviousState != GetCurrentState(INDEX_NONE)))
	{
		ResolveStyles(FALSE, NAME_None, NULL);
	}
	return bDeactivated;
}
#endif
