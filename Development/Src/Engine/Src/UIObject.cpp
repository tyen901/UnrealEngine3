#include "EnginePrivate.h"
#include "UIComponent.h"
#include "UIContextMenu.h"
#include "UIObject.h"
#include "UIScene.h"
#include "EngineUIPrivateClasses.h"
#include "UISkin.h"
#include "UIState.h"
#include "UIStyle.h"
#include "UIToolTip.h"
#include "UnUIMarkupResolver.h"
#include "UnCoreNative.h"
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
IMPLEMENT_CLASS(UCustomPropertyItemHandler)

static_assert(sizeof(UUIStyleResolver) == 0x3c);
static_assert(sizeof(UCustomPropertyItemHandler) == 0x3c);
static_assert(sizeof(IUIStyleResolver) == 0x4);
static_assert(offsetof(UUIObject, PrivateFlags) == 0x2ac);
static_assert(offsetof(FUIStyleReference, ResolvedStyle) == 0x1c);

namespace UE3::RetailEngine
{
UClass* StaticClassUIStyleResolver()
{
	return UUIStyleResolver::StaticClass();
}

UClass* StaticClassCustomPropertyItemHandler()
{
	return UCustomPropertyItemHandler::StaticClass();
}
}

namespace
{
enum EUIWidgetPrivateFlag
{
	PRIVATE_NotFocusable = 0x004,
	PRIVATE_ManagedStyle = 0x020,
	PRIVATE_PropagateEnabledState = 0x400,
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

void CollectStyleProperties(UObject& Object, FName StyleResolverTag, UProperty* SourceProperty,
	FStylePropertyMap& OutStyles)
{
	static const FName StyleStructName(TEXT("UIStyleReference"));
	static const FName PrimaryStyleName(TEXT("PrimaryStyle"));
	IUIStyleResolver* Resolver = static_cast<IUIStyleResolver*>(
		Object.GetInterfaceAddress(UUIStyleResolver::StaticClass()));
	const UUIObject* Widget = Cast<UUIObject>(&Object);
	const FName ResolverTag = Resolver ? Resolver->GetStyleResolverTag() : NAME_None;
	const FName SourceTag = GetStylePropertyTag(StyleResolverTag, SourceProperty);
	for (TFieldIterator<UProperty> Field(Object.GetClass()); Field; ++Field)
	{
		UProperty* Property = *Field;
		if (Property->HasAnyPropertyFlags(CPF_Native | CPF_Deprecated))
		{
			continue;
		}
		UArrayProperty* ArrayProperty = Cast<UArrayProperty>(Property);
		UStructProperty* StyleProperty = Cast<UStructProperty>(ArrayProperty ? ArrayProperty->Inner : Property);
		if (!StyleProperty || StyleProperty->Struct->GetFName() != StyleStructName ||
			(Widget && !Widget->bSupportsPrimaryStyle && StyleProperty->GetFName() == PrimaryStyleName))
		{
			continue;
		}
		if (SourceProperty && (SourceTag == NAME_None || GetStylePropertyTag(ResolverTag, StyleProperty) != SourceTag))
		{
			continue;
		}

		const FName Key = ResolverTag != NAME_None ? ResolverTag
			: (StyleResolverTag != NAME_None ? StyleResolverTag : StyleProperty->GetFName());
		BYTE* Value = reinterpret_cast<BYTE*>(&Object) + Property->Offset;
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

UBOOL UUIObject::SetWidgetStyle(UUIStyle* Style, FName ResolverTag, INT StyleIndex)
{
	if (Style && !Style->StyleID.IsValid())
		return FALSE;

	const UBOOL bManaged = HasManagedStyle();
	UBOOL bChanged = FALSE;
	for (INT ObjectIndex = INDEX_NONE; ObjectIndex < StyleSubscribers.Num(); ++ObjectIndex)
	{
		UObject* Source = ObjectIndex == INDEX_NONE ? this : StyleSubscribers(ObjectIndex).GetObject();
		if (!Source)
			continue;
		FStylePropertyMap Properties;
		CollectStyleProperties(*Source, NAME_None, NULL, Properties);
		TArray<FUIStyleReference*> References;
		Properties.MultiFind(ResolverTag, References);
		for (INT Index = References.Num() - 1; Index >= 0; --Index)
		{
			if (StyleIndex != INDEX_NONE && References.Num() - 1 - Index != StyleIndex)
				continue;
			FUIStyleReference& Ref = *References(Index);
			if (Style && !IsCompatibleStyle(Style, Ref.RequiredStyleClass))
				continue;
			// A managed style belongs to the parent. Cache its resolved object but not its ID.
			if (!Style && !Ref.AssignedStyleID.IsValid())
				continue;
			const FGuid Id = Style && !bManaged && !Ref.IsDefaultStyle(Style) ? Style->StyleID : FGuid(0, 0, 0, 0);
			if (Ref.ResolvedStyle != Style || Ref.AssignedStyleID != Id)
			{
				if (Style && !bManaged)
					Source->Modify();
				Ref.ResolvedStyle = Style;
				Ref.AssignedStyleID = Id;
				bChanged = TRUE;
			}
		}
	}
	return bChanged;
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

UBOOL UUIObject::IsMouseButton(FName Key)
{
	return Key == KEY_LeftMouseButton || Key == KEY_MiddleMouseButton || Key == KEY_RightMouseButton;
}

UUIContextMenu* UUIObject::FindContextMenu(INT PlayerIndex)
{
	UUIContextMenu* Menu = NULL;
	if (__OnOpenContextMenu__Delegate.IsCallable(this))
	{
		struct
		{
			UUIObject* Sender;
			INT PlayerIndex;
			UUIContextMenu* CustomContextMenu;
			UBOOL ReturnValue;
		} Params = { this, PlayerIndex, NULL, FALSE };
		ProcessDelegate(ENGINE_OnOpenContextMenu, &__OnOpenContextMenu__Delegate, &Params);
		if (!Params.ReturnValue)
		{
			return NULL;
		}
		Menu = Params.CustomContextMenu;
	}

	if (!Menu && ContextMenuData.ResolvedDataStore)
	{
		FUIProviderFieldValue Value;
		if (ContextMenuData.GetBindingValue(Value) && Value.ArrayValue.Num() > 0)
		{
			Menu = GetScene()->GetDefaultContextMenu();
		}
	}

	if (Menu)
	{
		Menu->DataSource = ContextMenuData;
		if (Menu->RefreshListData(TRUE) && Menu->GetItemCount() > 0)
		{
			return Menu;
		}
	}
	return Owner ? Owner->FindContextMenu(PlayerIndex) : NULL;
}

UBOOL UUIObject::ProcessInputKey(const FSubscribedInputEventParameters& EventParms)
{
	static const FName ShowContextMenu(TEXT("ShowContextMenu"));
	if (EventParms.EventType == IE_Released && EventParms.InputAliasName == ShowContextMenu && GetScene())
	{
		if (UUIContextMenu* Menu = FindContextMenu(EventParms.PlayerIndex))
		{
			Menu->InvokingWidget = this;
			if (!Menu->Open(EventParms.PlayerIndex))
			{
				Menu->InvokingWidget = NULL;
			}
			return TRUE;
		}
	}
	return Super::ProcessInputKey(EventParms);
}

UUIScreenObject* UUIObject::GetParent()
{
	if (Owner)
	{
		return Owner;
	}
	return OwnerScene;
}

UBOOL UUIObject::ConditionalPropagateEnabledState(INT PlayerIndex, UBOOL bForce)
{
	return (bForce || (PrivateFlags & PRIVATE_PropagateEnabledState))
		&& PropagateEnabledStateToChildren(PlayerIndex);
}

UBOOL UUIObject::CanAcceptFocus(INT PlayerIndex)
{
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
void UUIObject::SetActiveCursorUpdate(UBOOL bEnable)
{
	bEnableActiveCursorUpdates = bEnable != FALSE;
}

void UUIObject::SetPrivateBehavior(INT Behavior, UBOOL bValue, UBOOL bRecurse)
{
	if (bValue)
	{
		PrivateFlags |= Behavior;
	}
	else
	{
		PrivateFlags &= ~Behavior;
	}
	if (Behavior & 0x04)
	{
		RebuildKeyboardNavigation();
	}
	if (bRecurse)
	{
		for (INT Index = 0; Index < Children.Num(); ++Index)
		{
			Children(Index)->SetPrivateBehavior(Behavior, bValue, TRUE);
		}
	}
}

namespace
{
struct FWidgetNavigationBounds
{
	UUIObject* Widget;
	FVector MinCorner;
	FVector MaxCorner;

	explicit FWidgetNavigationBounds(UUIObject* InWidget) : Widget(InWidget)
	{
		Widget->GetPositionExtents(MinCorner.X, MaxCorner.X, MinCorner.Y, MaxCorner.Y, TRUE);
		MinCorner.Z = MaxCorner.Z = Widget->ZDepth;
	}

	void GetFaceSegment(EUIWidgetFace Face, FVector& Start, FVector& End) const
	{
		Start = MinCorner;
		End = MaxCorner;
		switch (Face)
		{
		case UIFACE_Left: End.X = Start.X; break;
		case UIFACE_Top: End.Y = Start.Y; break;
		case UIFACE_Right: Start.X = End.X; break;
		case UIFACE_Bottom: Start.Y = End.Y; break;
		default: break;
		}
	}

	UBOOL IsOutsideFace(const FWidgetNavigationBounds& Candidate, EUIWidgetFace Face) const
	{
		switch (Face)
		{
		case UIFACE_Left: return MinCorner.X >= Candidate.MaxCorner.X;
		case UIFACE_Top: return MinCorner.Y >= Candidate.MaxCorner.Y;
		case UIFACE_Right: return Candidate.MinCorner.X >= MaxCorner.X;
		case UIFACE_Bottom: return Candidate.MinCorner.Y >= MaxCorner.Y;
		default: return FALSE;
		}
	}
};
}

void UUIObject::RebuildDirectionalNavigation()
{
	UUIScreenObject* Parent = GetParent();
	if (!Parent || !CanAcceptFocus(0))
	{
		return;
	}
	INT FaceIndex = 0;
	for (; FaceIndex < UIFACE_MAX; ++FaceIndex)
	{
		if (!NavigationTargets.ForcedNavigationTarget[FaceIndex])
		{
			break;
		}
	}
	if (FaceIndex == UIFACE_MAX)
	{
		return;
	}

	const FWidgetNavigationBounds Source(this);
	const TArray<UUIObject*> Siblings = Parent->GetChildren(FALSE, NULL);
	TArray<FWidgetNavigationBounds> Candidates;
	for (INT Index = 0; Index < Siblings.Num(); ++Index)
	{
		UUIObject* Candidate = Siblings(Index);
		if (Candidate != this && Candidate->CanAcceptFocus(0))
		{
			Candidates.AddItem(FWidgetNavigationBounds(Candidate));
		}
	}

	for (INT Index = 0; Index < UIFACE_MAX; ++Index)
	{
		const EUIWidgetFace Face = static_cast<EUIWidgetFace>(Index);
		const EUIWidgetFace Opposite = static_cast<EUIWidgetFace>((Index + 2) % UIFACE_MAX);
		FVector SourceStart, SourceEnd;
		Source.GetFaceSegment(Face, SourceStart, SourceEnd);
		UUIObject* Best = NULL;
		FLOAT BestDistance = FLT_MAX;
		for (INT CandidateIndex = 0; CandidateIndex < Candidates.Num(); ++CandidateIndex)
		{
			const FWidgetNavigationBounds& Candidate = Candidates(CandidateIndex);
			if (Source.IsOutsideFace(Candidate, Face))
			{
				FVector CandidateStart, CandidateEnd, NearestSource, NearestCandidate;
				Candidate.GetFaceSegment(Opposite, CandidateStart, CandidateEnd);
				SegmentDistToSegment(SourceStart, SourceEnd, CandidateStart, CandidateEnd, NearestSource, NearestCandidate);
				const FLOAT Distance = (NearestCandidate - NearestSource).Size();
				if (Distance < BestDistance)
				{
					BestDistance = Distance;
					Best = Candidate.Widget;
				}
			}
		}
		SetAutomaticNavigationTarget(Face, Best);
	}
}

UBOOL UUIObject::SetAutomaticNavigationTarget(EUIWidgetFace Face, UUIObject* Target)
{
	if (Face >= UIFACE_MAX || (Target && (Target->PrivateFlags & PRIVATE_NotFocusable))
		|| NavigationTargets.NavigationTarget[Face] == Target)
	{
		return FALSE;
	}
	NavigationTargets.NavigationTarget[Face] = Target;
	return TRUE;
}

UBOOL UUIObject::SetNavigationTarget(EUIWidgetFace Face, UUIObject* Target)
{
	if (!SetAutomaticNavigationTarget(Face, Target))
	{
		return FALSE;
	}
	RequestSceneUpdate(FALSE, FALSE, TRUE, FALSE);
	return TRUE;
}

UBOOL UUIObject::SetForcedNavigationTarget(EUIWidgetFace Face, UUIObject* Target, UBOOL bNullOverride)
{
	if (Face >= UIFACE_MAX)
	{
		return FALSE;
	}
	const BYTE bEffectiveNullOverride = !Target && bNullOverride;
	if (NavigationTargets.ForcedNavigationTarget[Face] == Target
		&& NavigationTargets.bNullOverride[Face] == bEffectiveNullOverride)
	{
		return FALSE;
	}
	NavigationTargets.ForcedNavigationTarget[Face] = Target;
	NavigationTargets.bNullOverride[Face] = bEffectiveNullOverride;
	RequestSceneUpdate(FALSE, FALSE, TRUE, FALSE);
	return TRUE;
}

void UUIObject::NotifyRemovedChild(UUIScreenObject* WidgetOwner, UUIObject* OldChild,
	const TArray<UUIObject*>* ExclusionSet)
{
	Super::NotifyRemovedChild(WidgetOwner, OldChild, ExclusionSet);
	if (UUIScreenObject* Parent = GetParent())
	{
		Parent->NotifyRemovedChild(WidgetOwner, OldChild, ExclusionSet);
	}
}

void UUIObject::NotifyRemovedFromParent(UUIScreenObject* WidgetOwner, TArray<UUIObject*>* ExclusionSet)
{
	TArray<IUIDataStoreSubscriber*> Subscribers;
	UClass* SubscriberClass = UUIDataStoreSubscriber::StaticClass();
	if (IUIDataStoreSubscriber* Subscriber = static_cast<IUIDataStoreSubscriber*>(GetInterfaceAddress(SubscriberClass)))
	{
		Subscribers.AddItem(Subscriber);
	}
	TArray<UUIObject*> Descendants = GetChildren(TRUE, NULL);
	if (ExclusionSet)
	{
		for (INT Index = 0; Index < Descendants.Num(); ++Index)
		{
			ExclusionSet->AddUniqueItem(Descendants(Index));
		}
	}
	else
	{
		ExclusionSet = &Descendants;
	}
	ExclusionSet->AddUniqueItem(this);

	for (INT Index = 0; Index < Descendants.Num(); ++Index)
	{
		UUIObject* Child = Descendants(Index);
		if (Child != this)
		{
			if (IUIDataStoreSubscriber* Subscriber = static_cast<IUIDataStoreSubscriber*>(
				Child->GetInterfaceAddress(SubscriberClass)))
			{
				Subscribers.AddItem(Subscriber);
			}
			Child->Modify(FALSE);
			Child->OwnerScene = NULL;
			NotifyRemovedChild(Child->Owner, Child, ExclusionSet);
		}
	}
	ProcessEvent(FindFunctionChecked(ENGINE_RemovedFromParent), &WidgetOwner);
	for (INT Index = 0; Index < Subscribers.Num(); ++Index)
	{
		Subscribers(Index)->ClearBoundDataStores();
	}
	if (EventProvider && !ExclusionSet->ContainsItem(Owner))
	{
		EventProvider->DetachEventContainer();
	}
}

UBOOL UUIObject::IsDockedTo(const UUIScreenObject* Target, EUIWidgetFace SourceFace, EUIWidgetFace TargetFace) const
{
	if (!Target)
	{
		return FALSE;
	}
	const UUIObject* DockTarget = Target == GetScene() ? DockTargets.OwnerWidget : (Target->IsA(UUIObject::StaticClass()) ? static_cast<const UUIObject*>(Target) : NULL);
	if (!DockTarget)
	{
		return FALSE;
	}
	if (SourceFace < UIFACE_MAX)
	{
		return DockTargets.TargetFace[SourceFace] < UIFACE_MAX && DockTargets.TargetWidget[SourceFace] == DockTarget
			&& (TargetFace == UIFACE_MAX || DockTargets.TargetFace[SourceFace] == TargetFace);
	}
	for (INT Face = 0; Face < UIFACE_MAX; ++Face)
	{
		if (DockTargets.TargetFace[Face] < UIFACE_MAX && DockTargets.TargetWidget[Face] == DockTarget)
		{
			return TRUE;
		}
	}
	return FALSE;
}

UBOOL UUIObject::HasTransform(UBOOL bIncludeParentTransforms) const
{
	return Rotation.TransformMatrix != FMatrix::Identity || ZDepth != 0.f
		|| (bIncludeParentTransforms && Owner && Owner->HasTransform(TRUE));
}

void UUIObject::RotateWidget(const FRotator& NewRotation, UBOOL bAccumulateRotation)
{
	Rotation.Rotation = bAccumulateRotation ? Rotation.Rotation + NewRotation : NewRotation;
	UpdateWidgetRenderTransform();
}

void UUIObject::execSetDefaultDataBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR(MarkupText);
	P_GET_INT(BindingIndex);
	P_FINISH;
	SetDefaultDataStoreBinding(MarkupText, BindingIndex);
}

void UUIObject::execGetDefaultDataBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(BindingIndex);
	P_FINISH;
	*static_cast<FString*>(Result) = GetDefaultDataStoreBinding(BindingIndex);
}

void UUIObject::execResolveDefaultDataBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(BindingIndex);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = RefreshDefaultDataStoreBinding(BindingIndex);
}

void UUIObject::execGetDefaultDataStores(FFrame& Stack, RESULT_DECL)
{
	P_GET_TARRAY_REF(UUIDataStore*, BoundStores);
	P_FINISH;
	GetDefaultBoundDataStores(BoundStores);
}

void UUIObject::execClearDefaultDataBinding(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(BindingIndex);
	P_FINISH;
	if (BindingIndex == TOOLTIP_BINDING_INDEX)
	{
		ToolTip.ClearDataBinding();
	}
	else if (BindingIndex == CONTEXTMENU_BINDING_INDEX)
	{
		ContextMenuData.ClearDataBinding();
	}
}

void UUIObject::execGenerateSceneDataStoreMarkup(FFrame& Stack, RESULT_DECL)
{
	P_GET_STR_OPTX(Group, TEXT("ContextMenuItems"));
	P_FINISH;
	*static_cast<FString*>(Result) = GetDefaultDataStoreBindingMarkup(Group);
}

void UUIObject::execGetToolTipValue(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	FUIProviderFieldValue Value;
	if ((ToolTip.ResolvedDataStore || RefreshDefaultDataStoreBinding(TOOLTIP_BINDING_INDEX))
		&& ToolTip.GetBindingValue(Value))
	{
		*static_cast<FString*>(Result) = Value.StringValue;
	}
	else
	{
		static_cast<FString*>(Result)->Empty();
	}
}

void UUIObject::execHasTransform(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bParents, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = HasTransform(bParents);
}

void UUIObject::execSetAnchorPosition(FFrame& Stack, RESULT_DECL)
{
	P_GET_VECTOR(Anchor);
	P_GET_BYTE_OPTX(InputType, EVALPOS_PixelViewport);
	P_FINISH;
	SetAnchorPosition(Anchor, static_cast<EPositionEvalType>(InputType));
}

void UUIObject::execRotateWidget(FFrame& Stack, RESULT_DECL)
{
	P_GET_ROTATOR(NewRotation);
	P_GET_UBOOL_OPTX(bAccumulate, FALSE);
	P_FINISH;
	RotateWidget(NewRotation, bAccumulate);
}

void UUIObject::execUpdateRotationMatrix(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	UpdateWidgetRenderTransform();
}

void UUIObject::execGetAnchorPosition(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bRelative, FALSE);
	P_GET_UBOOL_OPTX(bPixelSpace, FALSE);
	P_FINISH;
	*static_cast<FVector*>(Result) = GetAnchorPosition(bRelative, bPixelSpace);
}

void UUIObject::execGenerateTransformMatrix(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bParents, FALSE);
	P_FINISH;
	*static_cast<FMatrix*>(Result) = bParents ? GetRenderTransform() : GetLocalRenderTransform();
}

void UUIObject::execGetRotationMatrix(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL_OPTX(bParents, FALSE);
	P_FINISH;
	*static_cast<FMatrix*>(Result) = GetRotationMatrix(bParents);
}

void UUIObject::execNotifyValueChanged(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_GET_INT_OPTX(Flags, 0);
	P_FINISH;
	NotifyValueChanged(PlayerIndex, Flags);
}

void UUIObject::execIsContainedBy(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIObject, Widget);
	P_FINISH;
	UBOOL bResult = FALSE;
	for (const UUIObject* Parent = Owner; Parent; Parent = Parent->Owner)
	{
		if (Parent == Widget)
		{
			bResult = TRUE;
			break;
		}
	}
	*static_cast<UBOOL*>(Result) = bResult;
}

