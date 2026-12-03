#ifndef CURRENT_GAME_DATA_STORE_H
#define CURRENT_GAME_DATA_STORE_H

#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

struct FGameDataProviderTypes
{
	UClass* GameDataProviderClass;
	UClass* PlayerDataProviderClass;
	UClass* TeamDataProviderClass;
};

class UCurrentGameDataStore : public UUIDataStore_GameState
{
public:
	// The script properties constrain each field to its respective provider class.
	FGameDataProviderTypes ProviderTypes;
	UUIDataProvider* GameData;
	TArrayNoInit<UUIDataProvider*> PlayerData;
	TArrayNoInit<UUIDataProvider*> TeamData;

	UBOOL GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex) override;
	void GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields) override;
	UUIDataProvider* GetDefaultDataProvider() override;

	DECLARE_CLASS(UCurrentGameDataStore,UUIDataStore_GameState,CLASS_Transient,Engine)
};
#endif

#endif
