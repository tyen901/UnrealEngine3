#include "EnginePrivate.h"
#include "UITabControl.h"
#include "UIScene.h"
#include "UIState.h"
#include "ScopedObjectStateChange.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIComp_AutoAlignment)
IMPLEMENT_CLASS(UUIContainer)
IMPLEMENT_CLASS(UUITabPage)
IMPLEMENT_CLASS(UUITabControl)

static_assert(sizeof(UUIComp_AutoAlignment) == 0x4c);
static_assert(offsetof(UUIComp_AutoAlignment, HorzAlignment) == 0x48);
static_assert(offsetof(UUIComp_AutoAlignment, VertAlignment) == 0x49);
static_assert(sizeof(UUIContainer) == 0x3e0);
static_assert(offsetof(UUIContainer, AutoAlignment) == 0x3dc);
static_assert(sizeof(UUITabPage) == 0x480);
static_assert(offsetof(UUITabPage, ButtonClass) == 0x3e4);
static_assert(offsetof(UUITabPage, TabButton) == 0x3e8);
static_assert(offsetof(UUITabPage, ButtonCaption) == 0x3ec);
static_assert(offsetof(UUITabPage, ButtonToolTip) == 0x41c);
static_assert(offsetof(UUITabPage, PageDescription) == 0x44c);
static_assert(sizeof(UUITabControl) == 0x480);
static_assert(offsetof(UUITabControl, Pages) == 0x3dc);
static_assert(offsetof(UUITabControl, ActivePage) == 0x3e8);
static_assert(offsetof(UUITabControl, PendingPage) == 0x3ec);
static_assert(offsetof(UUITabControl, TabDockFace) == 0x3f0);
static_assert(offsetof(UUITabControl, TabSizeMode) == 0x3f1);
static_assert(offsetof(UUITabControl, TabButtonSize) == 0x3f4);
static_assert(offsetof(UUITabControl, TabButtonPadding) == 0x3fc);
static_assert(offsetof(UUITabControl, TabButtonBackgroundStyle) == 0x40c);
static_assert(offsetof(UUITabControl, TabButtonCaptionStyle) == 0x42c);
static_assert(offsetof(UUITabControl, ActivateTabCue) == 0x450);

namespace
{
enum ETabPageBinding
{
	TABPAGE_Caption = 0,
	TABPAGE_Description = 2
};

UUITabControl* FindParentTabControl(UUIScreenObject* Parent)
{
	for (UUIObject* Widget = Cast<UUIObject>(Parent); Widget; Widget = Widget->Owner)
	{
		if (UUITabControl* TabControl = Cast<UUITabControl>(Widget))
		{
			return TabControl;
		}
	}
	return NULL;
}

EUIWidgetFace OppositeFace(EUIWidgetFace Face)
{
	return static_cast<EUIWidgetFace>((Face + 2) % UIFACE_MAX);
}

UBOOL HasHorizontalTabStrip(EUIWidgetFace DockFace)
{
	return DockFace == UIFACE_Top || DockFace == UIFACE_Bottom;
}
}

void UUITabPage::Created(UUIScreenObject* CreatorContainer)
{
	if (UUITabButton* ParentButton = Cast<UUITabButton>(CreatorContainer))
	{
		TabButton = ParentButton;
	}
	Super::Created(CreatorContainer);
}

UUITabControl* UUITabPage::GetOwnerTabControl()
{
	UUIScreenObject* Parent = GetParent();
	if (UUITabControl* TabControl = FindParentTabControl(Parent))
	{
		return TabControl;
	}
	if (TabButton && TabButton != Parent)
	{
		if (UUITabControl* TabControl = FindParentTabControl(TabButton->GetParent()))
		{
			return TabControl;
		}
	}
	if (GetOuter() != Owner)
	{
		for (UUIObject* Outer = Cast<UUIObject>(GetOuter()); Outer; Outer = Cast<UUIObject>(Outer->GetOuter()))
		{
			if (UUITabControl* TabControl = Cast<UUITabControl>(Outer))
			{
				return TabControl;
			}
		}
	}
	return NULL;
}

