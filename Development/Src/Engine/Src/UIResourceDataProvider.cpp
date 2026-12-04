/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD

static_assert(sizeof(UUIPropertyDataProvider) == 0x64);
static_assert(offsetof(UUIPropertyDataProvider, ComplexPropertyTypes) == 0x58);
static_assert(sizeof(UUIResourceDataProvider) == 0x68);

IMPLEMENT_CLASS(UUIPropertyDataProvider)
IMPLEMENT_CLASS(UUIResourceDataProvider)

namespace UE3::RetailEngine
{
UClass* StaticClassUIPropertyDataProvider()
{
	return UUIPropertyDataProvider::StaticClass();
}

UClass* StaticClassUIResourceDataProvider()
{
	return UUIResourceDataProvider::StaticClass();
}
}

namespace
{
UBOOL IsUIRangeProperty(const UStructProperty* Property)
{
	static UScriptStruct* const RangeStruct = FindObject<UScriptStruct>(UUIRoot::StaticClass(), TEXT("UIRangeData"));
	return Property && Property->Struct && RangeStruct && Property->Struct->IsChildOf(RangeStruct);
}

UBOOL IsResourceProperty(const UProperty* Property)
{
	return Property && Property->GetOwnerClass()->IsChildOf(UUIResourceDataProvider::StaticClass());
}

UBOOL HasScriptFieldValue(const FUIProviderScriptFieldValue& Value)
{
	switch (Value.PropertyType)
	{
	case DATATYPE_Property:
		return !Value.StringValue.IsEmpty() || Value.ImageValue != NULL;
	case DATATYPE_RangeProperty:
		return Value.RangeValue.HasValue();
	case DATATYPE_Collection:
	case DATATYPE_ProviderCollection:
		return Value.ArrayValue.Num() > 0;
	default:
		return FALSE;
	}
}
}

namespace
{
struct FDataBindingPropertyOrder
{
	static INT Compare(const UProperty* A, const UProperty* B)
	{
		return appStricmp(*A->GetName(), *B->GetName());
	}
};

void SortDataBindingProperties(TArray<UProperty*>& Properties)
{
	if (Properties.Num() > 1)
	{
		Sort<UProperty*, FDataBindingPropertyOrder>(Properties.GetData(), Properties.Num());
	}
}

UProperty* FindBoundProperty(const UObject* Source, const FString& Field)
{
	const FName Tag(*Field, FNAME_Find);
	return Source != NULL && Tag != NAME_None ? FindField<UProperty>(Source->GetClass(), Tag) : NULL;
}

UBOOL IsSurfaceProperty(UProperty* Property)
{
	const UObjectProperty* ObjectProperty = Cast<UObjectProperty>(Property);
	return ObjectProperty != NULL && ObjectProperty->PropertyClass->IsChildOf(USurface::StaticClass());
}

BYTE* GetBoundPropertyData(UObject* Source, const UProperty* Property, INT ArrayIndex)
{
	BYTE* Data = reinterpret_cast<BYTE*>(Source) + Property->Offset;
	return ArrayIndex == INDEX_NONE ? Data : Data + ArrayIndex * Property->ElementSize;
}
}

void UUIPropertyDataProvider::CollectDataBindingProperties(const UClass* SourceClass, TArray<UProperty*>& OutProperties)
{
	if (SourceClass != NULL)
	{
		for (UProperty* Property = SourceClass->PropertyLink; Property; Property = Property->PropertyLinkNext)
		{
			if (Property->HasAnyPropertyFlags(CPF_DataBinding))
			{
				OutProperties.AddUniqueItem(Property);
			}
		}
	}
}

void UUIPropertyDataProvider::AppendDataBindingFields(TArray<UProperty*>& Properties,
	TArray<FUIDataProviderField>& OutFields)
{
	SortDataBindingProperties(Properties);
	for (INT Index = 0; Index < Properties.Num(); ++Index)
	{
		OutFields.AddItem(FUIDataProviderField{Properties(Index)->GetFName(), DATATYPE_Property, {}});
	}
}

UBOOL UUIPropertyDataProvider::CanSupportProperty(const UProperty* Property) const
{
	return Property && ComplexPropertyTypes.FindItemIndex(Property->GetClass()) == INDEX_NONE;
}

