#include "EnginePrivate.h"
#include "EngineUIPrivateClasses.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIDynamicDataProvider);
IMPLEMENT_CLASS(UUIDataProvider_Settings);
IMPLEMENT_CLASS(UUIDataProvider_SettingsArray);

static_assert(sizeof(UUIDynamicDataProvider) == 0x6c);
static_assert(offsetof(UUIDynamicDataProvider, DataSource) == 0x68);
static_assert(sizeof(UUIDataProvider_Settings) == 0x80);
static_assert(offsetof(UUIDataProvider_Settings, SettingsArrayProviders) == 0x70);
static_assert(sizeof(UUIDataProvider_SettingsArray) == 0x88);

UBOOL UUIDynamicDataProvider::BindProviderInstance(UObject* DataSourceInstance)
{
	if (DataSourceInstance == NULL || (DataClass != NULL && !DataSourceInstance->IsA(DataClass)))
		return FALSE;
	DataSource = DataSourceInstance;
	static const FName Bound(TEXT("ProviderInstanceBound"));
	ProcessEvent(FindFunctionChecked(Bound), &DataSourceInstance);
	return TRUE;
}

UBOOL UUIDynamicDataProvider::UnbindProviderInstance()
{
	if (DataSource != NULL)
	{
		UObject* OldSource = DataSource;
		DataSource = NULL;
		static const FName Unbound(TEXT("ProviderInstanceUnbound"));
		ProcessEvent(FindFunctionChecked(Unbound), &OldSource);
	}
	return TRUE;
}

void UUIDynamicDataProvider::execBindProviderInstance(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UObject, DataSourceInstance);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = BindProviderInstance(DataSourceInstance);
}

void UUIDynamicDataProvider::execUnbindProviderInstance(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<UBOOL*>(Result) = UnbindProviderInstance();
}

UBOOL UUIDataProvider_SettingsArray::BindStringSetting(USettings* NewSettings, INT NewSettingsId)
{
	Settings = NewSettings;
	SettingsId = NewSettingsId;
	SettingsName = Settings->GetStringSettingName(SettingsId);
	ColumnHeaderText = Settings->GetStringSettingColumnHeader(SettingsId);
	Settings->GetStringSettingValueNames(SettingsId, Values);
	return SettingsName != NAME_None;
}

UBOOL UUIDataProvider_SettingsArray::BindPropertySetting(USettings* NewSettings, INT PropertyId)
{
	Settings = NewSettings;
	SettingsId = PropertyId;
	if (FSettingsPropertyPropertyMetaData* Meta = Settings->FindPropertyMetaData(PropertyId))
	{
		SettingsName = Meta->Name;
		ColumnHeaderText = Meta->ColumnHeaderText;
		Values.Empty(Meta->PredefinedValues.Num());
		for (INT Index = 0; Index < Meta->PredefinedValues.Num(); ++Index)
		{
			FIdToStringMapping& Value = Values(Values.AddZeroed());
			Value.Id = Index;
			Value.Name = FName(*Meta->PredefinedValues(Index).ToString());
		}
	}
	return SettingsName != NAME_None;
}

void UUIDataProvider_SettingsArray::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.AddItem(FUIDataProviderField{SettingsName, DATATYPE_Collection, TArray<UUIDataProvider*>()});
}

UBOOL UUIDataProvider_SettingsArray::MatchesSettingTag(const FString& FieldName) const
{
	FString Remainder = FieldName;
	FString Tag;
	if (!ParseNextDataTag(Remainder, Tag))
		Remainder = Tag;
	return FName(*Remainder) == SettingsName;
}

UBOOL UUIDataProvider_SettingsArray::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT)
{
	INT ValueId;
	if (!MatchesSettingTag(FieldName) || !Settings->GetStringSettingValue(SettingsId, ValueId))
		return FALSE;

	const FName ValueName = Settings->GetStringSettingValueName(SettingsId, ValueId);
	if (ValueName == NAME_None)
		return FALSE;

	FieldValue.PropertyTag = SettingsName;
	FieldValue.PropertyType = DATATYPE_Collection;
	FieldValue.StringValue = ValueName.ToString();
	FieldValue.ArrayValue.AddItem(ValueId);
	return TRUE;
}

UBOOL UUIDataProvider_SettingsArray::SetFieldValue(const FString& FieldName,
	const FUIProviderFieldValue& FieldValue, INT)
{
	if (!MatchesSettingTag(FieldName))
		return FALSE;

	if (FieldValue.StringValue.Len() == 0 && FieldValue.ArrayValue.Num() > 0)
	{
		INT Id;
		if (!Settings->GetStringSettingId(FName(*FieldName), Id))
			return FALSE;
		Settings->SetStringSettingValue(Id, FieldValue.ArrayValue(0), FALSE);
		return TRUE;
	}
	return Settings->SetStringSettingValueFromStringByName(SettingsName, FieldValue.StringValue);
}

TArray<FName> UUIDataProvider_SettingsArray::GetElementProviderTags()
{
	TArray<FName> Tags;
	Tags.AddItem(SettingsName);
	return Tags;
}

