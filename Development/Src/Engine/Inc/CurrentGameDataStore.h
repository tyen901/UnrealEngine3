#ifndef CURRENT_GAME_DATA_STORE_H
#define CURRENT_GAME_DATA_STORE_H

#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class AGameReplicationInfo;

class UGameInfoDataProvider : public UUIDynamicDataProvider
{
public:
	AGameReplicationInfo* GameDataSource;

	DECLARE_CLASS(UGameInfoDataProvider, UUIDynamicDataProvider, CLASS_Transient, Engine)
};

class UPlayerDataProvider : public UUIDynamicDataProvider
{
public:
	DECLARE_CLASS(UPlayerDataProvider, UUIDynamicDataProvider, CLASS_Transient, Engine)
};

class UTeamDataProvider : public UUIDynamicDataProvider
{
public:
	DECLARE_CLASS(UTeamDataProvider, UUIDynamicDataProvider, CLASS_Transient, Engine)
};

struct FGameDataProviderTypes
{
	UClass* GameDataProviderClass;
	UClass* PlayerDataProviderClass;
	UClass* TeamDataProviderClass;
};

class UCurrentGameDataStore : public UUIDataStore_GameState
{
public:
	FGameDataProviderTypes ProviderTypes;
	UGameInfoDataProvider* GameData;
	TArrayNoInit<UPlayerDataProvider*> PlayerData;
	TArrayNoInit<UTeamDataProvider*> TeamData;

	UBOOL GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex) override;
	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;
	UUIDataProvider* GetDefaultDataProvider() override;

	DECLARE_CLASS(UCurrentGameDataStore,UUIDataStore_GameState,CLASS_Transient,Engine)
};
#endif

#endif
