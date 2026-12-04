#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD

IMPLEMENT_CLASS(UOnlineGameSearch);
IMPLEMENT_CLASS(UUIDataStore_OnlineGameSearch);

static_assert(sizeof(UOnlineGameSearch) == 0xcc);
static_assert(offsetof(UOnlineGameSearch, GameSettingsClass) == 0x8c);
static_assert(offsetof(UOnlineGameSearch, Results) == 0x90);
static_assert(offsetof(UOnlineGameSearch, NamedProperties) == 0x9c);
static_assert(offsetof(UOnlineGameSearch, FilterQuery) == 0xa8);
static_assert(offsetof(UOnlineGameSearch, AdditionalSearchCriteria) == 0xc0);
static_assert(sizeof(FOnlineGameSearchResult) == 0x08);
static_assert(offsetof(FOnlineGameSearchResult, GameSettings) == 0x00);
static_assert(offsetof(FOnlineGameSearchResult, PlatformData) == 0x04);
static_assert(sizeof(FGameSearchCfg) == 0x28);
static_assert(offsetof(FGameSearchCfg, DesiredSettingsProvider) == 0x0c);
static_assert(offsetof(FGameSearchCfg, SearchResults) == 0x10);
static_assert(offsetof(FGameSearchCfg, Search) == 0x1c);
static_assert(offsetof(FGameSearchCfg, SearchName) == 0x20);
static_assert(sizeof(UUIDataStore_OnlineGameSearch) == 0xa8);
static_assert(offsetof(UUIDataStore_OnlineGameSearch, SearchResultsName) == 0x80);
static_assert(offsetof(UUIDataStore_OnlineGameSearch, OnlineSub) == 0x88);
static_assert(offsetof(UUIDataStore_OnlineGameSearch, GameInterface) == 0x8c);
static_assert(offsetof(UUIDataStore_OnlineGameSearch, GameSearchCfgList) == 0x94);
static_assert(offsetof(UUIDataStore_OnlineGameSearch, SelectedIndex) == 0xa0);
static_assert(offsetof(UUIDataStore_OnlineGameSearch, ActiveSearchIndex) == 0xa4);

void UUIDataStore_OnlineGameSearch::InitializeDataStore()
{
	for (INT Index = 0; Index < GameSearchCfgList.Num(); ++Index)
	{
		FGameSearchCfg& Cfg = GameSearchCfgList(Index);
		Cfg.Search = ConstructObject<UOnlineGameSearch>(Cfg.GameSearchClass);
		if (Cfg.Search == NULL)
		{
			continue;
		}

		Cfg.DesiredSettingsProvider = ConstructObject<UUIDataProvider_Settings>(UUIDataProvider_Settings::StaticClass());
		if (Cfg.DesiredSettingsProvider == NULL || !Cfg.DesiredSettingsProvider->BindSettings(Cfg.Search, FALSE))
		{
			continue;
		}

		if (GIsEditor && !GIsGame && Cfg.Search->Results.Num() == 0 && Cfg.DefaultGameSettingsClass != NULL)
		{
			// The editor exposes the configured result schema without a session result.
			ActiveSearchIndex = 0;
			FOnlineGameSearchResult& Preview = Cfg.Search->Results(Cfg.Search->Results.AddZeroed());
			Preview.GameSettings = ConstructObject<UOnlineGameSettings>(Cfg.DefaultGameSettingsClass);
		}
		BuildSearchResults();
	}
	static const FName Init(TEXT("Init"));
	ProcessEvent(FindFunctionChecked(Init), NULL);
}

void UUIDataStore_OnlineGameSearch::BuildSearchResults()
{
	if (ActiveSearchIndex == INDEX_NONE)
	{
		return;
	}

	FGameSearchCfg& Cfg = GameSearchCfgList(ActiveSearchIndex);
	const TArrayNoInit<FOnlineGameSearchResult>& Results = Cfg.Search->Results;
	Cfg.SearchResults.Empty(Results.Num());
	for (INT Index = 0; Index < Results.Num(); ++Index)
	{
		UUIDataProvider_Settings* Provider = ConstructObject<UUIDataProvider_Settings>(Cfg.SearchResultsProviderClass);
		if (Provider->BindSettings(Results(Index).GameSettings, TRUE))
		{
			Cfg.SearchResults.AddItem(Provider);
		}
	}
}

void UUIDataStore_OnlineGameSearch::execBuildSearchResults(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	BuildSearchResults();
}

UBOOL UUIDataStore_OnlineGameSearch::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	UUIDataProvider_Settings* Provider = GameSearchCfgList(SelectedIndex).DesiredSettingsProvider;
	return Provider != NULL ? Provider->GetFieldValue(FieldName, FieldValue, ArrayIndex) : FALSE;
}

UBOOL UUIDataStore_OnlineGameSearch::SetFieldValue(const FString& FieldName,
	const FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	UUIDataProvider_Settings* Provider = GameSearchCfgList(SelectedIndex).DesiredSettingsProvider;
	return Provider != NULL ? Provider->SetFieldValue(FieldName, FieldValue, ArrayIndex) : FALSE;
}

