#pragma once

#if UE3_RETAIL_TD
#include "UICompDrawImage.h"
#include "EngineUIPrivateClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIImage : public UUIObject, public IUIDataStorePublisher
{
public:
	FUIDataStoreBinding ImageDataSource;
	UUIComp_DrawImage* ImageComponent;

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
	virtual void SetImageValue(USurface* Surface);

	DECLARE_FUNCTION(execSetDataStoreBinding);
	DECLARE_FUNCTION(execGetDataStoreBinding);
	DECLARE_FUNCTION(execRefreshSubscriberValue);
	DECLARE_FUNCTION(execNotifyDataStoreValueUpdated);
	DECLARE_FUNCTION(execGetBoundDataStores);
	DECLARE_FUNCTION(execClearBoundDataStores);
	DECLARE_FUNCTION(execSaveSubscriberValue);

	DECLARE_CLASS(UUIImage, UUIObject, CLASS_Placeable | CLASS_HasComponents | CLASS_HasInstancedProps, Engine)

protected:
	void InitializeWidgetComponents() override;
};
#endif
