#pragma once

#if UE3_RETAIL_TD
#include "UIButton.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIOptionListButton : public UUIButton
{
public:
	void UpdateButtonState(INT PlayerIndex);
	DECLARE_FUNCTION(execUpdateButtonState);
	DECLARE_CLASS(UUIOptionListButton, UUIButton, CLASS_HasComponents | CLASS_HasInstancedProps, Engine)
};

class UUIOptionListBase : public UUIObject, public IUIDataStorePublisher
{
public:
	FUIStyleReference DecrementStyle;
	FUIStyleReference IncrementStyle;
	UUIOptionListButton* DecrementButton;
	UUIOptionListButton* IncrementButton;
	UClass* OptionListButtonClass;
	FUIScreenValue_Extent ButtonSpacing;
	UUIComp_DrawImage* BackgroundImageComponent;
	UUIComp_DrawString* StringRenderComponent;
	FName IncrementCue;
	FName DecrementCue;
	BITFIELD bWrapOptions:1;
	FUIDataStoreBinding DataSource;
	FScriptDelegate __CreateCustomDecrementButton__Delegate;
	FScriptDelegate __CreateCustomIncrementButton__Delegate;

	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	void ResolveFacePosition(EUIWidgetFace Face) override;
	void Render_Widget(FCanvas* Canvas) override;
	UBOOL SetEnabled(UBOOL bEnabled, INT PlayerIndex) override;
	void NotifyValueChanged(INT PlayerIndex, INT NotifyFlags = 0) override;
	UBOOL ProcessInputKey(const FSubscribedInputEventParameters& Event) override;

	UObject* GetUObjectInterfaceUIDataStoreSubscriber() override { return this; }
	void SetDataStoreBinding(const FString& MarkupText, INT BindingIndex) override;
	FString GetDataStoreBinding(INT BindingIndex) const override;
	UBOOL RefreshSubscriberValue(INT BindingIndex) override;
	void NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL bValuesInvalidated,
		FName PropertyTag, UUIDataProvider* SourceProvider, INT ArrayIndex) override;
	void GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores) override;
	void ClearBoundDataStores() override;
	UBOOL SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT BindingIndex) override;

	virtual UBOOL HasPrevValue() const;
	virtual UBOOL HasNextValue() const;
	virtual void OnMoveSelectionLeft(INT PlayerIndex);
	virtual void OnMoveSelectionRight(INT PlayerIndex);

	DECLARE_FUNCTION(execSetDataStoreBinding);
	DECLARE_FUNCTION(execGetDataStoreBinding);
	DECLARE_FUNCTION(execRefreshSubscriberValue);
	DECLARE_FUNCTION(execNotifyDataStoreValueUpdated);
	DECLARE_FUNCTION(execGetBoundDataStores);
	DECLARE_FUNCTION(execClearBoundDataStores);
	DECLARE_FUNCTION(execSaveSubscriberValue);
	DECLARE_FUNCTION(execHasPrevValue);
	DECLARE_FUNCTION(execHasNextValue);
	DECLARE_FUNCTION(execOnMoveSelectionLeft);
	DECLARE_FUNCTION(execOnMoveSelectionRight);
	DECLARE_ABSTRACT_CLASS(UUIOptionListBase, UUIObject, CLASS_HasComponents | CLASS_HasInstancedProps, Engine)

protected:
	void InitializeWidgetComponents() override;
	virtual void RefreshOptionText();
	void UpdateButtonStates(INT PlayerIndex);
};

class UUIOptionList : public UUIOptionListBase
{
public:
	INT CurrentIndex;
	TScriptInterface<IUIListElementProvider> DataProvider;

	UBOOL HasPrevValue() const override;
	UBOOL HasNextValue() const override;
	void OnMoveSelectionLeft(INT PlayerIndex) override;
	void OnMoveSelectionRight(INT PlayerIndex) override;
	UBOOL RefreshSubscriberValue(INT BindingIndex) override;
	UBOOL SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT BindingIndex) override;
	void NotifyValueChanged(INT PlayerIndex, INT NotifyFlags = 0) override;

	UBOOL GetListValue(INT ListIndex, FString& OutValue) const;
	virtual void SetPrevValue();
	virtual void SetNextValue();
	virtual INT GetCurrentIndex() const;
	virtual void SetCurrentIndex(INT NewIndex);
	DECLARE_FUNCTION(execGetListValue);
	DECLARE_FUNCTION(execSetPrevValue);
	DECLARE_FUNCTION(execSetNextValue);
	DECLARE_FUNCTION(execGetCurrentIndex);
	DECLARE_FUNCTION(execSetCurrentIndex);
	DECLARE_CLASS(UUIOptionList, UUIOptionListBase, CLASS_Placeable | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)

protected:
	void RefreshOptionText() override;

private:
	INT GetOptionCount() const;
};

class UUINumericOptionList : public UUIOptionListBase
{
public:
	FUIRangeData RangeValue;

	UBOOL HasPrevValue() const override;
	UBOOL HasNextValue() const override;
	void OnMoveSelectionLeft(INT PlayerIndex) override;
	void OnMoveSelectionRight(INT PlayerIndex) override;
	UBOOL RefreshSubscriberValue(INT BindingIndex) override;
	UBOOL SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT BindingIndex) override;
	void NotifyValueChanged(INT PlayerIndex, INT NotifyFlags = 0) override;

	FLOAT GetValue(UBOOL bPercentageValue) const;
	UBOOL SetValue(FLOAT NewValue, UBOOL bPercentageValue);
	DECLARE_FUNCTION(execGetValue);
	DECLARE_FUNCTION(execSetValue);
	DECLARE_CLASS(UUINumericOptionList, UUIOptionListBase, CLASS_Placeable | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)

protected:
	void RefreshOptionText() override;
};
#endif