void UUIDataStore_OnlineGameSearch::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	FUIDataProviderField Desired{FName(TEXT("DesiredSettings")), DATATYPE_Provider, {}};
	if (UUIDataProvider_Settings* Provider = GameSearchCfgList(SelectedIndex).DesiredSettingsProvider)
	{
		Desired.FieldProviders.AddItem(Provider);
	}
	OutFields.AddItem(Desired);
	OutFields.AddItem(FUIDataProviderField{SearchResultsName, DATATYPE_Collection, {}});
}

TScriptInterface<IUIListElementProvider> UUIDataStore_OnlineGameSearch::ResolveListElementProvider(
	const FString& PropertyName)
{
	if (FName(*PropertyName) == SearchResultsName)
	{
		return TScriptInterface<IUIListElementProvider>(this);
	}
	return GameSearchCfgList(SelectedIndex).DesiredSettingsProvider->ResolveListElementProvider(PropertyName);
}

TArray<FName> UUIDataStore_OnlineGameSearch::GetElementProviderTags()
{
	TArray<FName> Tags;
	Tags.AddItem(SearchResultsName);
	return Tags;
}

INT UUIDataStore_OnlineGameSearch::GetElementCount(FName FieldName)
{
	return FieldName == SearchResultsName ? GameSearchCfgList(SelectedIndex).SearchResults.Num() : 0;
}

UBOOL UUIDataStore_OnlineGameSearch::GetListElements(FName FieldName, TArray<INT>& OutElements)
{
	if (FieldName != SearchResultsName)
	{
		return FALSE;
	}

	const INT Count = GameSearchCfgList(SelectedIndex).SearchResults.Num();
	for (INT Index = 0; Index < Count; ++Index)
	{
		OutElements.AddItem(Index);
	}
	return TRUE;
}

TScriptInterface<IUIListElementCellProvider> UUIDataStore_OnlineGameSearch::GetElementCellSchemaProvider(FName FieldName)
{
	return FieldName == SearchResultsName ? TScriptInterface<IUIListElementCellProvider>(this)
		: TScriptInterface<IUIListElementCellProvider>();
}

TScriptInterface<IUIListElementCellProvider> UUIDataStore_OnlineGameSearch::GetElementCellValueProvider(
	FName FieldName, INT)
{
	return GetElementCellSchemaProvider(FieldName);
}

void UUIDataStore_OnlineGameSearch::GetElementCellTags(FName, TMap<FName, FString>& OutTags)
{
	const FGameSearchCfg& Cfg = GameSearchCfgList(SelectedIndex);
	if (Cfg.SearchResults.Num() != 0)
	{
		Cfg.SearchResults(0)->GetElementCellTags(NAME_None, OutTags);
	}
	else if (Cfg.SearchResultsProviderClass != NULL)
	{
		UUIDataProvider_Settings* Provider = static_cast<UUIDataProvider_Settings*>(
			Cfg.SearchResultsProviderClass->GetDefaultObject(FALSE));
		USettings* DefaultSettings = static_cast<USettings*>(Cfg.DefaultGameSettingsClass->GetDefaultObject(FALSE));
		// Describe the configured class without firing a bind event on its CDO.
		Provider->bIsAListRow = TRUE;
		Provider->DataClass = Cfg.DefaultGameSettingsClass;
		Provider->DataSource = DefaultSettings;
		Provider->Settings = DefaultSettings;
		Provider->GetElementCellTags(NAME_None, OutTags);
		Provider->bIsAListRow = FALSE;
		Provider->DataClass = NULL;
		Provider->DataSource = NULL;
		Provider->Settings = NULL;
	}
}

UBOOL UUIDataStore_OnlineGameSearch::GetCellFieldType(FName, const FName&, BYTE& OutFieldType)
{
	OutFieldType = DATATYPE_Property;
	return TRUE;
}

UBOOL UUIDataStore_OnlineGameSearch::GetCellFieldValue(FName, const FName& CellTag, INT ListIndex,
	FUIProviderFieldValue& OutValue, INT ArrayIndex)
{
	const TArrayNoInit<UUIDataProvider_Settings*>& Results = GameSearchCfgList(SelectedIndex).SearchResults;
	return Results.IsValidIndex(ListIndex) ? Results(ListIndex)->GetFieldValue(CellTag.ToString(), OutValue, ArrayIndex)
		: FALSE;
}

namespace UE3::RetailEngine
{
UClass* StaticClassOnlineGameSearch() { return UOnlineGameSearch::StaticClass(); }
}

void InitializeRetailUIDataStore_OnlineGameSearchRegistrant(INT& Lookup)
{
	UUIDataStore_OnlineGameSearch::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, [](const TCHAR* Name) -> const Native*
	{
		static const Native Build = static_cast<Native>(&UUIDataStore_OnlineGameSearch::execBuildSearchResults);
		return appStrcmp(Name, TEXT("intUUIDataStore_OnlineGameSearchexecBuildSearchResults")) == 0 ? &Build : NULL;
	});
}

#endif