INT UUIDataProvider_SettingsArray::GetElementCount(FName FieldName)
{
	return FieldName == SettingsName ? Values.Num() : 0;
}

UBOOL UUIDataProvider_SettingsArray::GetListElements(FName FieldName, TArray<INT>& OutElements)
{
	if (FieldName != SettingsName)
		return FALSE;
	for (INT Index = 0; Index < Values.Num(); ++Index)
		OutElements.AddItem(Index);
	return TRUE;
}

TScriptInterface<IUIListElementCellProvider> UUIDataProvider_SettingsArray::GetElementCellSchemaProvider(FName FieldName)
{
	return FieldName == SettingsName ? TScriptInterface<IUIListElementCellProvider>(this)
		: TScriptInterface<IUIListElementCellProvider>();
}

TScriptInterface<IUIListElementCellProvider> UUIDataProvider_SettingsArray::GetElementCellValueProvider(
	FName FieldName, INT ListIndex)
{
	return GetElementCellSchemaProvider(FieldName);
}

void UUIDataProvider_SettingsArray::GetElementCellTags(FName FieldName, TMap<FName, FString>& OutTags)
{
	OutTags.Empty();
	OutTags.Set(SettingsName, ColumnHeaderText.Len() ? ColumnHeaderText : SettingsName.ToString());
}

UBOOL UUIDataProvider_SettingsArray::GetCellFieldType(FName FieldName, const FName& CellTag, BYTE& OutFieldType)
{
	if (CellTag != SettingsName)
		return FALSE;
	OutFieldType = DATATYPE_Property;
	return TRUE;
}

UBOOL UUIDataProvider_SettingsArray::GetCellFieldValue(FName FieldName, const FName& CellTag, INT ListIndex,
	FUIProviderFieldValue& OutValue, INT ArrayIndex)
{
	if (CellTag != SettingsName || !Values.IsValidIndex(ListIndex))
		return FALSE;
	OutValue.PropertyTag = SettingsName;
	OutValue.PropertyType = DATATYPE_Property;
	OutValue.StringValue = Values(ListIndex).Name.ToString();
	return TRUE;
}

UBOOL UUIDataProvider_Settings::BindSettings(USettings* NewSettings, UBOOL bListRow)
{
	bIsAListRow = bListRow;
	DataClass = NewSettings->GetClass();
	Settings = NewSettings;
	const UBOOL bBound = BindProviderInstance(Settings);
	if (!bBound || bIsAListRow)
		return bBound;

	SettingsArrayProviders.Empty();
	for (INT Index = 0; Index < Settings->LocalizedSettings.Num(); ++Index)
	{
		const INT Id = Settings->LocalizedSettings(Index).Id;
		UUIDataProvider_SettingsArray* Provider = ConstructObject<UUIDataProvider_SettingsArray>(
			UUIDataProvider_SettingsArray::StaticClass(), this);
		if (Provider->BindStringSetting(Settings, Id))
			SettingsArrayProviders.AddItem(FSettingsArrayProvider{Id, Provider->SettingsName, Provider});
	}
	for (INT Index = 0; Index < Settings->Properties.Num(); ++Index)
	{
		const INT Id = Settings->Properties(Index).PropertyId;
		BYTE MappingType;
		if (Settings->GetPropertyMappingType(Id, MappingType) && MappingType == PVMT_PredefinedValues)
		{
			UUIDataProvider_SettingsArray* Provider = ConstructObject<UUIDataProvider_SettingsArray>(
				UUIDataProvider_SettingsArray::StaticClass(), this);
			if (Provider->BindPropertySetting(Settings, Id))
				SettingsArrayProviders.AddItem(FSettingsArrayProvider{Id, Provider->SettingsName, Provider});
		}
	}
	return TRUE;
}

UUIDataProvider_SettingsArray* UUIDataProvider_Settings::FindSettingArray(FName FieldName) const
{
	for (INT Index = 0; Index < SettingsArrayProviders.Num(); ++Index)
		if (SettingsArrayProviders(Index).SettingsName == FieldName)
			return SettingsArrayProviders(Index).Provider;
	return NULL;
}

TScriptInterface<IUIListElementProvider> UUIDataProvider_Settings::ResolveListElementProvider(const FString& PropertyName)
{
	return TScriptInterface<IUIListElementProvider>(FindSettingArray(FName(*PropertyName)));
}

void UUIDataProvider_Settings::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	Super::GetSupportedDataFields(OutFields);
	for (INT Index = 0; Index < SettingsArrayProviders.Num(); ++Index)
		SettingsArrayProviders(Index).Provider->GetSupportedDataFields(OutFields);
}