void UUITabPage::SetDataStoreBinding(const FString& MarkupText, INT BindingIndex)
{
	switch (BindingIndex)
	{
	case INDEX_NONE:
	case TABPAGE_Caption:
		if (TabButton)
		{
			TabButton->SetDataStoreBinding(MarkupText, INDEX_NONE);
		}
		if (ButtonCaption.MarkupString != MarkupText)
		{
			Modify(FALSE);
			ButtonCaption.MarkupString = MarkupText;
		}
		break;

	case TABPAGE_Description:
		if (PageDescription.MarkupString != MarkupText)
		{
			Modify(FALSE);
			PageDescription.MarkupString = MarkupText;
		}
		break;

	case TOOLTIP_BINDING_INDEX:
		if (TabButton)
		{
			TabButton->SetDataStoreBinding(MarkupText, BindingIndex);
		}
		break;

	default:
		if (BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX)
		{
			SetDefaultDataStoreBinding(MarkupText, BindingIndex);
		}
		break;
	}
	RefreshSubscriberValue(BindingIndex);
}

FString UUITabPage::GetDataStoreBinding(INT BindingIndex) const
{
	switch (BindingIndex)
	{
	case INDEX_NONE:
	case TABPAGE_Caption:
		return ButtonCaption.MarkupString;
	case TABPAGE_Description:
		return PageDescription.MarkupString;
	default:
		return BindingIndex >= FIRST_DEFAULT_DATABINDING_INDEX
			? GetDefaultDataStoreBinding(BindingIndex) : FString();
	}
}

UBOOL UUITabPage::RefreshSubscriberValue(INT BindingIndex)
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
	if (TabButton)
	{
		TabButton->SetDataStoreBinding(ButtonCaption.MarkupString, INDEX_NONE);
		return TRUE;
	}
	return FALSE;
}

void UUITabPage::NotifyDataStoreValueUpdated(UUIDataStore*, UBOOL, FName, UUIDataProvider*, INT)
{
	RefreshSubscriberValue(INDEX_NONE);
}

void UUITabPage::GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores)
{
	GetDefaultBoundDataStores(OutBoundDataStores);
	const FUIDataStoreBinding* Bindings[] = {&ButtonCaption, &ButtonToolTip, &PageDescription};
	for (const FUIDataStoreBinding* Binding : Bindings)
	{
		if (Binding->ResolvedDataStore)
		{
			OutBoundDataStores.AddUniqueItem(Binding->ResolvedDataStore);
		}
	}
}

void UUITabPage::ClearBoundDataStores()
{
	TArray<FUIDataStoreBinding*> Bindings;
	GetDataStoreBindings(Bindings);
	for (INT Index = 0; Index < Bindings.Num(); ++Index)
	{
		Bindings(Index)->ClearDataBinding();
	}

	TArray<UUIDataStore*> Stores;
	GetBoundDataStores(Stores);
	TScriptInterface<IUIDataStoreSubscriber> Subscriber;
	Subscriber.SetObject(this);
	Subscriber.SetInterface(this);
	for (INT Index = 0; Index < Stores.Num(); ++Index)
	{
		Stores(Index)->eventSubscriberDetached(Subscriber);
	}
}

UUITabButton* UUITabPage::CreateTabButton(UUITabControl* TabControl)
{
	struct { UUITabControl* TabControl; UUITabButton* ReturnValue; } Params = {TabControl, NULL};
	static const FName FunctionName(TEXT("CreateTabButton"));
	ProcessEvent(FindFunctionChecked(FunctionName), &Params);
	return Params.ReturnValue;
}

UBOOL UUITabPage::LinkToTabButton(UUITabButton* NewButton, UUITabControl* TabControl)
{
	struct { UUITabButton* NewButton; UUITabControl* TabControl; UBOOL ReturnValue; } Params = {
		NewButton, TabControl, FALSE};
	static const FName FunctionName(TEXT("LinkToTabButton"));
	ProcessEvent(FindFunctionChecked(FunctionName), &Params);
	return Params.ReturnValue;
}

UUITabPage* UUITabControl::CreateTabPage(UClass* PageClass, UUITabPage* PagePrefab)
{
	if (!PageClass)
	{
		return NULL;
	}
	UUITabPage* ButtonSource = PagePrefab ? PagePrefab : PageClass->GetDefaultObject<UUITabPage>();
	UUITabButton* Button = ButtonSource->CreateTabButton(this);
	if (!Button)
	{
		return NULL;
	}

	FScopedObjectStateChange ButtonEdit(Button);
	UUITabPage* Page = Cast<UUITabPage>(Button->CreateWidget(Button, PageClass, PagePrefab));
	FScopedObjectStateChange PageEdit(Page);
	if (!Page->LinkToTabButton(Button, this))
	{
		PageEdit.CancelEdit();
		ButtonEdit.CancelEdit();
		return NULL;
	}
	return Page;
}

