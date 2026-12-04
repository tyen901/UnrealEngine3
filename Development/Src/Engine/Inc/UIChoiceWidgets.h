#pragma once

#if UE3_RETAIL_TD
#include "UIButton.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUICheckbox : public UUIButton, public IUIDataStorePublisher
{
public:
	FName CheckedCue;
	FName UncheckedCue;
	FUIDataStoreBinding ValueDataSource;
	UUIComp_DrawImage* CheckedImageComponent;
	BITFIELD bIsChecked:1;

	void Render_Widget(FCanvas* Canvas) override;
	UBOOL ProcessInputKey(const FSubscribedInputEventParameters& Event) override;
	virtual void SetValue(UBOOL bChecked, INT PlayerIndex);

	UObject* GetUObjectInterfaceUIDataStoreSubscriber() override { return this; }
	void SetDataStoreBinding(const FString& MarkupText, INT BindingIndex) override;
	FString GetDataStoreBinding(INT BindingIndex) const override;
	UBOOL RefreshSubscriberValue(INT BindingIndex) override;
	void NotifyDataStoreValueUpdated(UUIDataStore*, UBOOL, FName, UUIDataProvider*, INT) override;
	void GetBoundDataStores(TArray<UUIDataStore*>& OutStores) override;
	void ClearBoundDataStores() override;
	UBOOL SaveSubscriberValue(TArray<UUIDataStore*>& OutStores, INT BindingIndex) override;

	DECLARE_FUNCTION(execSetValue);
	DECLARE_FUNCTION(execSaveSubscriberValue);
	DECLARE_FUNCTION(execClearBoundDataStores);
	DECLARE_FUNCTION(execGetBoundDataStores);
	DECLARE_FUNCTION(execNotifyDataStoreValueUpdated);
	DECLARE_FUNCTION(execRefreshSubscriberValue);
	DECLARE_FUNCTION(execGetDataStoreBinding);
	DECLARE_FUNCTION(execSetDataStoreBinding);
	DECLARE_CLASS(UUICheckbox, UUIButton, CLASS_Placeable | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)

protected:
	void InitializeWidgetComponents() override;
};

class UUIToggleButton : public UUILabelButton
{
public:
	FUIDataStoreBinding ValueDataSource;
	BITFIELD bIsChecked:1;
	UUIComp_DrawString* CheckedStringRenderComponent;
	UUIComp_DrawImage* CheckedBackgroundImageComponent;

	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	void Render_Widget(FCanvas* Canvas) override;
	void ResolveFacePosition(EUIWidgetFace Face) override;
	void SetCaption(const FString& NewText) override;
	void SetValue(UBOOL bChecked, INT PlayerIndex);
	UBOOL RefreshSubscriberValue(INT BindingIndex) override;
	void GetBoundDataStores(TArray<UUIDataStore*>& OutStores) override;
	void ClearBoundDataStores() override;
	UBOOL SaveSubscriberValue(TArray<UUIDataStore*>& OutStores, INT BindingIndex) override;

	DECLARE_FUNCTION(execSetValue);
	DECLARE_FUNCTION(execSetCaption);
	DECLARE_CLASS(UUIToggleButton, UUILabelButton, CLASS_Placeable | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)

protected:
	void InitializeWidgetComponents() override;
};

class UUIEditBox;
class UUIList;
class UUIComp_DrawCaption : public UUIComp_DrawString
{
public:
	DECLARE_CLASS(UUIComp_DrawCaption, UUIComp_DrawString, 0, Engine)
	DECLARE_WITHIN(UUIObject)
};

class UUIComboBox : public UUIObject, public IUIDataStorePublisher
{
public:
	UClass* ComboEditboxClass;
	UClass* ComboButtonClass;
	UClass* ComboListClass;
	UUIEditBox* ComboEditbox;
	UUIToggleButton* ComboButton;
	UUIList* ComboList;
	UUIComp_DrawCaption* CaptionRenderComponent;
	UUIComp_DrawImage* BackgroundRenderComponent;
	FUIDataStoreBinding CaptionDataSource;
	FName OpenList;
	FName DecrementCue;
	BITFIELD bLockSelectedItem:1;
	BITFIELD bDockListToButton:1;
	FScriptDelegate __CreateCustomComboEditbox__Delegate;
	FScriptDelegate __CreateCustomComboButton__Delegate;
	FScriptDelegate __CreateCustomComboList__Delegate;

	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	void Render_Widget(FCanvas* Canvas) override;
	void ResolveFacePosition(EUIWidgetFace Face) override;
	void RebuildKeyboardNavigation() override;
	UBOOL KillFocus(UUIScreenObject* Sender, INT PlayerIndex) override;
	UBOOL ProcessInputKey(const FSubscribedInputEventParameters& Event) override;
	void NotifyValueChanged(INT PlayerIndex, INT NotifyFlags) override;

	UObject* GetUObjectInterfaceUIDataStoreSubscriber() override { return this; }
	void SetDataStoreBinding(const FString& MarkupText, INT BindingIndex) override;
	FString GetDataStoreBinding(INT BindingIndex) const override;
	UBOOL RefreshSubscriberValue(INT BindingIndex) override;
	void NotifyDataStoreValueUpdated(UUIDataStore*, UBOOL, FName, UUIDataProvider*, INT) override;
	void GetBoundDataStores(TArray<UUIDataStore*>& OutStores) override;
	void ClearBoundDataStores() override;
	UBOOL SaveSubscriberValue(TArray<UUIDataStore*>& OutStores, INT BindingIndex) override;

	DECLARE_FUNCTION(execSaveSubscriberValue);
	DECLARE_FUNCTION(execClearBoundDataStores);
	DECLARE_FUNCTION(execGetBoundDataStores);
	DECLARE_FUNCTION(execNotifyDataStoreValueUpdated);
	DECLARE_FUNCTION(execRefreshSubscriberValue);
	DECLARE_FUNCTION(execGetDataStoreBinding);
	DECLARE_FUNCTION(execSetDataStoreBinding);
	DECLARE_CLASS(UUIComboBox, UUIObject, CLASS_Placeable | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)

protected:
	void InitializeWidgetComponents() override;
	UBOOL GainFocus(UUIObject* Child, INT PlayerIndex) override;

private:
	void CreateInternalControls();
};
#endif
