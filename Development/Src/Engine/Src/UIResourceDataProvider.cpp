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