UUITabButton* UUITabControl::FindTargetedTab(INT PlayerIndex) const
{
	for (INT Index = 0; Index < Pages.Num(); ++Index)
	{
		UUITabPage* Page = Pages(Index);
		if (Page && Page->TabButton && Page->HasActiveStateOfClass(UUIState_TargetedTab::StaticClass(), PlayerIndex, NULL))
		{
			return Page->TabButton;
		}
	}
	return NULL;
}

UUITabPage* UUITabControl::GetPageAtIndex(INT PageIndex) const
{
	return Pages.IsValidIndex(PageIndex) ? Pages(PageIndex) : NULL;
}

void UUITabControl::RequestLayoutUpdate()
{
	bUpdateLayout = TRUE;
	RequestSceneUpdate(TRUE, TRUE, FALSE, FALSE);
}

void UUITabControl::NotifyResolutionChanged(const FVector2D& OldSize, const FVector2D& NewSize)
{
	RequestLayoutUpdate();
	Super::NotifyResolutionChanged(OldSize, NewSize);
}

UBOOL UUITabControl::AddDockingNodes(TArray<FUIDockingNode>& Stack)
{
	if (bUpdateLayout)
	{
		bUpdateLayout = FALSE;
		LayoutTabButtons();
	}
	return Super::AddDockingNodes(Stack);
}

UBOOL UUITabControl::AddDockingNode(TArray<FUIDockingNode>& Stack, EUIWidgetFace Face)
{
	const EUIWidgetFace FarFace = HasHorizontalTabStrip(TabDockFace) ? UIFACE_Right : UIFACE_Bottom;
	if (TabSizeMode == TAST_Fill && TabDockFace < UIFACE_MAX && Face == FarFace)
	{
		UBOOL bAlreadyLinked = FALSE;
		for (INT Index = 0; Index < Stack.Num(); ++Index)
		{
			if (Stack(Index).Widget == this && Stack(Index).Face == Face)
			{
				bAlreadyLinked = TRUE;
				break;
			}
		}

		if (!bAlreadyLinked)
		{
			for (INT Index = 0; Index < Pages.Num(); ++Index)
			{
				UUITabButton* Button = Pages(Index)->TabButton;
				if (Button)
				{
					for (INT ButtonFace = 0; ButtonFace < UIFACE_MAX; ++ButtonFace)
					{
						Button->AddDockingNode(Stack, static_cast<EUIWidgetFace>(ButtonFace));
					}
				}
			}
		}
	}
	return Super::AddDockingNode(Stack, Face);
}

void UUITabControl::ResolveFacePosition(EUIWidgetFace Face)
{
	Super::ResolveFacePosition(Face);
	if (TabSizeMode != TAST_Fill || TabDockFace >= UIFACE_MAX || Pages.Num() == 0)
	{
		return;
	}

	const UBOOL bHorizontal = HasHorizontalTabStrip(TabDockFace);
	const EUIWidgetFace NearFace = bHorizontal ? UIFACE_Left : UIFACE_Top;
	const EUIWidgetFace FarFace = OppositeFace(NearFace);
	if ((Face == NearFace || Face == FarFace) && IsPositionCurrent(NearFace, this) && IsPositionCurrent(FarFace, this))
	{
		const EUIOrientation Orientation = bHorizontal ? UIORIENT_Horizontal : UIORIENT_Vertical;
		const FLOAT Width = GetBounds(Orientation, EVALPOS_PixelViewport, FALSE) / Pages.Num();
		FLOAT Cursor = GetPositionInViewport(NearFace);
		for (INT Index = 0; Index < Pages.Num(); ++Index)
		{
			UUITabButton* Button = Pages(Index)->TabButton;
			if (Button)
			{
				Button->SetPositionFromScale(NearFace, Cursor, EVALPOS_PixelViewport);
				Button->SetPositionFromScale(FarFace, Width, EVALPOS_PixelOwner);
				Button->RenderBounds[NearFace] = Cursor;
				Cursor += Width;
				Button->RenderBounds[FarFace] = Cursor;
			}
		}
	}
}

