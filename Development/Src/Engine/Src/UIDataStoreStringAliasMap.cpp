#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD
static_assert(sizeof(FUIMenuInputMap) == 0x1c);
static_assert(sizeof(UUIDataStore_StringAliasMap) == 0xc4);
static_assert(offsetof(UUIDataStore_StringAliasMap, MenuInputMapArray) == 0x78);
static_assert(offsetof(UUIDataStore_StringAliasMap, MenuInputSets) == 0x84);
static_assert(offsetof(UUIDataStore_StringAliasMap, PlayerIndex) == 0xc0);

IMPLEMENT_CLASS(UUIDataStore_StringAliasMap);

#include "UIDataStoreStringAliasMap.inl"

UBOOL UUIDataStore_StringAliasMap::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT)
{
	if (GetStringWithFieldName(FieldName, FieldValue.StringValue) == INDEX_NONE)
		FieldValue.StringValue.Empty();

	FieldValue.PropertyTag = FName(*FieldName);
	return TRUE;
}

void UUIDataStore_StringAliasMap::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	Super::GetSupportedDataFields(OutFields);
	for (INT Index = 0; Index < MenuInputMapArray.Num(); ++Index)
	{
		OutFields.AddItem(FUIDataProviderField{MenuInputMapArray(Index).FieldName, DATATYPE_Property, {}});
	}
}

UBOOL UUIDataStore_StringAliasMap::ApplyStringStyle(const FString&, FUIStringNodeModifier&)
{
	return TRUE;
}

void InitializeRetailUIDataStore_StringAliasMapRegistrant(INT& Lookup)
{
	UUIDataStore_StringAliasMap::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, [](const TCHAR* Name) -> const Native*
	{
		static const struct { const TCHAR* Name; Native Function; } Bindings[] = {
#define BIND(Name) { TEXT("intUUIDataStore_StringAliasMapexec" #Name), static_cast<Native>(&UUIDataStore_StringAliasMap::exec##Name) }
			BIND(GetStringWithFieldName), BIND(FindMappingWithFieldName), BIND(GetPlayerOwner),
#undef BIND
		};

		for (const auto& Binding : Bindings)
			if (appStrcmp(Name, Binding.Name) == 0)
				return &Binding.Function;
		return NULL;
	});
}
#endif
