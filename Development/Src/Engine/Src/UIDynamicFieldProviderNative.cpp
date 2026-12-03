#include "EnginePrivate.h"
#include "UIDynamicFieldProvider.h"

#if UE3_RETAIL_TD
#include "UnCoreNative.h"

DECLARE_FUNCTION(UUIDynamicFieldProvider::execFindCollectionValueIndex)
{
	P_GET_NAME(FieldName);
	P_GET_STR_REF(ValueToFind);
	P_GET_UBOOL_OPTX(bPersistent,FALSE);
	P_GET_NAME_OPTX(CellTag,NAME_None);
	P_FINISH;
	*(INT*)Result = FindCollectionValueIndex(FieldName, ValueToFind, bPersistent, CellTag);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execGetCollectionValue)
{
	P_GET_NAME(FieldName);
	P_GET_INT(ValueIndex);
	P_GET_STR_REF(OutValue);
	P_GET_UBOOL_OPTX(bPersistent,FALSE);
	P_GET_NAME_OPTX(CellTag,NAME_None);
	P_FINISH;
	*(UBOOL*)Result = GetCollectionValue(FieldName, ValueIndex, OutValue, bPersistent, CellTag);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execClearCollectionValueArray)
{
	P_GET_NAME(FieldName);
	P_GET_UBOOL_OPTX(bPersistent,FALSE);
	P_GET_NAME_OPTX(CellTag,NAME_None);
	P_FINISH;
	*(UBOOL*)Result = ClearCollectionValueArray(FieldName, bPersistent, CellTag);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execReplaceCollectionValueByIndex)
{
	P_GET_NAME(FieldName);
	P_GET_INT(ValueIndex);
	P_GET_STR_REF(NewValue);
	P_GET_UBOOL_OPTX(bPersistent,FALSE);
	P_GET_NAME_OPTX(CellTag,NAME_None);
	P_FINISH;
	*(UBOOL*)Result = ReplaceCollectionValueByIndex(FieldName, ValueIndex, NewValue, bPersistent, CellTag);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execReplaceCollectionValue)
{
	P_GET_NAME(FieldName);
	P_GET_STR_REF(CurrentValue);
	P_GET_STR_REF(NewValue);
	P_GET_UBOOL_OPTX(bPersistent,FALSE);
	P_GET_NAME_OPTX(CellTag,NAME_None);
	P_FINISH;
	*(UBOOL*)Result = ReplaceCollectionValue(FieldName, CurrentValue, NewValue, bPersistent, CellTag);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execRemoveCollectionValueByIndex)
{
	P_GET_NAME(FieldName);
	P_GET_INT(ValueIndex);
	P_GET_UBOOL_OPTX(bPersistent,FALSE);
	P_GET_NAME_OPTX(CellTag,NAME_None);
	P_FINISH;
	*(UBOOL*)Result = RemoveCollectionValueByIndex(FieldName, ValueIndex, bPersistent, CellTag);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execRemoveCollectionValue)
{
	P_GET_NAME(FieldName);
	P_GET_STR_REF(ValueToRemove);
	P_GET_UBOOL_OPTX(bPersistent,FALSE);
	P_GET_NAME_OPTX(CellTag,NAME_None);
	P_FINISH;
	*(UBOOL*)Result = RemoveCollectionValue(FieldName, ValueToRemove, bPersistent, CellTag);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execInsertCollectionValue)
{
	P_GET_NAME(FieldName);
	P_GET_STR_REF(NewValue);
	P_GET_INT_OPTX(InsertIndex,INDEX_NONE);
	P_GET_UBOOL_OPTX(bPersistent,FALSE);
	P_GET_UBOOL_OPTX(bAllowDuplicateValues,FALSE);
	P_GET_NAME_OPTX(CellTag,NAME_None);
	P_FINISH;
	*(UBOOL*)Result = InsertCollectionValue(FieldName, NewValue, InsertIndex, bPersistent, bAllowDuplicateValues, CellTag);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execSetCollectionValueArray)
{
	P_GET_NAME(FieldName);
	P_GET_TARRAY_REF(FString,CollectionValues);
	P_GET_UBOOL_OPTX(bClearExisting,TRUE);
	P_GET_INT_OPTX(InsertIndex,INDEX_NONE);
	P_GET_UBOOL_OPTX(bPersistent,FALSE);
	P_GET_NAME_OPTX(CellTag,NAME_None);
	P_FINISH;
	*(UBOOL*)Result = SetCollectionValueArray(FieldName, CollectionValues, bClearExisting, InsertIndex, bPersistent, CellTag);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execGetCollectionValueArray)
{
	P_GET_NAME(FieldName);
	P_GET_TARRAY_REF(FString,OutDataValueArray);
	P_GET_UBOOL_OPTX(bPersistent,FALSE);
	P_GET_NAME_OPTX(CellTag,NAME_None);
	P_FINISH;
	*(UBOOL*)Result = GetCollectionValueArray(FieldName, OutDataValueArray, bPersistent, CellTag);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execGetCollectionValueSchema)
{
	P_GET_NAME(FieldName);
	P_GET_TARRAY_REF(FName,OutCellTagArray);
	P_GET_UBOOL_OPTX(bPersistent,FALSE);
	P_FINISH;
	*(UBOOL*)Result = GetCollectionValueSchema(FieldName, OutCellTagArray, bPersistent);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execSavePersistentProviderData)
{
	P_FINISH;
	SavePersistentProviderData();
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execSetField)
{
	P_GET_NAME(FieldName);
	P_GET_STRUCT_REF(FUIProviderScriptFieldValue,FieldValue);
	P_GET_UBOOL_OPTX(bChangeExistingOnly,TRUE);
	P_FINISH;
	*(UBOOL*)Result = SetField(FieldName, FieldValue, bChangeExistingOnly);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execGetField)
{
	P_GET_NAME(FieldName);
	P_GET_STRUCT_REF(FUIProviderScriptFieldValue,OutField);
	P_FINISH;
	*(UBOOL*)Result = GetField(FieldName, OutField);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execClearFields)
{
	P_GET_UBOOL_OPTX(bReinitializeRuntimeFields,TRUE);
	P_FINISH;
	*(UBOOL*)Result = ClearFields(bReinitializeRuntimeFields);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execFindFieldIndex)
{
	P_GET_NAME(FieldName);
	P_GET_UBOOL_OPTX(bSearchPersistentFields,FALSE);
	P_FINISH;
	*(INT*)Result = FindFieldIndex(FieldName, bSearchPersistentFields);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execRemoveField)
{
	P_GET_NAME(FieldName);
	P_FINISH;
	*(UBOOL*)Result = RemoveField(FieldName);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execAddField)
{
	P_GET_NAME(FieldName);
	P_GET_BYTE_OPTX(FieldType,DATATYPE_Property);
	P_GET_UBOOL_OPTX(bPersistent,FALSE);
	P_GET_INT_OPTX_REF(OutInsertPosition,INDEX_NONE);
	P_FINISH;
	*(UBOOL*)Result = AddField(FieldName, FieldType, bPersistent, pOutInsertPosition);
}

