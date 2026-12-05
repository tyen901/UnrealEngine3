#pragma once

#if UE3_RETAIL_TD
#include "UICompDrawString.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUITabPage;

class UUIButton : public UUIObject
{
public:
	UUIComp_DrawImage* BackgroundImageComponent;
	FName ClickedCue;

	void Render_Widget(FCanvas* Canvas) override;
	UBOOL ProcessInputKey(const FSubscribedInputEventParameters& EventParms) override;

	DECLARE_CLASS(UUIButton, UUIObject, CLASS_Placeable | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)

protected:
	void InitializeWidgetComponents() override;
};

class UUINumericEditBoxButton : public UUIButton
{
public:
	DECLARE_CLASS(UUINumericEditBoxButton, UUIButton, CLASS_HasComponents | CLASS_HasInstancedProps, Engine)
};

class UUILabelButton : public UUIButton, public IUIDataStorePublisher
{
public:
	FUIDataStoreBinding CaptionDataSource;
	UUIComp_DrawString* StringRenderComponent;

	UObject* GetUObjectInterfaceUIDataStoreSubscriber() override { return this; }
	void SetDataStoreBinding(const FString& MarkupText, INT BindingIndex = INDEX_NONE) override;
	FString GetDataStoreBinding(INT BindingIndex = INDEX_NONE) const override;
	UBOOL RefreshSubscriberValue(INT BindingIndex = INDEX_NONE) override;
	void NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL bValuesInvalidated,
		FName PropertyTag, UUIDataProvider* SourceProvider, INT ArrayIndex) override;
	void GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores) override;
	void ClearBoundDataStores() override;
	UBOOL SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT BindingIndex = INDEX_NONE) override;

	void Render_Widget(FCanvas* Canvas) override;
	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	void ResolveFacePosition(EUIWidgetFace Face) override;
	virtual void SetCaption(const FString& NewText);
	void SetTextAlignment(EUIAlignment Horizontal, EUIAlignment Vertical);

	DECLARE_FUNCTION(execSetCaption);
	DECLARE_FUNCTION(execSetTextAlignment);
	DECLARE_FUNCTION(execSetDataStoreBinding);
	DECLARE_FUNCTION(execGetDataStoreBinding);
	DECLARE_FUNCTION(execRefreshSubscriberValue);
	DECLARE_FUNCTION(execNotifyDataStoreValueUpdated);
	DECLARE_FUNCTION(execGetBoundDataStores);
	DECLARE_FUNCTION(execClearBoundDataStores);
	DECLARE_FUNCTION(execSaveSubscriberValue);

	DECLARE_CLASS(UUILabelButton, UUIButton, CLASS_Placeable | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)

protected:
	void InitializeWidgetComponents() override;
};

class UUITabButton : public UUILabelButton
{
public:
	UUITabPage* TabPage;
	FScriptDelegate __IsActivationAllowed__Delegate;

	virtual UBOOL CanActivateButton(INT PlayerIndex);
	UBOOL IsTargeted(INT PlayerIndex, INT* StateIndex) const;

	DECLARE_FUNCTION(execCanActivateButton);
	DECLARE_FUNCTION(execIsTargeted);

	DECLARE_CLASS(UUITabButton, UUILabelButton, CLASS_HasComponents | CLASS_HasInstancedProps, Engine)
};
#endif
