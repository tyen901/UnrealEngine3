#pragma once

#if UE3_RETAIL_TD
#include "UICompDrawString.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIStringRenderer : public UInterface
{
public:
	DECLARE_ABSTRACT_CLASS(UUIStringRenderer, UInterface, CLASS_Interface, Engine)
	NO_DEFAULT_CONSTRUCTOR(UUIStringRenderer)
};

class IUIStringRenderer
{
protected:
	virtual ~IUIStringRenderer() {}
public:
	typedef UUIStringRenderer UClassType;
	virtual UObject* GetUObjectInterfaceUIStringRenderer() = 0;
	virtual void SetTextAlignment(EUIAlignment Horizontal, EUIAlignment Vertical) = 0;
};

class UUILabel : public UUIObject, public IUIDataStoreSubscriber, public IUIStringRenderer
{
public:
	FUIDataStoreBinding DataSource;
	UUIComp_DrawString* StringRenderComponent;
	UUIComp_DrawImage* LabelBackground;

	UObject* GetUObjectInterfaceUIDataStoreSubscriber() override { return this; }
	UObject* GetUObjectInterfaceUIStringRenderer() override { return this; }
	void SetTextAlignment(EUIAlignment Horizontal, EUIAlignment Vertical) override;
	void SetDataStoreBinding(const FString& MarkupText, INT BindingIndex = INDEX_NONE) override;
	FString GetDataStoreBinding(INT BindingIndex = INDEX_NONE) const override;
	UBOOL RefreshSubscriberValue(INT BindingIndex = INDEX_NONE) override;
	void NotifyDataStoreValueUpdated(UUIDataStore* SourceDataStore, UBOOL bValuesInvalidated,
		FName PropertyTag, UUIDataProvider* SourceProvider, INT ArrayIndex) override;
	void GetBoundDataStores(TArray<UUIDataStore*>& OutBoundDataStores) override;
	void ClearBoundDataStores() override;

	void Render_Widget(FCanvas* Canvas) override;
	void ResolveFacePosition(EUIWidgetFace Face) override;
	void Initialize(UUIScene* InOwnerScene, UUIObject* InOwner) override;
	void InitializeWidgetComponents() override;
	void SetValue(const FString& Value);

	DECLARE_FUNCTION(execSetValue);
	DECLARE_FUNCTION(execSetTextAlignment);
	DECLARE_FUNCTION(execSetDataStoreBinding);
	DECLARE_FUNCTION(execGetDataStoreBinding);
	DECLARE_FUNCTION(execRefreshSubscriberValue);
	DECLARE_FUNCTION(execNotifyDataStoreValueUpdated);
	DECLARE_FUNCTION(execGetBoundDataStores);
	DECLARE_FUNCTION(execClearBoundDataStores);

	DECLARE_CLASS(UUILabel, UUIObject, CLASS_HasComponents | CLASS_HasInstancedProps, Engine)
};
#endif
