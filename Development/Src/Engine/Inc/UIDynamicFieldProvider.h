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

	void Serialize(FArchive& Ar) override;
	virtual void InitializeRuntimeFields();
	virtual UBOOL RemoveField(FName FieldName);
	virtual INT FindFieldIndex(FName FieldName, UBOOL bSearchPersistentFields = FALSE) const;
	virtual UBOOL ClearFields(UBOOL bReinitializeRuntimeFields);
	virtual void SavePersistentProviderData();
	virtual UBOOL GetCollectionValueSchema(FName FieldName, TArray<FName>& OutCellTagArray, UBOOL bPersistent);
	virtual UBOOL GetCollectionValueArray(FName FieldName, TArray<FString>& OutDataValueArray, UBOOL bPersistent, FName CellTag);
	virtual UBOOL SetCollectionValueArray(FName FieldName, const TArray<FString>& CollectionValues, UBOOL bClearExisting,
		INT InsertIndex, UBOOL bPersistent, FName CellTag);
	virtual UBOOL InsertCollectionValue(FName FieldName, const FString& NewValue, INT InsertIndex,
		UBOOL bPersistent, UBOOL bAllowDuplicateValues, FName CellTag);
	virtual UBOOL RemoveCollectionValue(FName FieldName, const FString& ValueToRemove, UBOOL bPersistent, FName CellTag);
	virtual UBOOL RemoveCollectionValueByIndex(FName FieldName, INT ValueIndex, UBOOL bPersistent, FName CellTag);
	virtual UBOOL ReplaceCollectionValue(FName FieldName, const FString& CurrentValue, const FString& NewValue,
		UBOOL bPersistent, FName CellTag);
	virtual UBOOL ReplaceCollectionValueByIndex(FName FieldName, INT ValueIndex, const FString& NewValue,
		UBOOL bPersistent, FName CellTag);
	virtual UBOOL ClearCollectionValueArray(FName FieldName, UBOOL bPersistent, FName CellTag);
	virtual UBOOL GetCollectionValue(FName FieldName, INT ValueIndex, FString& OutValue, UBOOL bPersistent, FName CellTag);
	virtual INT FindCollectionValueIndex(FName FieldName, const FString& ValueToFind, UBOOL bPersistent, FName CellTag);
	virtual UBOOL AddField(FName FieldName, BYTE FieldType, UBOOL bPersistent, INT* OutInsertPosition = NULL);
	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;
	UBOOL GetField(FName FieldName, FUIProviderScriptFieldValue& OutField);
	UBOOL SetField(FName FieldName, const FUIProviderScriptFieldValue& FieldValue, UBOOL bChangeExistingOnly);
	UBOOL GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex = INDEX_NONE) override;
	UBOOL SetFieldValue(const FString& FieldName, const FUIProviderFieldValue& FieldValue, INT ArrayIndex = INDEX_NONE) override;

	DECLARE_CLASS(UUIDynamicFieldProvider, UUIDataProvider, CLASS_Config | CLASS_PerObjectConfig, Engine)
	static const TCHAR* StaticConfigName() { return TEXT("UI"); }

	DECLARE_FUNCTION(execFindCollectionValueIndex);
	DECLARE_FUNCTION(execGetCollectionValue);
	DECLARE_FUNCTION(execClearCollectionValueArray);
	DECLARE_FUNCTION(execReplaceCollectionValueByIndex);
	DECLARE_FUNCTION(execReplaceCollectionValue);
	DECLARE_FUNCTION(execRemoveCollectionValueByIndex);
	DECLARE_FUNCTION(execRemoveCollectionValue);
	DECLARE_FUNCTION(execInsertCollectionValue);
	DECLARE_FUNCTION(execSetCollectionValueArray);
	DECLARE_FUNCTION(execGetCollectionValueArray);
	DECLARE_FUNCTION(execGetCollectionValueSchema);
	DECLARE_FUNCTION(execSavePersistentProviderData);
	DECLARE_FUNCTION(execSetField);
	DECLARE_FUNCTION(execGetField);
	DECLARE_FUNCTION(execClearFields);
	DECLARE_FUNCTION(execFindFieldIndex);
	DECLARE_FUNCTION(execRemoveField);
	DECLARE_FUNCTION(execAddField);
	DECLARE_FUNCTION(execInitializeRuntimeFields);

private:
	FCollectionFields& GetCollectionFields(UBOOL bPersistent);
	FCollectionColumns* FindCollectionField(FName FieldName, UBOOL bPersistent);
	TArray<FUIProviderScriptFieldValue>& GetDataFields(UBOOL bPersistent = FALSE);
	const TArray<FUIProviderScriptFieldValue>& GetDataFields(UBOOL bPersistent = FALSE) const;
};
#endif
