#include "EnginePrivate.h"
#include "UIDynamicFieldProvider.h"

#if UE3_RETAIL_TD
static_assert(sizeof(UUIDynamicFieldProvider) == 0xe8);
static_assert(offsetof(UUIDynamicFieldProvider, PersistentDataFields) == 0x58);
static_assert(offsetof(UUIDynamicFieldProvider, RuntimeDataFields) == 0x64);
static_assert(offsetof(UUIDynamicFieldProvider, PersistentCollectionData) == 0x70);
static_assert(offsetof(UUIDynamicFieldProvider, RuntimeCollectionData) == 0xac);

TArray<FUIProviderScriptFieldValue>& UUIDynamicFieldProvider::GetDataFields(UBOOL bPersistent)
{
	return GIsGame && !bPersistent ? RuntimeDataFields : PersistentDataFields;
}

const TArray<FUIProviderScriptFieldValue>& UUIDynamicFieldProvider::GetDataFields(UBOOL bPersistent) const
{
	return GIsGame && !bPersistent ? RuntimeDataFields : PersistentDataFields;
}

void UUIDynamicFieldProvider::InitializeRuntimeFields()
{
	if (GIsGame && RuntimeDataFields.Num() == 0)
	{
		RuntimeDataFields.Append(PersistentDataFields);
	}
}

INT UUIDynamicFieldProvider::FindFieldIndex(FName FieldName, UBOOL bSearchPersistentFields) const
{
	const TArray<FUIProviderScriptFieldValue>& Fields = GetDataFields(bSearchPersistentFields);
	for (INT Index = 0; Index < Fields.Num(); ++Index)
	{
		if (Fields(Index).PropertyTag == FieldName)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

UBOOL UUIDynamicFieldProvider::RemoveField(FName FieldName)
{
	if (FieldName == NAME_None)
	{
		return FALSE;
	}

	const INT Index = FindFieldIndex(FieldName);
	if (Index == INDEX_NONE)
	{
		return FALSE;
	}
	GetDataFields().Remove(Index);
	return TRUE;
}

UBOOL UUIDynamicFieldProvider::ClearFields(UBOOL bReinitializeRuntimeFields)
{
	GetDataFields().Empty();
	if (GIsGame && bReinitializeRuntimeFields == TRUE)
	{
		InitializeRuntimeFields();
	}
	return TRUE;
}

UBOOL UUIDynamicFieldProvider::GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT)
{
	if (FieldName.Len() == 0)
	{
		return FALSE;
	}
	const INT Index = FindFieldIndex(FName(*FieldName));
	if (Index == INDEX_NONE)
	{
		return FALSE;
	}

	static_cast<FUIProviderScriptFieldValue&>(FieldValue) = GetDataFields()(Index);
	FieldValue.CustomStringNode = NULL;
	return TRUE;
}

UBOOL UUIDynamicFieldProvider::SetFieldValue(const FString& FieldName, const FUIProviderFieldValue& FieldValue, INT)
{
	if (FieldName.Len() == 0)
	{
		return FALSE;
	}
	const FName FieldTag(*FieldName);
	const INT Index = FindFieldIndex(FieldTag);
	if (Index == INDEX_NONE)
	{
		return FALSE;
	}

	FUIProviderScriptFieldValue& Stored = GetDataFields()(Index);
	Stored = FieldValue;
	Stored.PropertyTag = FieldTag;
	return TRUE;
}

void UUIDynamicFieldProvider::SavePersistentProviderData()
{
	if (GIsGame)
	{
		for (INT Index = 0; Index < PersistentDataFields.Num(); ++Index)
		{
			FUIProviderScriptFieldValue& PersistentValue = PersistentDataFields(Index);
			const INT RuntimeIndex = FindFieldIndex(PersistentValue.PropertyTag);
			if (RuntimeIndex != INDEX_NONE)
			{
				PersistentValue = RuntimeDataFields(RuntimeIndex);
			}
		}
	}
	SaveConfig();
}
#endif