UBOOL UUIPropertyDataProvider::eventGetCustomPropertyValue(FUIProviderScriptFieldValue& PropertyValue, INT ArrayIndex)
{
	struct FParameters
	{
		FUIProviderScriptFieldValue PropertyValue;
		INT ArrayIndex;
		UBOOL ReturnValue;
	};
	static_assert(sizeof(FParameters) == 0x44);
	FParameters Params{PropertyValue, ArrayIndex, FALSE};
	ProcessEvent(FindFunctionChecked(ENGINE_GetCustomPropertyValue), &Params);
	PropertyValue = Params.PropertyValue;
	return Params.ReturnValue;
}

UBOOL UUIDynamicDataProvider::GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	UProperty* Property = FindBoundProperty(DataSource, FieldName);
	if (Property == NULL)
	{
		return FALSE;
	}
	if (!CanSupportProperty(Property))
	{
		FUIProviderScriptFieldValue Value;
		Value.PropertyTag = Property->GetFName();
		Value.PropertyType = DATATYPE_MAX;
		if (!eventGetCustomPropertyValue(Value, ArrayIndex))
		{
			return FALSE;
		}
		if (Value.PropertyType == DATATYPE_MAX)
		{
			Value.PropertyType = DATATYPE_Property;
		}
		static_cast<FUIProviderScriptFieldValue&>(FieldValue) = Value;
		FieldValue.CustomStringNode = NULL;
		return HasScriptFieldValue(Value);
	}

	const BYTE* Data = GetBoundPropertyData(DataSource, Property, ArrayIndex);
	FieldValue.PropertyTag = FName(*FieldName);
	FieldValue.PropertyType = DATATYPE_Property;
	if (IsSurfaceProperty(Property))
	{
		FieldValue.ImageValue = *reinterpret_cast<USurface* const*>(Data);
	}
	else if (IsUIRangeProperty(Cast<UStructProperty>(Property)))
	{
		FieldValue.PropertyType = DATATYPE_RangeProperty;
		FieldValue.RangeValue = *reinterpret_cast<const FUIRangeData*>(Data);
	}
	else
	{
		FString Text;
		const INT PortFlags = Property->HasAnyPropertyFlags(CPF_Edit) ? PPF_Localized : 0;
		Property->ExportTextItem(Text, Data, NULL, this, PortFlags);
		FieldValue.StringValue = Text;
	}
	return TRUE;
}

UBOOL UUIDynamicDataProvider::SetFieldValue(const FString& FieldName,
	const FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	if (DataSource == NULL || !HasScriptFieldValue(FieldValue))
	{
		return FALSE;
	}
	UProperty* Property = FindBoundProperty(DataSource, FieldName);
	if (Property == NULL || !CanSupportProperty(Property))
	{
		return FALSE;
	}

	BYTE* Data = GetBoundPropertyData(DataSource, Property, ArrayIndex);
	if (IsSurfaceProperty(Property))
	{
		*reinterpret_cast<USurface**>(Data) = FieldValue.ImageValue;
	}
	else if (IsUIRangeProperty(Cast<UStructProperty>(Property)))
	{
		*reinterpret_cast<FUIRangeData*>(Data) = FieldValue.RangeValue;
	}
	else
	{
		Property->ImportText(*FieldValue.StringValue, Data, PPF_Localized, this);
	}
	return TRUE;
}

void UUIDynamicDataProvider::CollectSupportedDataBindingProperties(TArray<UProperty*>& OutProperties)
{
	if (DataSource != NULL)
	{
		CollectDataBindingProperties(DataSource->GetClass(), OutProperties);
	}
	else if (GIsEditor && DataClass != NULL)
	{
		struct FValidationParameters
		{
			UClass* DataSourceClass;
			UBOOL ReturnValue;
		};
		static const FName EventName(TEXT("IsValidDataSourceClass"));
		for (TObjectIterator<UClass> Candidate; Candidate; ++Candidate)
		{
			if (Candidate->IsChildOf(DataClass))
			{
				FValidationParameters Params{*Candidate, FALSE};
				ProcessEvent(FindFunctionChecked(EventName), &Params);
				if (Params.ReturnValue)
				{
					CollectDataBindingProperties(*Candidate, OutProperties);
				}
			}
		}
	}
}

void UUIDynamicDataProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	TArray<UProperty*> Properties;
	CollectSupportedDataBindingProperties(Properties);
	AppendDataBindingFields(Properties, OutFields);
}