void UUITabControl::OnStyleResolved(UUIStyle* Style, const FName& StylePropertyName, INT StyleIndex, UBOOL bChanged)
{
	Super::OnStyleResolved(Style, StylePropertyName, StyleIndex, bChanged);
	static const FName BackgroundStyleName(TEXT("TabButtonBackgroundStyle"));
	static const FName CaptionStyleName(TEXT("TabButtonCaptionStyle"));
	if (StylePropertyName != BackgroundStyleName && StylePropertyName != CaptionStyleName)
	{
		return;
	}

	UUISkin* ActiveSkin = GetScene()->SceneClient->ActiveSkin;
	for (INT Index = 0; Index < Pages.Num(); ++Index)
	{
		UUITabPage* Page = Pages(Index);
		UUITabButton* Button = Page ? Page->TabButton : NULL;
		if (!Button)
		{
			continue;
		}

		if (Button->BackgroundImageComponent && Button->BackgroundImageComponent->StyleResolverTag == StylePropertyName)
		{
			Button->BackgroundImageComponent->ImageStyle.ResolvedStyle = Style;
			Button->BackgroundImageComponent->NotifyResolveStyle(ActiveSkin, FALSE, NULL, NAME_None);
		}
		if (Button->StringRenderComponent && Button->StringRenderComponent->StyleResolverTag == StylePropertyName)
		{
			Button->StringRenderComponent->StringStyle.ResolvedStyle = Style;
			Button->StringRenderComponent->NotifyResolveStyle(ActiveSkin, FALSE, NULL, NAME_None);
		}
	}
}

void UUITabControl::ActivatePagePreview(UUITabButton& Button, INT PlayerIndex)
{
	GainFocus(NULL, PlayerIndex);
	static const FName ActivatePage(TEXT("ActivatePage"));
	struct { UUITabPage* Page; INT PlayerIndex; UBOOL bFocusPage; UBOOL ReturnValue; }
		Params = {Button.TabPage, PlayerIndex, FALSE, FALSE};
	ProcessEvent(FindFunctionChecked(ActivatePage), &Params);
}

UBOOL UUITabControl::SetFocus(UUIScreenObject* Sender, INT PlayerIndex)
{
	UUITabButton* Target = FindTargetedTab(PlayerIndex);
	if (bAllowPagePreviews && Target && !bHidden && CanAcceptFocus(PlayerIndex) && (!Sender || Sender == GetParent()))
	{
		if (GetFocusedControl(FALSE, PlayerIndex) == Target)
		{
			return Target->FocusFirstControl(this, PlayerIndex);
		}
		ActivatePagePreview(*Target, PlayerIndex);
		return TRUE;
	}
	return Super::SetFocus(Sender, PlayerIndex);
}

UBOOL UUITabControl::FocusEdgeControl(UUIScreenObject* Sender, INT PlayerIndex, UBOOL bFirst)
{
	UUITabButton* Target = FindTargetedTab(PlayerIndex);
	if (bAllowPagePreviews && Target)
	{
		if (GetFocusedControl(FALSE, PlayerIndex) == Target)
		{
			Target->DeactivateStateByClass(UUIState_TargetedTab::StaticClass(), PlayerIndex);
			return bFirst ? Target->FocusFirstControl(this, PlayerIndex) : Target->FocusLastControl(this, PlayerIndex);
		}
		ActivatePagePreview(*Target, PlayerIndex);
		return TRUE;
	}
	if (ActivePage)
	{
		return bFirst ? ActivePage->FocusFirstControl(NULL, PlayerIndex) : ActivePage->FocusLastControl(NULL, PlayerIndex);
	}
	return bFirst ? Super::FocusFirstControl(Sender, PlayerIndex) : Super::FocusLastControl(Sender, PlayerIndex);
}

UBOOL UUITabControl::FocusFirstControl(UUIScreenObject* Sender, INT PlayerIndex)
{
	return FocusEdgeControl(Sender, PlayerIndex, TRUE);
}

UBOOL UUITabControl::FocusLastControl(UUIScreenObject* Sender, INT PlayerIndex)
{
	return FocusEdgeControl(Sender, PlayerIndex, FALSE);
}

UBOOL UUITabControl::NextControl(UUIScreenObject* Sender, INT PlayerIndex)
{
	if (UUITabButton* Button = Cast<UUITabButton>(Sender))
	{
		if (Button->Owner == this)
		{
			if (!bAllowPagePreviews)
			{
				return Super::NextControl(this, PlayerIndex);
			}
			GainFocus(NULL, PlayerIndex);
			Button->ActivateStateByClass(UUIState_TargetedTab::StaticClass(), PlayerIndex);
			return TRUE;
		}
	}
	return Super::NextControl(Sender, PlayerIndex);
}

