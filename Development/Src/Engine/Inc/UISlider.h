#pragma once

#if UE3_RETAIL_TD
#include "UICompDrawString.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIComp_DrawStringSlider : public UUIComp_DrawString
{
public:
	DECLARE_CLASS(UUIComp_DrawStringSlider, UUIComp_DrawString, 0, Engine)
	DECLARE_WITHIN(UUIObject)
};

class UUISlider : public UUIObject, public IUIDataStorePublisher
{
public:
	UUIComp_DrawImage* BackgroundImageComponent;
	UUIComp_DrawImage* SliderBarImageComponent;
	UUIComp_DrawImage* MarkerImageComponent;
	FUIDataStoreBinding DataSource;
	UUIComp_DrawStringSlider* CaptionRenderComponent;
	FUIRangeData SliderValue;
	BITFIELD bRenderCaption:1;
	EUIOrientation SliderOrientation;
	FUIScreenValue_Extent BarSize;
	FUIScreenValue_Extent MarkerHeight;
	FUIScreenValue_Extent MarkerWidth;
	FName IncrementCue;
	FName DecrementCue;

	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	void ResolveFacePosition(EUIWidgetFace Face) override;
	void Render_Widget(FCanvas* Canvas) override;
	UBOOL ProcessInputKey(const FSubscribedInputEventParameters& Event) override;
	UBOOL ProcessInputAxis(const FSubscribedInputEventParameters& Event) override;
	void NotifyValueChanged(INT PlayerIndex, INT NotifyFlags = 0) override;

	UBOOL SetValue(FLOAT NewValue, UBOOL bPercentageValue);
	FLOAT GetValue(UBOOL bPercentageValue) const;

	UObject* GetUObjectInterfaceUIDataStoreSubscriber() override { return this; }
	void SetDataStoreBinding(const FString& MarkupText, INT BindingIndex) override;
	FString GetDataStoreBinding(INT BindingIndex) const override;
	UBOOL RefreshSubscriberValue(INT BindingIndex) override;
	void NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL bValuesInvalidated,
		FName PropertyTag, UUIDataProvider* SourceProvider, INT ArrayIndex) override;
	void GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores) override;
	void ClearBoundDataStores() override;
	UBOOL SaveSubscriberValue(TArray<UUIDataStore*>& OutBoundDataStores, INT BindingIndex) override;

	DECLARE_FUNCTION(execGetValue);
	DECLARE_FUNCTION(execSetValue);
	DECLARE_FUNCTION(execSaveSubscriberValue);
	DECLARE_FUNCTION(execClearBoundDataStores);
	DECLARE_FUNCTION(execGetBoundDataStores);
	DECLARE_FUNCTION(execNotifyDataStoreValueUpdated);
	DECLARE_FUNCTION(execRefreshSubscriberValue);
	DECLARE_FUNCTION(execGetDataStoreBinding);
	DECLARE_FUNCTION(execSetDataStoreBinding);

	DECLARE_CLASS(UUISlider, UUIObject, 0, Engine)
	NO_DEFAULT_CONSTRUCTOR(UUISlider)

protected:
	void InitializeWidgetComponents() override;

private:
	UBOOL GetCursorValue(FLOAT& OutPercent);
	void UpdateFromCursor(INT PlayerIndex);
	FLOAT GetMarkerOrigin();
};
#endif