DECLARE_FUNCTION(UUIDynamicFieldProvider::execInitializeRuntimeFields)
{
	P_FINISH;
	InitializeRuntimeFields();
}

namespace
{
const Native* FindUIDynamicFieldProviderNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Pointer;
	} Entries[] =
	{
		{ TEXT("intUUIDynamicFieldProviderexecFindCollectionValueIndex"), static_cast<Native>(&UUIDynamicFieldProvider::execFindCollectionValueIndex) },
		{ TEXT("intUUIDynamicFieldProviderexecGetCollectionValue"), static_cast<Native>(&UUIDynamicFieldProvider::execGetCollectionValue) },
		{ TEXT("intUUIDynamicFieldProviderexecClearCollectionValueArray"), static_cast<Native>(&UUIDynamicFieldProvider::execClearCollectionValueArray) },
		{ TEXT("intUUIDynamicFieldProviderexecReplaceCollectionValueByIndex"), static_cast<Native>(&UUIDynamicFieldProvider::execReplaceCollectionValueByIndex) },
		{ TEXT("intUUIDynamicFieldProviderexecReplaceCollectionValue"), static_cast<Native>(&UUIDynamicFieldProvider::execReplaceCollectionValue) },
		{ TEXT("intUUIDynamicFieldProviderexecRemoveCollectionValueByIndex"), static_cast<Native>(&UUIDynamicFieldProvider::execRemoveCollectionValueByIndex) },
		{ TEXT("intUUIDynamicFieldProviderexecRemoveCollectionValue"), static_cast<Native>(&UUIDynamicFieldProvider::execRemoveCollectionValue) },
		{ TEXT("intUUIDynamicFieldProviderexecInsertCollectionValue"), static_cast<Native>(&UUIDynamicFieldProvider::execInsertCollectionValue) },
		{ TEXT("intUUIDynamicFieldProviderexecSetCollectionValueArray"), static_cast<Native>(&UUIDynamicFieldProvider::execSetCollectionValueArray) },
		{ TEXT("intUUIDynamicFieldProviderexecGetCollectionValueArray"), static_cast<Native>(&UUIDynamicFieldProvider::execGetCollectionValueArray) },
		{ TEXT("intUUIDynamicFieldProviderexecGetCollectionValueSchema"), static_cast<Native>(&UUIDynamicFieldProvider::execGetCollectionValueSchema) },
		{ TEXT("intUUIDynamicFieldProviderexecSavePersistentProviderData"), static_cast<Native>(&UUIDynamicFieldProvider::execSavePersistentProviderData) },
		{ TEXT("intUUIDynamicFieldProviderexecSetField"), static_cast<Native>(&UUIDynamicFieldProvider::execSetField) },
		{ TEXT("intUUIDynamicFieldProviderexecGetField"), static_cast<Native>(&UUIDynamicFieldProvider::execGetField) },
		{ TEXT("intUUIDynamicFieldProviderexecClearFields"), static_cast<Native>(&UUIDynamicFieldProvider::execClearFields) },
		{ TEXT("intUUIDynamicFieldProviderexecFindFieldIndex"), static_cast<Native>(&UUIDynamicFieldProvider::execFindFieldIndex) },
		{ TEXT("intUUIDynamicFieldProviderexecRemoveField"), static_cast<Native>(&UUIDynamicFieldProvider::execRemoveField) },
		{ TEXT("intUUIDynamicFieldProviderexecAddField"), static_cast<Native>(&UUIDynamicFieldProvider::execAddField) },
		{ TEXT("intUUIDynamicFieldProviderexecInitializeRuntimeFields"), static_cast<Native>(&UUIDynamicFieldProvider::execInitializeRuntimeFields) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Pointer;
		}
	}
	return NULL;
}
}

void InitializeRetailUIDynamicFieldProviderRegistrant(INT& Lookup)
{
	UUIDynamicFieldProvider::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIDynamicFieldProviderNative);
}
#endif