UBOOL UUITabControl::PrevControl(UUIScreenObject* Sender, INT PlayerIndex)
{
	if (UUITabButton* Button = Cast<UUITabButton>(Sender))
	{
		if (Button->Owner == this)
		{
			if (!bAllowPagePreviews)
			{
				return Super::PrevControl(this, PlayerIndex);
			}
			GainFocus(NULL, PlayerIndex);
			Button->ActivateStateByClass(UUIState_TargetedTab::StaticClass(), PlayerIndex);
			return TRUE;
		}
	}
	return Super::PrevControl(Sender, PlayerIndex);
}

UBOOL UUITabControl::NavigateFocus(UUIScreenObject* Sender, EUIWidgetFace Direction, INT PlayerIndex)
{
	if (UUITabButton* Button = Cast<UUITabButton>(Sender))
	{
		if (Button->Owner == this)
		{
			if (!bAllowPagePreviews)
			{
				return Super::NavigateFocus(this, Direction, PlayerIndex);
			}
			GainFocus(NULL, PlayerIndex);
			Button->ActivateStateByClass(UUIState_TargetedTab::StaticClass(), PlayerIndex);
			return TRUE;
		}
	}
	return Super::NavigateFocus(Sender, Direction, PlayerIndex);
}

void UUITabControl::DockTabPages()
{
	if (TabDockFace >= UIFACE_MAX)
	{
		return;
	}

	FLOAT Thickness = TabButtonSize.GetValue(this);
	FLOAT Padding = TabButtonPadding[UIORIENT_Vertical].GetValue(this);
	if (TabDockFace == UIFACE_Bottom)
	{
		Thickness = -Thickness;
		Padding = -Padding;
	}

	const EUIWidgetFace AdjacentFace = OppositeFace(TabDockFace);
	const EUIWidgetFace StripNearFace = HasHorizontalTabStrip(TabDockFace) ? UIFACE_Left : UIFACE_Top;
	UUIObject* PreviousWidget = this;
	EUIWidgetFace PreviousFace = StripNearFace;
	for (INT Index = 0; Index < Pages.Num(); ++Index)
	{
		UUITabPage* Page = Pages(Index);
		UUITabButton* Button = Page->TabButton;
		Button->SetDockParameters(TabDockFace, this, TabDockFace, 0.f);
		Button->SetDockParameters(AdjacentFace, this, TabDockFace, Thickness + Padding);
		Button->SetDockParameters(StripNearFace, PreviousWidget, PreviousFace, 0.f);
		PreviousWidget = Button;
		PreviousFace = OppositeFace(StripNearFace);

		Page->SetDockParameters(TabDockFace, Button, AdjacentFace, 0.f);
		for (INT Face = 0; Face < UIFACE_MAX; ++Face)
		{
			const EUIWidgetFace PageFace = static_cast<EUIWidgetFace>(Face);
			if (PageFace != TabDockFace)
			{
				Page->SetDockParameters(PageFace, this, PageFace, 0.f);
			}
		}
	}
}

void UUITabControl::LayoutTabButtons()
{
	DockTabPages();
	if (TabSizeMode != TAST_Fill && TabSizeMode != TAST_Auto)
	{
		return;
	}

	static const FName EnableAutoSizing(TEXT("EnableAutoSizing"));
	static const FName SetAutoSizePadding(TEXT("SetAutoSizePadding"));
	const UBOOL bAutoSize = TabSizeMode == TAST_Auto;
	for (INT Index = 0; Index < Pages.Num(); ++Index)
	{
		UUITabButton* Button = Pages(Index)->TabButton;
		UUIComp_DrawString* Caption = Button ? Button->StringRenderComponent : NULL;
		if (Caption)
		{
			struct { BYTE Orientation; UBOOL bEnable; } AutoSize = {UIORIENT_Horizontal, bAutoSize};
			Caption->ProcessEvent(Caption->FindFunctionChecked(EnableAutoSizing), &AutoSize);
			if (bAutoSize)
			{
				const FLOAT HalfPadding = TabButtonPadding[UIORIENT_Horizontal].Value * 0.5f;
				const BYTE Scale = TabButtonPadding[UIORIENT_Horizontal].ScaleType;
				struct { BYTE Orientation; FLOAT Near, Far; BYTE NearType, FarType; }
					Params = {UIORIENT_Horizontal, HalfPadding, HalfPadding, Scale, Scale};
				Caption->ProcessEvent(Caption->FindFunctionChecked(SetAutoSizePadding), &Params);
			}
		}
	}
}

