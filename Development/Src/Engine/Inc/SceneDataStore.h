#pragma once

#if UE3_RETAIL_TD
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIScene;
class UUIDynamicFieldProvider;

class USceneDataStore : public UUIDataStore, public IUIListElementProvider, public IUIListElementCellProvider
{
public:
	UUIScene* OwnerScene;
	UUIDynamicFieldProvider* SceneDataProvider;

	void InitializeDataStore() override;
	UBOOL GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex = INDEX_NONE) override;
	UBOOL SetFieldValue(const FString& FieldName, const FUIProviderFieldValue& FieldValue, INT ArrayIndex = INDEX_NONE) override;
	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;
	UUIDataProvider* GetDefaultDataProvider() override;
	TScriptInterface<IUIListElementProvider> ResolveListElementProvider(const FString& PropertyName) override;

	UObject* GetUObjectInterfaceUIListElementProvider() override { return this; }
	TArray<FName> GetElementProviderTags() override;
	INT GetElementCount(FName FieldName) override;
	UBOOL GetListElements(FName FieldName, TArray<INT>& OutElements) override;
	TScriptInterface<IUIListElementCellProvider> GetElementCellSchemaProvider(FName FieldName) override;
	TScriptInterface<IUIListElementCellProvider> GetElementCellValueProvider(FName FieldName, INT ListIndex) override;

	UObject* GetUObjectInterfaceUIListElementCellProvider() override { return this; }
	void GetElementCellTags(FName FieldName, TMap<FName, FString>& OutTags) override;
	UBOOL GetCellFieldType(FName FieldName, const FName& CellTag, BYTE& OutFieldType) override;
	UBOOL GetCellFieldValue(FName FieldName, const FName& CellTag, INT ListIndex,
		FUIProviderFieldValue& OutValue, INT ArrayIndex = INDEX_NONE) override;

	DECLARE_CLASS(USceneDataStore, UUIDataStore, 0, Engine)
};
#endif
