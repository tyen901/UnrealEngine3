#pragma once

#if UE3_RETAIL_TD
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIDynamicFieldProvider : public UUIDataProvider
{
public:
	typedef TMap<FName, TArray<FString>> FCollectionColumns;
	typedef TMap<FName, FCollectionColumns> FCollectionFields;

	TArrayNoInit<FUIProviderScriptFieldValue> PersistentDataFields;
	TArrayNoInit<FUIProviderScriptFieldValue> RuntimeDataFields;
	FCollectionFields PersistentCollectionData;
	FCollectionFields RuntimeCollectionData;

	virtual void InitializeRuntimeFields();
	virtual INT FindFieldIndex(FName FieldName, UBOOL bSearchPersistentFields = FALSE) const;
	virtual UBOOL RemoveField(FName FieldName);
	virtual UBOOL ClearFields(UBOOL bReinitializeRuntimeFields);
	virtual void SavePersistentProviderData();
	UBOOL GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex = INDEX_NONE) override;
	UBOOL SetFieldValue(const FString& FieldName, const FUIProviderFieldValue& FieldValue, INT ArrayIndex = INDEX_NONE) override;

	DECLARE_CLASS(UUIDynamicFieldProvider, UUIDataProvider, CLASS_Config | CLASS_PerObjectConfig, Engine)
	static const TCHAR* StaticConfigName() { return TEXT("UI"); }

private:
	TArray<FUIProviderScriptFieldValue>& GetDataFields(UBOOL bPersistent = FALSE);
	const TArray<FUIProviderScriptFieldValue>& GetDataFields(UBOOL bPersistent = FALSE) const;
};
#endif