void UUIDynamicDataProvider::GetElementCellTags(FName FieldName, TMap<FName, FString>& OutTags)
{
	if (FieldName != NAME_None)
	{
		return;
	}

	TArray<UProperty*> Properties;
	CollectSupportedDataBindingProperties(Properties);
	SortDataBindingProperties(Properties);
	for (INT Index = 0; Index < Properties.Num(); ++Index)
	{
		const UProperty* Property = Properties(Index);
		OutTags.Set(Property->GetFName(), Property->GetFriendlyName());
	}
}

FString UUIDynamicDataProvider::GenerateFillerData(const FString& Field)
{
	UProperty* Property = FindBoundProperty(DataSource, Field);
	if (Property == NULL)
	{
		return FString();
	}
	if (!CanSupportProperty(Property))
	{
		return Super::GenerateFillerData(Field);
	}
	if (IsSurfaceProperty(Property))
	{
		return TEXT("{IMAGE}");
	}
	return FString::Printf(TEXT("An example %s value"), *Property->GetName());
}

UBOOL UUIResourceDataProvider::GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT)
{
	const FName Tag(*FieldName, FNAME_Find);
	return Tag != NAME_None && GetCellFieldValue(NAME_None, Tag, INDEX_NONE, FieldValue, INDEX_NONE);
}

void UUIResourceDataProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	for (UProperty* Property = GetClass()->PropertyLink; IsResourceProperty(Property); Property = Property->PropertyLinkNext)
	{
		if (CanSupportProperty(Property))
			OutFields.AddItem(FUIDataProviderField{Property->GetFName(), DATATYPE_Property, {}});
	}
	Super::GetSupportedDataFields(OutFields);
}

void UUIResourceDataProvider::GetElementCellTags(FName, TMap<FName, FString>& OutTags)
{
	OutTags.Empty();
	for (UProperty* Property = GetClass()->PropertyLink; IsResourceProperty(Property); Property = Property->PropertyLinkNext)
	{
		if (CanSupportProperty(Property))
		{
			const FString FriendlyName = Property->GetFriendlyName();
			OutTags.Set(Property->GetFName(), FriendlyName);
		}
	}
}

UBOOL UUIResourceDataProvider::GetCellFieldType(FName, const FName& CellTag, BYTE& OutFieldType)
{
	UProperty* Property = FindField<UProperty>(GetClass(), CellTag);
	if (!Property)
		return FALSE;

	OutFieldType = Cast<UArrayProperty>(Property) ? DATATYPE_Collection
		: IsUIRangeProperty(Cast<UStructProperty>(Property)) ? DATATYPE_RangeProperty : DATATYPE_Property;
	return TRUE;
}

UBOOL UUIResourceDataProvider::GetCellFieldValue(FName, const FName& CellTag, INT,
	FUIProviderFieldValue& OutValue, INT ArrayIndex)
{
	for (UProperty* Property = GetClass()->PropertyLink; IsResourceProperty(Property); Property = Property->PropertyLinkNext)
	{
		if (Property->GetFName() != CellTag)
			continue;

		if (!CanSupportProperty(Property))
		{
			FUIProviderScriptFieldValue Value;
			Value.PropertyTag = Property->GetFName();
			Value.PropertyType = DATATYPE_MAX;
			if (!eventGetCustomPropertyValue(Value, ArrayIndex))
				return FALSE;
			if (Value.PropertyType == DATATYPE_MAX)
				Value.PropertyType = DATATYPE_Property;
			static_cast<FUIProviderScriptFieldValue&>(OutValue) = Value;
			OutValue.CustomStringNode = NULL;
			return HasScriptFieldValue(Value);
		}

		const BYTE* Data = reinterpret_cast<const BYTE*>(this) + Property->Offset;
		if (ArrayIndex != INDEX_NONE)
			Data += ArrayIndex * Property->ElementSize;

		OutValue.PropertyTag = CellTag;
		OutValue.PropertyType = DATATYPE_Property;
		if (UObjectProperty* ObjectProperty = Cast<UObjectProperty>(Property))
		{
			if (ObjectProperty->PropertyClass->IsChildOf(USurface::StaticClass()))
			{
				OutValue.ImageValue = *reinterpret_cast<USurface* const*>(Data);
				return TRUE;
			}
		}
		if (IsUIRangeProperty(Cast<UStructProperty>(Property)))
		{
			OutValue.PropertyType = DATATYPE_RangeProperty;
			OutValue.RangeValue = *reinterpret_cast<const FUIRangeData*>(Data);
			return TRUE;
		}
		FString Value;
		Property->ExportTextItem(Value, Data, NULL, this, PPF_Localized);
		OutValue.StringValue = Value;
		return TRUE;
	}
	return FALSE;
}

#endif
