#pragma once

#if UE3_RETAIL_TD
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UInventoryDataProvider : public UUIDynamicDataProvider
{
public:
	DECLARE_ABSTRACT_CLASS(UInventoryDataProvider, UUIDynamicDataProvider, CLASS_Transient, Engine)
};

class UWeaponDataProvider : public UInventoryDataProvider
{
public:
	DECLARE_CLASS(UWeaponDataProvider, UInventoryDataProvider, CLASS_Transient, Engine)
};

class UCurrentWeaponDataProvider : public UWeaponDataProvider
{
public:
	DECLARE_CLASS(UCurrentWeaponDataProvider, UWeaponDataProvider, CLASS_Transient, Engine)
};

class UPowerupDataProvider : public UInventoryDataProvider
{
public:
	DECLARE_CLASS(UPowerupDataProvider, UInventoryDataProvider, CLASS_Transient, Engine)
};

class UPlayerDataProvider : public UUIDynamicDataProvider
{
public:
	DECLARE_CLASS(UPlayerDataProvider, UUIDynamicDataProvider, CLASS_Transient, Engine)
};

class UPlayerOwnerDataProvider : public UPlayerDataProvider
{
public:
	UPlayerDataProvider* PlayerData;

	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;

	DECLARE_CLASS(UPlayerOwnerDataProvider, UPlayerDataProvider, CLASS_Transient, Engine)
};

struct FPlayerDataProviderTypes
{
	UClass* PlayerOwnerDataProviderClass;
	UClass* CurrentWeaponDataProviderClass;
	UClass* WeaponDataProviderClass;
	UClass* PowerupDataProviderClass;
};

class UPlayerOwnerDataStore : public UUIDataStore_GameState
{
public:
	FPlayerDataProviderTypes ProviderTypes;
	UPlayerOwnerDataProvider* PlayerData;
	UCurrentWeaponDataProvider* CurrentWeapon;
	TArrayNoInit<UWeaponDataProvider*> WeaponList;
	TArrayNoInit<UPowerupDataProvider*> PowerupList;

	UBOOL GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex = INDEX_NONE) override;
	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;

	DECLARE_CLASS(UPlayerOwnerDataStore, UUIDataStore_GameState, CLASS_Transient, Engine)
};
#endif