UBOOL UUIDataProvider_Settings::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	const FName Tag(*FieldName);
	if (UUIDataProvider_SettingsArray* Provider = FindSettingArray(Tag))
		return Provider->GetFieldValue(FieldName, FieldValue, ArrayIndex);
	INT Id = INDEX_NONE;
	if (Settings->GetStringSettingId(Tag, Id))
	{
		FieldValue.PropertyTag = Tag;
		FieldValue.PropertyType = DATATYPE_Property;
		FieldValue.StringValue = Settings->GetStringSettingValueNameByName(Tag).ToString();
		return TRUE;
	}
	if (Settings->GetPropertyId(Tag, Id))
	{
		FieldValue.PropertyTag = Tag;
		FieldValue.PropertyType = DATATYPE_Property;
		FieldValue.StringValue = Settings->GetPropertyAsString(Id);
		return TRUE;
	}
	return Super::GetFieldValue(FieldName, FieldValue, ArrayIndex);
}

UBOOL UUIDataProvider_Settings::SetFieldValue(const FString& FieldName,
	const FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	const FName Tag(*FieldName);
	if (UUIDataProvider_SettingsArray* Provider = FindSettingArray(Tag))
		return Provider->SetFieldValue(FieldName, FieldValue, ArrayIndex);
	INT Id = INDEX_NONE;
	if (Settings->GetStringSettingId(Tag, Id))
		return Settings->SetStringSettingValueFromStringByName(Tag, FieldValue.StringValue);
	if (Settings->GetPropertyId(Tag, Id))
		return Settings->SetPropertyFromStringByName(Tag, FieldValue.StringValue);
	return Super::SetFieldValue(FieldName, FieldValue, ArrayIndex);
}

IMPLEMENT_CLASS(UUIDataStore_Settings);
IMPLEMENT_CLASS(UUIDataStore_OnlineGameSettings);

static_assert(sizeof(UUIDataStore_Settings) == 0x78);
static_assert(sizeof(FGameSettingsCfg) == 0x14);
static_assert(sizeof(UUIDataStore_OnlineGameSettings) == 0x88);
static_assert(offsetof(UUIDataStore_OnlineGameSettings, GameSettingsCfgList) == 0x78);
static_assert(offsetof(UUIDataStore_OnlineGameSettings, SelectedIndex) == 0x84);

void UUIDataStore_OnlineGameSettings::InitializeDataStore()
{
	for (INT Index = 0; Index < GameSettingsCfgList.Num(); ++Index)
	{
		FGameSettingsCfg& Cfg = GameSettingsCfgList(Index);
		Cfg.GameSettings = ConstructObject<UOnlineGameSettings>(Cfg.GameSettingsClass);
		if (Cfg.GameSettings)
		{
			Cfg.Provider = ConstructObject<UUIDataProvider_Settings>(UUIDataProvider_Settings::StaticClass());
			if (Cfg.Provider)
				Cfg.Provider->BindSettings(Cfg.GameSettings, FALSE);
		}
	}
}

UBOOL UUIDataStore_OnlineGameSettings::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	UUIDataProvider_Settings* Provider = GameSettingsCfgList(SelectedIndex).Provider;
	return Provider && Provider->GetFieldValue(FieldName, FieldValue, ArrayIndex);
}

UBOOL UUIDataStore_OnlineGameSettings::SetFieldValue(const FString& FieldName,
	const FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	UUIDataProvider_Settings* Provider = GameSettingsCfgList(SelectedIndex).Provider;
	return Provider && Provider->SetFieldValue(FieldName, FieldValue, ArrayIndex);
}

void UUIDataStore_OnlineGameSettings::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.Empty();
	UUIDataProvider_Settings* Provider = GameSettingsCfgList(SelectedIndex).Provider;
	if (Provider)
		Provider->GetSupportedDataFields(OutFields);
}

TScriptInterface<IUIListElementProvider> UUIDataStore_OnlineGameSettings::ResolveListElementProvider(
	const FString& PropertyName)
{
	UUIDataProvider_Settings* Provider = GameSettingsCfgList(SelectedIndex).Provider;
	return Provider
		? Provider->ResolveListElementProvider(PropertyName)
		: TScriptInterface<IUIListElementProvider>();
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIDataStore_Settings() { return UUIDataStore_Settings::StaticClass(); }
UClass* StaticClassUIDataStore_OnlineGameSettings() { return UUIDataStore_OnlineGameSettings::StaticClass(); }
UClass* StaticClassUIDataProvider_Settings() { return UUIDataProvider_Settings::StaticClass(); }
UClass* StaticClassUIDataProvider_SettingsArray() { return UUIDataProvider_SettingsArray::StaticClass(); }
}

void InitializeRetailUIDynamicDataProviderRegistrant(INT& Lookup)
{
	UUIDynamicDataProvider::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, [](const TCHAR* Name) -> const Native*
	{
		static const Native Unbind = static_cast<Native>(&UUIDynamicDataProvider::execUnbindProviderInstance);
		static const Native Bind = static_cast<Native>(&UUIDynamicDataProvider::execBindProviderInstance);
		if (appStrcmp(Name, TEXT("intUUIDynamicDataProviderexecUnbindProviderInstance")) == 0)
			return &Unbind;
		if (appStrcmp(Name, TEXT("intUUIDynamicDataProviderexecBindProviderInstance")) == 0)
			return &Bind;
		return NULL;
	});
}
#endif
