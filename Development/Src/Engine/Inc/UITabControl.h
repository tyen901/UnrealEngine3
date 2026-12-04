#pragma once

#if UE3_RETAIL_TD
#include "UIButton.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIComp_AutoAlignment : public UUIComponent
{
public:
	EUIAlignment HorzAlignment;
	EUIAlignment VertAlignment;

	void ResolveOwnerAlignment();

	DECLARE_CLASS(UUIComp_AutoAlignment, UUIComponent, CLASS_EditInlineNew, Engine)
	DECLARE_WITHIN(UUIObject)

private:
	void AlignChildren(UUIObject& Owner, EUIOrientation Axis, EUIAlignment Alignment);
};
class UUITabControl;

class UUIContainer : public UUIObject
{
public:
	UUIComp_AutoAlignment* AutoAlignment;

	void ResolveFacePosition(EUIWidgetFace Face) override;

	DECLARE_CLASS(UUIContainer, UUIObject, CLASS_HideDropDown | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)
};

class UUITabPage : public UUIContainer, public IUIDataStoreSubscriber
{
public:
	UClass* ButtonClass;
	UUITabButton* TabButton;
	FUIDataStoreBinding ButtonCaption;
	FUIDataStoreBinding ButtonToolTip;
	FUIDataStoreBinding PageDescription;

	UObject* GetUObjectInterfaceUIDataStoreSubscriber() override { return this; }
	void SetDataStoreBinding(const FString& MarkupText, INT BindingIndex = INDEX_NONE) override;
	FString GetDataStoreBinding(INT BindingIndex = INDEX_NONE) const override;
	UBOOL RefreshSubscriberValue(INT BindingIndex = INDEX_NONE) override;
	void NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL bValuesInvalidated,
		FName PropertyTag, UUIDataProvider* SourceProvider, INT ArrayIndex) override;
	void GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores) override;
	void ClearBoundDataStores() override;

	void Created(UUIScreenObject* CreatorContainer) override;

	UUITabControl* GetOwnerTabControl();
	UUITabButton* CreateTabButton(UUITabControl* TabControl);
	UBOOL LinkToTabButton(UUITabButton* NewButton, UUITabControl* TabControl);

	DECLARE_FUNCTION(execGetOwnerTabControl);
	DECLARE_FUNCTION(execSetDataStoreBinding);
	DECLARE_FUNCTION(execGetDataStoreBinding);
	DECLARE_FUNCTION(execRefreshSubscriberValue);
	DECLARE_FUNCTION(execNotifyDataStoreValueUpdated);
	DECLARE_FUNCTION(execGetBoundDataStores);
	DECLARE_FUNCTION(execClearBoundDataStores);

	DECLARE_CLASS(UUITabPage, UUIContainer, CLASS_Placeable | CLASS_HideDropDown |
		CLASS_HasComponents | CLASS_HasInstancedProps, Engine)
};

enum EUITabAutosizeType : BYTE
{
	TAST_Manual,
	TAST_Fill,
	TAST_Auto,
	TAST_MAX
};

class UUITabControl : public UUIObject
{
public:
	TArrayNoInit<UUITabPage*> Pages;
	UUITabPage* ActivePage;
	UUITabPage* PendingPage;
	EUIWidgetFace TabDockFace;
	EUITabAutosizeType TabSizeMode;
	FUIScreenValue_Extent TabButtonSize;
	FUIScreenValue_Extent TabButtonPadding[2];
	FUIStyleReference TabButtonBackgroundStyle;
	FUIStyleReference TabButtonCaptionStyle;
	BITFIELD bAllowPagePreviews:1;
	BITFIELD bUpdateLayout:1;
	FName ActivateTabCue;
	FScriptDelegate __OnPageActivated__Delegate;
	FScriptDelegate __OnPageInserted__Delegate;
	FScriptDelegate __OnPageRemoved__Delegate;

	virtual UUITabPage* CreateTabPage(UClass* PageClass, UUITabPage* PagePrefab = NULL);
	UUITabButton* FindTargetedTab(INT PlayerIndex) const;
	UUITabPage* GetPageAtIndex(INT PageIndex) const;
	void RequestLayoutUpdate();

	UBOOL AddDockingNodes(TArray<FUIDockingNode>& Stack) override;
	UBOOL AddDockingNode(TArray<FUIDockingNode>& Stack, EUIWidgetFace Face) override;
	void ResolveFacePosition(EUIWidgetFace Face) override;
	void NotifyResolutionChanged(const FVector2D& OldSize, const FVector2D& NewSize) override;

	void OnStyleResolved(UUIStyle* Style, const FName& StylePropertyName,
		INT StyleIndex, UBOOL bChanged) override;
	UBOOL SetFocus(UUIScreenObject* Sender, INT PlayerIndex) override;
	UBOOL FocusFirstControl(UUIScreenObject* Sender, INT PlayerIndex) override;
	UBOOL FocusLastControl(UUIScreenObject* Sender, INT PlayerIndex) override;
	UBOOL NextControl(UUIScreenObject* Sender, INT PlayerIndex) override;
	UBOOL PrevControl(UUIScreenObject* Sender, INT PlayerIndex) override;
	UBOOL NavigateFocus(UUIScreenObject* Sender, EUIWidgetFace Direction, INT PlayerIndex) override;

	DECLARE_FUNCTION(execCreateTabPage);
	DECLARE_FUNCTION(execFindTargetedTab);
	DECLARE_FUNCTION(execGetPageAtIndex);
	DECLARE_FUNCTION(execGetPageCount);
	DECLARE_FUNCTION(execRequestLayoutUpdate);

	DECLARE_CLASS(UUITabControl, UUIObject, CLASS_Config | CLASS_Placeable |
		CLASS_HasComponents | CLASS_HasInstancedProps, Engine)
	static const TCHAR* StaticConfigName() { return TEXT("UI"); }

private:
	void ActivatePagePreview(UUITabButton& Button, INT PlayerIndex);
	UBOOL FocusEdgeControl(UUIScreenObject* Sender, INT PlayerIndex, UBOOL bFirst);
	void LayoutTabButtons();
	void DockTabPages();
};
#endif
