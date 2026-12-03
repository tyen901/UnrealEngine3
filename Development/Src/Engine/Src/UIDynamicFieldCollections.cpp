#include "EnginePrivate.h"
#include "UIDynamicFieldProvider.h"

#if UE3_RETAIL_TD
UUIDynamicFieldProvider::FCollectionFields& UUIDynamicFieldProvider::GetCollectionFields(UBOOL bPersistent)
{
	return GIsGame && !bPersistent ? RuntimeCollectionData : PersistentCollectionData;
}

UUIDynamicFieldProvider::FCollectionColumns* UUIDynamicFieldProvider::FindCollectionField(FName FieldName, UBOOL bPersistent)
{
	if (FieldName == NAME_None)
	{
		return NULL;
	}
	return GetCollectionFields(bPersistent).Find(FieldName);
}

UBOOL UUIDynamicFieldProvider::GetCollectionValueSchema(FName FieldName, TArray<FName>& OutCellTagArray, UBOOL bPersistent)
{
	const FCollectionColumns* Columns = FindCollectionField(FieldName, bPersistent);
	if (!Columns)
	{
		return FALSE;
	}
	for (FCollectionColumns::TConstIterator It(*Columns); It; ++It)
	{
		OutCellTagArray.AddItem(It.Key());
	}
	return TRUE;
}

UBOOL UUIDynamicFieldProvider::GetCollectionValueArray(
	FName FieldName, TArray<FString>& OutDataValueArray, UBOOL bPersistent, FName CellTag)
{
	const FCollectionColumns* Columns = FindCollectionField(FieldName, bPersistent);
	if (!Columns)
	{
		return FALSE;
	}
	if (const TArray<FString>* Values = Columns->Find(CellTag == NAME_None ? FieldName : CellTag))
	{
		OutDataValueArray = *Values;
	}
	return TRUE;
}

UBOOL UUIDynamicFieldProvider::SetCollectionValueArray(
	FName FieldName, const TArray<FString>& CollectionValues, UBOOL bClearExisting, INT, UBOOL bPersistent, FName CellTag)
{
	if (FieldName == NAME_None)
	{
		return FALSE;
	}

	if (CellTag == NAME_None)
	{
		CellTag = FieldName;
	}
	FCollectionFields& Fields = GetCollectionFields(bPersistent);
	FCollectionColumns* Columns = Fields.Find(FieldName);
	if (Columns)
	{
		if (!bClearExisting || !ClearCollectionValueArray(FieldName, bPersistent, CellTag))
		{
			return FALSE;
		}
	}
	else
	{
		Columns = &Fields.Set(FieldName, FCollectionColumns());
	}

	Columns->Set(CellTag, CollectionValues);
	return TRUE;
}

UBOOL UUIDynamicFieldProvider::InsertCollectionValue(
	FName FieldName, const FString& NewValue, INT InsertIndex, UBOOL bPersistent, UBOOL bAllowDuplicateValues, FName CellTag)
{
	if (FieldName == NAME_None)
	{
		return FALSE;
	}

	FCollectionColumns& Columns = GetCollectionFields(bPersistent).FindOrAdd(FieldName);
	TArray<FString>& Values = Columns.FindOrAdd(CellTag == NAME_None ? FieldName : CellTag);
	if (bAllowDuplicateValues || Values.FindItemIndex(NewValue) == INDEX_NONE)
	{
		if (InsertIndex == INDEX_NONE)
		{
			Values.AddItem(NewValue);
		}
		else
		{
			Values.InsertItem(NewValue, InsertIndex);
		}
	}
	return TRUE;
}

UBOOL UUIDynamicFieldProvider::RemoveCollectionValue(
	FName FieldName, const FString& ValueToRemove, UBOOL bPersistent, FName CellTag)
{
	if (FieldName == NAME_None)
	{
		return FALSE;
	}
	FCollectionColumns* Columns = FindCollectionField(FieldName, bPersistent);
	if (!Columns)
	{
		return TRUE;
	}
	TArray<FString>* Values = Columns->Find(CellTag == NAME_None ? FieldName : CellTag);
	return Values && Values->RemoveItem(ValueToRemove) != 0;
}

UBOOL UUIDynamicFieldProvider::RemoveCollectionValueByIndex(
	FName FieldName, INT ValueIndex, UBOOL bPersistent, FName CellTag)
{
	FCollectionColumns* Columns = FindCollectionField(FieldName, bPersistent);
	if (!Columns)
	{
		return FALSE;
	}
	TArray<FString>* Values = Columns->Find(CellTag == NAME_None ? FieldName : CellTag);
	if (ValueIndex < 0 || ValueIndex >= Values->Num())
	{
		return FALSE;
	}
	Values->Remove(ValueIndex);
	return TRUE;
}

UBOOL UUIDynamicFieldProvider::ReplaceCollectionValue(
	FName FieldName, const FString& CurrentValue, const FString& NewValue, UBOOL bPersistent, FName CellTag)
{
	FCollectionColumns* Columns = FindCollectionField(FieldName, bPersistent);
	TArray<FString>* Values = Columns ? Columns->Find(CellTag == NAME_None ? FieldName : CellTag) : NULL;
	const INT Index = Values ? Values->FindItemIndex(CurrentValue) : INDEX_NONE;
	if (Index == INDEX_NONE)
	{
		return FALSE;
	}
	(*Values)(Index) = NewValue;
	return TRUE;
}

UBOOL UUIDynamicFieldProvider::ReplaceCollectionValueByIndex(
	FName FieldName, INT ValueIndex, const FString& NewValue, UBOOL bPersistent, FName CellTag)
{
	FCollectionColumns* Columns = FindCollectionField(FieldName, bPersistent);
	TArray<FString>* Values = Columns ? Columns->Find(CellTag == NAME_None ? FieldName : CellTag) : NULL;
	if (!Values || !Values->IsValidIndex(ValueIndex))
	{
		return FALSE;
	}
	(*Values)(ValueIndex) = NewValue;
	return TRUE;
}

UBOOL UUIDynamicFieldProvider::ClearCollectionValueArray(FName FieldName, UBOOL bPersistent, FName CellTag)
{
	if (FieldName == NAME_None)
	{
		return FALSE;
	}

	FCollectionFields& Fields = GetCollectionFields(bPersistent);
	if (FCollectionColumns* Columns = Fields.Find(FieldName))
	{
		if (CellTag == NAME_None)
		{
			return Fields.Remove(FieldName) > 0;
		}
		Columns->Remove(CellTag);
	}
	return TRUE;
}

UBOOL UUIDynamicFieldProvider::GetCollectionValue(
	FName FieldName, INT ValueIndex, FString& OutValue, UBOOL bPersistent, FName CellTag)
{
	const FCollectionColumns* Columns = FindCollectionField(FieldName, bPersistent);
	const TArray<FString>* Values = Columns ? Columns->Find(CellTag == NAME_None ? FieldName : CellTag) : NULL;
	if (!Values || !Values->IsValidIndex(ValueIndex))
	{
		return FALSE;
	}
	OutValue = (*Values)(ValueIndex);
	return TRUE;
}

INT UUIDynamicFieldProvider::FindCollectionValueIndex(
	FName FieldName, const FString& ValueToFind, UBOOL bPersistent, FName CellTag)
{
	const FCollectionColumns* Columns = FindCollectionField(FieldName, bPersistent);
	const TArray<FString>* Values = Columns ? Columns->Find(CellTag == NAME_None ? FieldName : CellTag) : NULL;
	return Values ? Values->FindItemIndex(ValueToFind) : INDEX_NONE;
}
#endif