void UUIContainer::ResolveFacePosition(EUIWidgetFace Face)
{
	Super::ResolveFacePosition(Face);
	if (AutoAlignment)
	{
		AutoAlignment->ResolveOwnerAlignment();
	}
}

void UUIComp_AutoAlignment::ResolveOwnerAlignment()
{
	UUIObject& Owner = *GetOuterUUIObject();
	if (HorzAlignment != UIALIGN_Default && Owner.IsPositionCurrent(UIFACE_Left, &Owner)
		&& Owner.IsPositionCurrent(UIFACE_Right, &Owner))
	{
		AlignChildren(Owner, UIORIENT_Horizontal, HorzAlignment);
	}
	if (VertAlignment != UIALIGN_Default && Owner.IsPositionCurrent(UIFACE_Top, &Owner)
		&& Owner.IsPositionCurrent(UIFACE_Bottom, &Owner))
	{
		AlignChildren(Owner, UIORIENT_Vertical, VertAlignment);
	}
}

void UUIComp_AutoAlignment::AlignChildren(UUIObject& Owner, EUIOrientation Axis, EUIAlignment Alignment)
{
	const EUIWidgetFace Near = Axis == UIORIENT_Horizontal ? UIFACE_Left : UIFACE_Top;
	const EUIWidgetFace Far = OppositeFace(Near);
	const FLOAT OwnerNear = Owner.GetPositionInViewport(Near);
	const FLOAT OwnerFar = Owner.GetPositionInViewport(Far);
	if (OwnerFar <= OwnerNear)
	{
		return;
	}

	const TArray<UUIObject*> Children = Owner.GetChildren(FALSE, NULL);
	for (INT Index = 0; Index < Children.Num(); ++Index)
	{
		UUIObject* Child = Children(Index);
		Child->Modify(FALSE);
		const EUIWidgetFace Faces[] = {Near, Far};
		for (EUIWidgetFace Face : Faces)
		{
			if (Child->DockTargets.TargetFace[Face] < UIFACE_MAX)
			{
				Child->DockTargets.TargetWidget[Face] = NULL;
				Child->DockTargets.TargetFace[Face] = UIFACE_MAX;
			}
		}
		const FLOAT ChildNear = Child->GetPositionInViewport(Near);
		const FLOAT ChildFar = Child->GetPositionInViewport(Far);
		if (ChildFar <= ChildNear)
		{
			continue;
		}

		const FLOAT Extent = ChildFar - ChildNear;
		FLOAT AlignedNear = ChildNear;
		switch (Alignment)
		{
		case UIALIGN_Left:
			AlignedNear = OwnerNear;
			break;
		case UIALIGN_Center:
			AlignedNear = OwnerNear + (OwnerFar - OwnerNear - Extent) * 0.5f;
			break;
		case UIALIGN_Right:
			AlignedNear = OwnerFar - Extent;
			break;
		default:
			break;
		}
		Child->SetPositionFromScale(Near, AlignedNear, EVALPOS_PixelViewport, TRUE);
		Child->SetPositionFromScale(Far, AlignedNear + Extent, EVALPOS_PixelViewport, TRUE);
	}
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIContainer()
{
	return UUIContainer::StaticClass();
}

UClass* StaticClassUIComp_AutoAlignment()
{
	return UUIComp_AutoAlignment::StaticClass();
}
}

DECLARE_FUNCTION(UUITabPage::execGetOwnerTabControl)
{
	P_FINISH;
	*static_cast<UUITabControl**>(Result) = GetOwnerTabControl();
}

DECLARE_FUNCTION(UUITabPage::execSetDataStoreBinding)
{
	P_GET_STR(MarkupText);
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	SetDataStoreBinding(MarkupText, BindingIndex);
}

DECLARE_FUNCTION(UUITabPage::execGetDataStoreBinding)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<FString*>(Result) = GetDataStoreBinding(BindingIndex);
}

DECLARE_FUNCTION(UUITabPage::execRefreshSubscriberValue)
{
	P_GET_INT_OPTX(BindingIndex, INDEX_NONE);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = RefreshSubscriberValue(BindingIndex);
}

