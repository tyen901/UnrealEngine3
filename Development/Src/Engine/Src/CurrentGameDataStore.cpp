#include "EnginePrivate.h"
#include "CurrentGameDataStore.h"

#if UE3_RETAIL_TD

static_assert(sizeof(UUIDataStore_GameState) == 0x84);
static_assert(offsetof(UUIDataStore_GameState, __OnRefreshDataFieldValue__Delegate) == 0x78);
static_assert(sizeof(UGameInfoDataProvider) == 0x70);
static_assert(offsetof(UGameInfoDataProvider, GameDataSource) == 0x6c);
static_assert(sizeof(UPlayerDataProvider) == 0x6c);
static_assert(sizeof(UTeamDataProvider) == 0x6c);
static_assert(sizeof(FGameDataProviderTypes) == 0x0c);
static_assert(sizeof(UCurrentGameDataStore) == 0xac);
static_assert(offsetof(UCurrentGameDataStore, ProviderTypes) == 0x84);
static_assert(offsetof(UCurrentGameDataStore, GameData) == 0x90);
static_assert(offsetof(UCurrentGameDataStore, PlayerData) == 0x94);
static_assert(offsetof(UCurrentGameDataStore, TeamData) == 0xa0);

IMPLEMENT_CLASS(UUIDataStore_GameState)
IMPLEMENT_CLASS(UCurrentGameDataStore)
IMPLEMENT_CLASS(UGameInfoDataProvider)
IMPLEMENT_CLASS(UPlayerDataProvider)
IMPLEMENT_CLASS(UTeamDataProvider)

UBOOL UCurrentGameDataStore::GetFieldValue(const FString& FieldName, FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	return GameData != NULL ? GameData->GetFieldValue(FieldName, FieldValue, ArrayIndex) : FALSE;
}

void UCurrentGameDataStore::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	if (GIsEditor && !GIsGame)
	{
		UCurrentGameDataStore::GetDefaultDataProvider()->GetSupportedDataFields(OutFields);

		FUIDataProviderField Players{FName(TEXT("Players")), DATATYPE_ProviderCollection, {}};
		Players.FieldProviders.AddItem(static_cast<UPlayerDataProvider*>(ProviderTypes.PlayerDataProviderClass->GetDefaultObject(FALSE)));
		OutFields.AddItem(Players);

		FUIDataProviderField Teams{FName(TEXT("Teams")), DATATYPE_ProviderCollection, {}};
		Teams.FieldProviders.AddItem(static_cast<UTeamDataProvider*>(ProviderTypes.TeamDataProviderClass->GetDefaultObject(FALSE)));
		OutFields.AddItem(Teams);
	}
	else if (GameData)
	{
		GameData->GetSupportedDataFields(OutFields);
	}
	Super::GetSupportedDataFields(OutFields);
}

UUIDataProvider* UCurrentGameDataStore::GetDefaultDataProvider()
{
	if (GIsEditor && !GIsGame)
	{
		return static_cast<UGameInfoDataProvider*>(ProviderTypes.GameDataProviderClass->GetDefaultObject(FALSE));
	}
	return GameData;
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIDataStore_GameState()
{
	return UUIDataStore_GameState::StaticClass();
}

UClass* StaticClassCurrentGameDataStore()
{
	return UCurrentGameDataStore::StaticClass();
}

UClass* StaticClassGameInfoDataProvider()
{
	return UGameInfoDataProvider::StaticClass();
}

UClass* StaticClassPlayerDataProvider()
{
	return UPlayerDataProvider::StaticClass();
}

UClass* StaticClassTeamDataProvider()
{
	return UTeamDataProvider::StaticClass();
}
}

#endif
