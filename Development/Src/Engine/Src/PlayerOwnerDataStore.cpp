#include "EnginePrivate.h"
#include "PlayerOwnerDataStore.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UInventoryDataProvider)
IMPLEMENT_CLASS(UWeaponDataProvider)
IMPLEMENT_CLASS(UCurrentWeaponDataProvider)
IMPLEMENT_CLASS(UPowerupDataProvider)
IMPLEMENT_CLASS(UPlayerDataProvider)
IMPLEMENT_CLASS(UPlayerOwnerDataProvider)
IMPLEMENT_CLASS(UPlayerOwnerDataStore)

static_assert(sizeof(UInventoryDataProvider) == 0x6c);
static_assert(sizeof(UWeaponDataProvider) == 0x6c);
static_assert(sizeof(UCurrentWeaponDataProvider) == 0x6c);
static_assert(sizeof(UPowerupDataProvider) == 0x6c);
static_assert(sizeof(UPlayerDataProvider) == 0x6c);
static_assert(sizeof(UPlayerOwnerDataProvider) == 0x70);
static_assert(offsetof(UPlayerOwnerDataProvider, PlayerData) == 0x6c);
static_assert(sizeof(FPlayerDataProviderTypes) == 0x10);
static_assert(sizeof(UPlayerOwnerDataStore) == 0xb4);
static_assert(offsetof(UPlayerOwnerDataStore, ProviderTypes) == 0x84);
static_assert(offsetof(UPlayerOwnerDataStore, PlayerData) == 0x94);
static_assert(offsetof(UPlayerOwnerDataStore, CurrentWeapon) == 0x98);
static_assert(offsetof(UPlayerOwnerDataStore, WeaponList) == 0x9c);
static_assert(offsetof(UPlayerOwnerDataStore, PowerupList) == 0xa8);

namespace
{
void AppendProvider(TArray<FUIDataProviderField>& OutFields, const TCHAR* Tag, BYTE Type, UUIDataProvider* Provider)
{
	FUIDataProviderField Field{FName(Tag), Type, {}};
	if (Provider != NULL)
	{
		Field.FieldProviders.AddItem(Provider);
	}
	OutFields.AddItem(Field);
}

UUIDataProvider* GetConfiguredProviderDefault(UClass* ProviderClass)
{
	return ProviderClass != NULL ? static_cast<UUIDataProvider*>(ProviderClass->GetDefaultObject(FALSE)) : NULL;
}
}

void UPlayerOwnerDataProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	if (PlayerData != NULL)
	{
		PlayerData->GetSupportedDataFields(OutFields);
	}
	else
	{
		Super::GetSupportedDataFields(OutFields);
	}
}

UBOOL UPlayerOwnerDataStore::GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	return PlayerData != NULL && PlayerData->GetFieldValue(FieldName, FieldValue, ArrayIndex);
}

void UPlayerOwnerDataStore::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	if (GIsEditor && !GIsGame)
	{
		if (UUIDataProvider* PlayerProvider = GetConfiguredProviderDefault(ProviderTypes.PlayerOwnerDataProviderClass))
		{
			PlayerProvider->GetSupportedDataFields(OutFields);
		}
		AppendProvider(OutFields, TEXT("CurrentWeapon"), DATATYPE_Provider,
			GetConfiguredProviderDefault(ProviderTypes.CurrentWeaponDataProviderClass));
		AppendProvider(OutFields, TEXT("Weapons"), DATATYPE_ProviderCollection,
			GetConfiguredProviderDefault(ProviderTypes.WeaponDataProviderClass));
		AppendProvider(OutFields, TEXT("Powerups"), DATATYPE_ProviderCollection,
			GetConfiguredProviderDefault(ProviderTypes.PowerupDataProviderClass));
	}
	else
	{
		if (PlayerData != NULL)
		{
			PlayerData->GetSupportedDataFields(OutFields);
		}
		if (CurrentWeapon != NULL)
		{
			AppendProvider(OutFields, TEXT("CurrentWeapon"), DATATYPE_Provider, CurrentWeapon);
		}
	}
	Super::GetSupportedDataFields(OutFields);
}

namespace UE3::RetailEngine
{
UClass* StaticClassInventoryDataProvider() { return UInventoryDataProvider::StaticClass(); }
UClass* StaticClassWeaponDataProvider() { return UWeaponDataProvider::StaticClass(); }
UClass* StaticClassCurrentWeaponDataProvider() { return UCurrentWeaponDataProvider::StaticClass(); }
UClass* StaticClassPowerupDataProvider() { return UPowerupDataProvider::StaticClass(); }
UClass* StaticClassPlayerDataProvider() { return UPlayerDataProvider::StaticClass(); }
UClass* StaticClassPlayerOwnerDataProvider() { return UPlayerOwnerDataProvider::StaticClass(); }
UClass* StaticClassPlayerOwnerDataStore() { return UPlayerOwnerDataStore::StaticClass(); }
}
#endif