DECLARE_FUNCTION(UUITabPage::execNotifyDataStoreValueUpdated)
{
	P_GET_OBJECT(UUIDataStore, SourceDataStore);
	P_GET_UBOOL(bValuesInvalidated);
	P_GET_NAME(PropertyTag);
	P_GET_OBJECT(UUIDataProvider, SourceProvider);
	P_GET_INT(ArrayIndex);
	P_FINISH;
	NotifyDataStoreValueUpdated(SourceDataStore, bValuesInvalidated, PropertyTag, SourceProvider, ArrayIndex);
}

DECLARE_FUNCTION(UUITabPage::execGetBoundDataStores)
{
	P_GET_TARRAY_REF(UUIDataStore*, OutBoundDataStores);
	P_FINISH;
	GetBoundDataStores(OutBoundDataStores);
}

DECLARE_FUNCTION(UUITabPage::execClearBoundDataStores)
{
	P_FINISH;
	ClearBoundDataStores();
}

DECLARE_FUNCTION(UUITabControl::execCreateTabPage)
{
	P_GET_OBJECT(UClass, PageClass);
	P_GET_OBJECT_OPTX(UUITabPage, PagePrefab, NULL);
	P_FINISH;
	*static_cast<UUITabPage**>(Result) = CreateTabPage(PageClass, PagePrefab);
}

DECLARE_FUNCTION(UUITabControl::execFindTargetedTab)
{
	P_GET_INT(PlayerIndex);
	P_FINISH;
	*static_cast<UUITabButton**>(Result) = FindTargetedTab(PlayerIndex);
}

DECLARE_FUNCTION(UUITabControl::execGetPageAtIndex)
{
	P_GET_INT(PageIndex);
	P_FINISH;
	*static_cast<UUITabPage**>(Result) = GetPageAtIndex(PageIndex);
}

DECLARE_FUNCTION(UUITabControl::execGetPageCount)
{
	P_FINISH;
	*static_cast<INT*>(Result) = Pages.Num();
}

DECLARE_FUNCTION(UUITabControl::execRequestLayoutUpdate)
{
	P_FINISH;
	RequestLayoutUpdate();
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIContainer()
{
	return UUIContainer::StaticClass();
}
}

namespace
{
const Native* FindTabPageNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUITabPageexecClearBoundDataStores"), static_cast<Native>(&UUITabPage::execClearBoundDataStores) },
		{ TEXT("intUUITabPageexecGetBoundDataStores"), static_cast<Native>(&UUITabPage::execGetBoundDataStores) },
		{ TEXT("intUUITabPageexecNotifyDataStoreValueUpdated"), static_cast<Native>(&UUITabPage::execNotifyDataStoreValueUpdated) },
		{ TEXT("intUUITabPageexecRefreshSubscriberValue"), static_cast<Native>(&UUITabPage::execRefreshSubscriberValue) },
		{ TEXT("intUUITabPageexecGetDataStoreBinding"), static_cast<Native>(&UUITabPage::execGetDataStoreBinding) },
		{ TEXT("intUUITabPageexecSetDataStoreBinding"), static_cast<Native>(&UUITabPage::execSetDataStoreBinding) },
		{ TEXT("intUUITabPageexecGetOwnerTabControl"), static_cast<Native>(&UUITabPage::execGetOwnerTabControl) },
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

const Native* FindTabControlNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUITabControlexecCreateTabPage"), static_cast<Native>(&UUITabControl::execCreateTabPage) },
		{ TEXT("intUUITabControlexecFindTargetedTab"), static_cast<Native>(&UUITabControl::execFindTargetedTab) },
		{ TEXT("intUUITabControlexecGetPageAtIndex"), static_cast<Native>(&UUITabControl::execGetPageAtIndex) },
		{ TEXT("intUUITabControlexecGetPageCount"), static_cast<Native>(&UUITabControl::execGetPageCount) },
		{ TEXT("intUUITabControlexecRequestLayoutUpdate"), static_cast<Native>(&UUITabControl::execRequestLayoutUpdate) },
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

void InitializeRetailUITabControlRegistrant(INT& Lookup)
{
	UUITabControl::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindTabControlNative);
}

void InitializeRetailUITabPageRegistrant(INT& Lookup)
{
	UUITabPage::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindTabPageNative);
}
#endif
