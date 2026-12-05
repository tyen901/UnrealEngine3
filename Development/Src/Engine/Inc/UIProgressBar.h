#pragma once

#if UE3_RETAIL_TD
#include "UICompDrawImage.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIProgressBar : public UUIObject, public IUIDataStorePublisher
{
public:
	UUIComp_DrawImage* BackgroundImageComponent;
	UUIComp_DrawImage* FillImageComponent;
	UUIComp_DrawImage* OverlayImageComponent;
	BITFIELD bDrawOverlay:1;
	FUIDataStoreBinding DataSource;
	FUIRangeData ProgressBarValue;
	EUIOrientation ProgressBarOrientation;

	void Render_Widget(FCanvas* Canvas) override;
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

	DECLARE_CLASS(UUIProgressBar, UUIObject, 0, Engine)
	NO_DEFAULT_CONSTRUCTOR(UUIProgressBar)

protected:
	void InitializeWidgetComponents() override;

};
#endif