void UUIObject::execSetDockTarget(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(SourceFace);
	P_GET_OBJECT(UUIScreenObject, Target);
	P_GET_BYTE(TargetFace);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetDockTarget(static_cast<EUIWidgetFace>(SourceFace), Target, static_cast<EUIWidgetFace>(TargetFace));
}

void UUIObject::execSetDockPadding(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(SourceFace);
	P_GET_FLOAT(Padding);
	P_GET_BYTE_OPTX(PaddingType, UIPADDINGEVAL_Pixels);
	P_GET_UBOOL_OPTX(bChangeType, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetDockPadding(static_cast<EUIWidgetFace>(SourceFace), Padding, static_cast<EUIDockPaddingEvalType>(PaddingType), bChangeType);
}

void UUIObject::execSetDockParameters(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(SourceFace);
	P_GET_OBJECT(UUIScreenObject, Target);
	P_GET_BYTE(TargetFace);
	P_GET_FLOAT(Padding);
	P_GET_BYTE_OPTX(PaddingType, UIPADDINGEVAL_Pixels);
	P_GET_UBOOL_OPTX(bChangeType, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetDockParameters(static_cast<EUIWidgetFace>(SourceFace), Target, static_cast<EUIWidgetFace>(TargetFace),
		Padding, static_cast<EUIDockPaddingEvalType>(PaddingType), bChangeType);
}

void UUIObject::execIsDockedTo(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIScreenObject, Target);
	P_GET_BYTE_OPTX(SourceFace, UIFACE_MAX);
	P_GET_BYTE_OPTX(TargetFace, UIFACE_MAX);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = IsDockedTo(Target,
		static_cast<EUIWidgetFace>(SourceFace), static_cast<EUIWidgetFace>(TargetFace));
}

void UUIObject::execSetNavigationTarget(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(Face);
	P_GET_OBJECT(UUIObject, Target);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetNavigationTarget(static_cast<EUIWidgetFace>(Face), Target);
}

void UUIObject::execSetForcedNavigationTarget(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(Face);
	P_GET_OBJECT(UUIObject, Target);
	P_GET_UBOOL_OPTX(bNullOverride, FALSE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetForcedNavigationTarget(static_cast<EUIWidgetFace>(Face), Target, bNullOverride);
}

void UUIObject::execCanAcceptFocus(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT_OPTX(PlayerIndex, GetBestPlayerIndex());
	P_FINISH;
	*static_cast<UBOOL*>(Result) = CanAcceptFocus(PlayerIndex);
}

void UUIObject::execIsPrivateBehaviorSet(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(Behavior);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = (PrivateFlags & Behavior) == Behavior;
}

void UUIObject::execSetPrivateBehavior(FFrame& Stack, RESULT_DECL)
{
	P_GET_INT(Behavior);
	P_GET_UBOOL(bValue);
	P_GET_UBOOL_OPTX(bRecurse, FALSE);
	P_FINISH;
	SetPrivateBehavior(Behavior, bValue, bRecurse);
}

void UUIObject::execSetActiveCursorUpdate(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL(bEnable);
	P_FINISH;
	SetActiveCursorUpdate(bEnable);
}

void UUIObject::execNeedsActiveCursorUpdates(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = bEnableActiveCursorUpdates;
}

void UUIObject::execGetPositionExtents(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT_REF(MinX);
	P_GET_FLOAT_REF(MaxX);
	P_GET_FLOAT_REF(MinY);
	P_GET_FLOAT_REF(MaxY);
	P_GET_UBOOL_OPTX(bRotated, FALSE);
	P_FINISH;
	GetPositionExtents(MinX, MaxX, MinY, MaxY, bRotated);
}

void UUIObject::execGetPositionExtent(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(Face);
	P_GET_UBOOL_OPTX(bRotated, FALSE);
	P_FINISH;
	FLOAT Edges[UIFACE_MAX];
	GetPositionExtents(Edges[UIFACE_Left], Edges[UIFACE_Right], Edges[UIFACE_Top], Edges[UIFACE_Bottom], bRotated);
	*static_cast<FLOAT*>(Result) = Face < UIFACE_MAX ? Edges[Face] : 0.f;
}

void UUIObject::execAddStyleSubscriber(FFrame& Stack, RESULT_DECL)
{
	P_GET_TINTERFACE_REF(IUIStyleResolver, Subscriber);
	P_FINISH;
	if (Subscriber)
	{
		StyleSubscribers.AddUniqueItem(Subscriber);
	}
}

void UUIObject::execRemoveStyleSubscriber(FFrame& Stack, RESULT_DECL)
{
	P_GET_TINTERFACE_REF(IUIStyleResolver, Subscriber);
	P_FINISH;
	StyleSubscribers.RemoveItem(Subscriber);
}

void UUIObject::execFindStyleSubscriberIndex(FFrame& Stack, RESULT_DECL)
{
	P_GET_TINTERFACE_REF(IUIStyleResolver, Subscriber);
	P_FINISH;
	*static_cast<INT*>(Result) = StyleSubscribers.FindItemIndex(Subscriber);
}

void UUIObject::execFindStyleSubscriberIndexById(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(StyleId);
	P_FINISH;
	INT Found = INDEX_NONE;
	for (INT Index = 0; Index < StyleSubscribers.Num(); ++Index)
	{
		if (StyleSubscribers(Index) && StyleSubscribers(Index)->GetStyleResolverTag() == StyleId)
		{
			Found = Index;
			break;
		}
	}
	*static_cast<INT*>(Result) = Found;
}

void UUIObject::execSetWidgetStyleByName(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(StyleResolverTag);
	P_GET_NAME(StyleName);
	P_FINISH;
	UUIScene* Scene = GetScene();
	UUISkin* Skin = Scene && Scene->SceneClient ? Scene->SceneClient->ActiveSkin : NULL;
	UUIStyle* Style = Skin ? Skin->FindStyle(StyleName) : NULL;
	const UBOOL bChanged = Style && SetWidgetStyle(Style, StyleResolverTag);
	if (bChanged)
		RequestSceneUpdate(FALSE, FALSE, FALSE, TRUE);
	*static_cast<UBOOL*>(Result) = bChanged;
}

void UUIObject::execTickAnim(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(DeltaTime);
	P_FINISH;
	TickAnimations(DeltaTime);
}

void UUIObject::execAnimSetOpacity(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(Value);
	P_FINISH;
	AnimSetOpacity(Value);
}

void UUIObject::execAnimSetVisibility(FFrame& Stack, RESULT_DECL)
{
	P_GET_UBOOL(bVisible);
	P_FINISH;
	AnimSetVisibility(bVisible);
}

void UUIObject::execAnimSetColor(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT(FLinearColor, Color);
	P_FINISH;
	AnimSetColor(Color);
}

void UUIObject::execAnimSetPosition(FFrame& Stack, RESULT_DECL)
{
	P_GET_VECTOR(Position);
	P_FINISH;
	AnimSetPosition(Position);
}

void UUIObject::execAnimSetRelPosition(FFrame& Stack, RESULT_DECL)
{
	P_GET_VECTOR(Position);
	P_GET_VECTOR(Initial);
	P_FINISH;
	AnimSetRelPosition(Position, Initial);
}

void UUIObject::execAnimSetRotation(FFrame& Stack, RESULT_DECL)
{
	P_GET_ROTATOR(Value);
	P_FINISH;
	AnimSetRotation(Value);
}

void UUIObject::execAnimSetScale(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(Value);
	P_FINISH;
	AnimSetScale(Value);
}

void UUIObject::execAnimSetLeft(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(Value);
	P_FINISH;
	AnimSetLeft(Value);
}

void UUIObject::execAnimSetTop(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(Value);
	P_FINISH;
	AnimSetTop(Value);
}

void UUIObject::execAnimSetRight(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(Value);
	P_FINISH;
	AnimSetRight(Value);
}

void UUIObject::execAnimSetBottom(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(Value);
	P_FINISH;
	AnimSetBottom(Value);
}

namespace
{
const Native* FindUIObjectNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIObjectexecAnimSetBottom"), static_cast<Native>(&UUIObject::execAnimSetBottom) },
		{ TEXT("intUUIObjectexecAnimSetRight"), static_cast<Native>(&UUIObject::execAnimSetRight) },
		{ TEXT("intUUIObjectexecAnimSetTop"), static_cast<Native>(&UUIObject::execAnimSetTop) },
		{ TEXT("intUUIObjectexecAnimSetLeft"), static_cast<Native>(&UUIObject::execAnimSetLeft) },
		{ TEXT("intUUIObjectexecAnimSetScale"), static_cast<Native>(&UUIObject::execAnimSetScale) },
		{ TEXT("intUUIObjectexecAnimSetRotation"), static_cast<Native>(&UUIObject::execAnimSetRotation) },
		{ TEXT("intUUIObjectexecAnimSetRelPosition"), static_cast<Native>(&UUIObject::execAnimSetRelPosition) },
		{ TEXT("intUUIObjectexecAnimSetPosition"), static_cast<Native>(&UUIObject::execAnimSetPosition) },
		{ TEXT("intUUIObjectexecAnimSetColor"), static_cast<Native>(&UUIObject::execAnimSetColor) },
		{ TEXT("intUUIObjectexecAnimSetVisibility"), static_cast<Native>(&UUIObject::execAnimSetVisibility) },
		{ TEXT("intUUIObjectexecAnimSetOpacity"), static_cast<Native>(&UUIObject::execAnimSetOpacity) },
		{ TEXT("intUUIObjectexecTickAnim"), static_cast<Native>(&UUIObject::execTickAnim) },
		{ TEXT("intUUIObjectexecSetWidgetStyleByName"), static_cast<Native>(&UUIObject::execSetWidgetStyleByName) },
		{ TEXT("intUUIObjectexecFindStyleSubscriberIndexById"), static_cast<Native>(&UUIObject::execFindStyleSubscriberIndexById) },
		{ TEXT("intUUIObjectexecFindStyleSubscriberIndex"), static_cast<Native>(&UUIObject::execFindStyleSubscriberIndex) },
		{ TEXT("intUUIObjectexecRemoveStyleSubscriber"), static_cast<Native>(&UUIObject::execRemoveStyleSubscriber) },
		{ TEXT("intUUIObjectexecAddStyleSubscriber"), static_cast<Native>(&UUIObject::execAddStyleSubscriber) },
		{ TEXT("intUUIObjectexecGetPositionExtent"), static_cast<Native>(&UUIObject::execGetPositionExtent) },
		{ TEXT("intUUIObjectexecGetPositionExtents"), static_cast<Native>(&UUIObject::execGetPositionExtents) },
		{ TEXT("intUUIObjectexecNeedsActiveCursorUpdates"), static_cast<Native>(&UUIObject::execNeedsActiveCursorUpdates) },
		{ TEXT("intUUIObjectexecSetActiveCursorUpdate"), static_cast<Native>(&UUIObject::execSetActiveCursorUpdate) },
		{ TEXT("intUUIObjectexecSetPrivateBehavior"), static_cast<Native>(&UUIObject::execSetPrivateBehavior) },
		{ TEXT("intUUIObjectexecIsPrivateBehaviorSet"), static_cast<Native>(&UUIObject::execIsPrivateBehaviorSet) },
		{ TEXT("intUUIObjectexecCanAcceptFocus"), static_cast<Native>(&UUIObject::execCanAcceptFocus) },
		{ TEXT("intUUIObjectexecSetForcedNavigationTarget"), static_cast<Native>(&UUIObject::execSetForcedNavigationTarget) },
		{ TEXT("intUUIObjectexecSetNavigationTarget"), static_cast<Native>(&UUIObject::execSetNavigationTarget) },
		{ TEXT("intUUIObjectexecIsDockedTo"), static_cast<Native>(&UUIObject::execIsDockedTo) },
		{ TEXT("intUUIObjectexecSetDockParameters"), static_cast<Native>(&UUIObject::execSetDockParameters) },
		{ TEXT("intUUIObjectexecSetDockPadding"), static_cast<Native>(&UUIObject::execSetDockPadding) },
		{ TEXT("intUUIObjectexecSetDockTarget"), static_cast<Native>(&UUIObject::execSetDockTarget) },
		{ TEXT("intUUIObjectexecIsContainedBy"), static_cast<Native>(&UUIObject::execIsContainedBy) },
		{ TEXT("intUUIObjectexecNotifyValueChanged"), static_cast<Native>(&UUIObject::execNotifyValueChanged) },
		{ TEXT("intUUIObjectexecGetRotationMatrix"), static_cast<Native>(&UUIObject::execGetRotationMatrix) },
		{ TEXT("intUUIObjectexecGenerateTransformMatrix"), static_cast<Native>(&UUIObject::execGenerateTransformMatrix) },
		{ TEXT("intUUIObjectexecGetAnchorPosition"), static_cast<Native>(&UUIObject::execGetAnchorPosition) },
		{ TEXT("intUUIObjectexecUpdateRotationMatrix"), static_cast<Native>(&UUIObject::execUpdateRotationMatrix) },
		{ TEXT("intUUIObjectexecRotateWidget"), static_cast<Native>(&UUIObject::execRotateWidget) },
		{ TEXT("intUUIObjectexecSetAnchorPosition"), static_cast<Native>(&UUIObject::execSetAnchorPosition) },
		{ TEXT("intUUIObjectexecHasTransform"), static_cast<Native>(&UUIObject::execHasTransform) },
		{ TEXT("intUUIObjectexecGetToolTipValue"), static_cast<Native>(&UUIObject::execGetToolTipValue) },
		{ TEXT("intUUIObjectexecGenerateSceneDataStoreMarkup"), static_cast<Native>(&UUIObject::execGenerateSceneDataStoreMarkup) },
		{ TEXT("intUUIObjectexecClearDefaultDataBinding"), static_cast<Native>(&UUIObject::execClearDefaultDataBinding) },
		{ TEXT("intUUIObjectexecGetDefaultDataStores"), static_cast<Native>(&UUIObject::execGetDefaultDataStores) },
		{ TEXT("intUUIObjectexecResolveDefaultDataBinding"), static_cast<Native>(&UUIObject::execResolveDefaultDataBinding) },
		{ TEXT("intUUIObjectexecGetDefaultDataBinding"), static_cast<Native>(&UUIObject::execGetDefaultDataBinding) },
		{ TEXT("intUUIObjectexecSetDefaultDataBinding"), static_cast<Native>(&UUIObject::execSetDefaultDataBinding) },
	};
	static_assert(ARRAY_COUNT(Entries) == 46);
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

void InitializeRetailUIObjectRegistrant(INT& Lookup)
{
	UUIObject::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIObjectNative);
}
#endif

#if UE3_RETAIL_TD
namespace UE3::RetailEngine
{
UClass* StaticClassUIPrefab() { return UUIPrefab::StaticClass(); }
}
#endif
