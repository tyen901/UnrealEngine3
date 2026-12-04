#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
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
static_assert(offsetof(UUIDataProvider_SettingsArray, ColumnHeaderText) == 0x70);
static_assert(offsetof(UUIDataProvider_SettingsArray, Values) == 0x7c);
static_assert(sizeof(FIdToStringMapping) == 0x0c);
static_assert(sizeof(FSettingsArrayProvider) == 0x10);
static_assert(sizeof(FLocalizedStringSettingMetaData) == 0x24);
static_assert(sizeof(FSettingsPropertyPropertyMetaData) == 0x40);
static_assert(offsetof(USettings, LocalizedSettingsMappings) == 0x54);
static_assert(offsetof(USettings, PropertyMappings) == 0x60);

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

	if (FieldValue.StringValue.IsEmpty() && FieldValue.ArrayValue.Num() > 0)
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
	return MatchesSettingTag(FieldName.ToString()) ? Values.Num() : 0;
}

UBOOL UUIDataProvider_SettingsArray::GetListElements(FName FieldName, TArray<INT>& OutElements)
{
	if (!MatchesSettingTag(FieldName.ToString()))
		return FALSE;
	for (INT Index = 0; Index < Values.Num(); ++Index)
	{
		OutElements.AddItem(Values(Index).Id);
	}
	return TRUE;
}

TScriptInterface<IUIListElementCellProvider> UUIDataProvider_SettingsArray::GetElementCellSchemaProvider(FName FieldName)
{
	return MatchesSettingTag(FieldName.ToString()) ? TScriptInterface<IUIListElementCellProvider>(this)
		: TScriptInterface<IUIListElementCellProvider>();
}

TScriptInterface<IUIListElementCellProvider> UUIDataProvider_SettingsArray::GetElementCellValueProvider(
	FName FieldName, INT)
{
	return GetElementCellSchemaProvider(FieldName);
}

void UUIDataProvider_SettingsArray::GetElementCellTags(FName, TMap<FName, FString>& OutTags)
{
	OutTags.Set(SettingsName, ColumnHeaderText);
}

UBOOL UUIDataProvider_SettingsArray::GetCellFieldType(FName, const FName& CellTag, BYTE& OutFieldType)
{
	if (!MatchesSettingTag(CellTag.ToString()))
		return FALSE;
	OutFieldType = DATATYPE_Property;
	return TRUE;
}

UBOOL UUIDataProvider_SettingsArray::GetCellFieldValue(FName, const FName& CellTag, INT ListIndex,
	FUIProviderFieldValue& OutValue, INT)
{
	if (!MatchesSettingTag(CellTag.ToString()))
	{
		return FALSE;
	}

	// The list passes the setting value's ID back, not its position in Values.
	for (INT Index = 0; Index < Values.Num(); ++Index)
	{
		const FIdToStringMapping& Choice = Values(Index);
		if (Choice.Id == ListIndex)
		{
			OutValue.PropertyTag = SettingsName;
			OutValue.PropertyType = DATATYPE_Property;
			OutValue.StringValue = Choice.Name.ToString();
			return TRUE;
		}
	}
	return FALSE;
}

UBOOL UUIDataProvider_Settings::BindSettings(USettings* NewSettings, UBOOL bListRow)
{
	bIsAListRow = bListRow;
	DataClass = NewSettings->GetClass();
	Settings = NewSettings;
	const UBOOL bBound = BindProviderInstance(Settings);
	if (!bBound || bIsAListRow)
		return bBound;

	SettingsArrayProviders.Empty(Settings->LocalizedSettingsMappings.Num());
	for (INT Index = 0; Index < Settings->LocalizedSettingsMappings.Num(); ++Index)
	{
		const INT Id = Settings->LocalizedSettingsMappings(Index).Id;
		UUIDataProvider_SettingsArray* Provider = ConstructObject<UUIDataProvider_SettingsArray>(
			UUIDataProvider_SettingsArray::StaticClass());
		if (Provider->BindStringSetting(Settings, Id))
		{
			const FName Name = Settings->GetStringSettingName(Id);
			if (Name != NAME_None)
			{
				SettingsArrayProviders.AddItem(FSettingsArrayProvider{Id, Name, Provider});
			}
		}
	}
	for (INT Index = 0; Index < Settings->PropertyMappings.Num(); ++Index)
	{
		const FSettingsPropertyPropertyMetaData& Mapping = Settings->PropertyMappings(Index);
		if (Mapping.MappingType == PVMT_PredefinedValues)
		{
			UUIDataProvider_SettingsArray* Provider = ConstructObject<UUIDataProvider_SettingsArray>(
				UUIDataProvider_SettingsArray::StaticClass());
			if (Provider->BindPropertySetting(Settings, Mapping.Id) && Mapping.Name != NAME_None)
			{
				SettingsArrayProviders.AddItem(FSettingsArrayProvider{Mapping.Id, Mapping.Name, Provider});
			}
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

	if (bIsAListRow)
	{
		for (INT Index = 0; Index < Settings->LocalizedSettingsMappings.Num(); ++Index)
		{
			OutFields.AddItem(FUIDataProviderField{
				Settings->LocalizedSettingsMappings(Index).Name, DATATYPE_Property, {}});
		}
	}
	else
	{
		for (INT Index = 0; Index < SettingsArrayProviders.Num(); ++Index)
		{
			const FName Name = SettingsArrayProviders(Index).SettingsName;
			if (Name != NAME_None)
			{
				OutFields.AddItem(FUIDataProviderField{Name, DATATYPE_Collection, {}});
			}
		}
	}

	for (INT Index = 0; Index < Settings->PropertyMappings.Num(); ++Index)
	{
		const FSettingsPropertyPropertyMetaData& Mapping = Settings->PropertyMappings(Index);
		if (bIsAListRow || Mapping.MappingType != PVMT_PredefinedValues)
		{
			const BYTE Type = Mapping.MappingType == PVMT_Ranged ? DATATYPE_RangeProperty : DATATYPE_Property;
			OutFields.AddItem(FUIDataProviderField{Mapping.Name, Type, {}});
		}
	}
}

void UUIDataProvider_Settings::GetElementCellTags(FName FieldName, TMap<FName, FString>& OutTags)
{
	Super::GetElementCellTags(FieldName, OutTags);
	if (FieldName != NAME_None)
	{
		return;
	}

	if (bIsAListRow)
	{
		for (INT Index = 0; Index < Settings->LocalizedSettingsMappings.Num(); ++Index)
		{
			const FLocalizedStringSettingMetaData& Mapping = Settings->LocalizedSettingsMappings(Index);
			OutTags.Set(Mapping.Name, Mapping.ColumnHeaderText);
		}
	}
	else
	{
		for (INT Index = 0; Index < SettingsArrayProviders.Num(); ++Index)
		{
			const FSettingsArrayProvider& Mapping = SettingsArrayProviders(Index);
			if (Mapping.SettingsName != NAME_None && Mapping.Provider != NULL)
			{
				OutTags.Set(Mapping.SettingsName, Mapping.Provider->ColumnHeaderText);
			}
		}
	}

	for (INT Index = 0; Index < Settings->PropertyMappings.Num(); ++Index)
	{
		const FSettingsPropertyPropertyMetaData& Mapping = Settings->PropertyMappings(Index);
		if (bIsAListRow || Mapping.MappingType != PVMT_PredefinedValues)
		{
			OutTags.Set(Mapping.Name, Mapping.ColumnHeaderText);
		}
	}
}

UBOOL UUIDataProvider_Settings::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	if (const UBOOL Result = Super::GetFieldValue(FieldName, FieldValue, ArrayIndex))
	{
		return Result;
	}

	FieldValue.PropertyType = DATATYPE_Property;
	const FName Tag(*FieldName);
	FString Text;
	INT ValueId = INDEX_NONE;
	const FName SettingValue = Settings->GetStringSettingValueNameByName(Tag);
	if (SettingValue != NAME_None)
	{
		Text = SettingValue.ToString();
		Settings->GetStringSettingValueByName(Tag, ValueId);
	}

	if (Text.IsEmpty())
	{
		INT Id;
		if (Settings->GetPropertyId(Tag, Id))
		{
			BYTE MappingType = PVMT_RawValue;
			Settings->GetPropertyMappingType(Id, MappingType);
			if (MappingType == PVMT_Ranged)
			{
				FieldValue.PropertyType = DATATYPE_RangeProperty;
				FUIRangeData& Range = FieldValue.RangeValue;
				FLOAT Nudge = 0.f;
				BYTE bFormatAsInt = 0;
				Settings->GetPropertyRange(Id, Range.MinValue, Range.MaxValue, Nudge, bFormatAsInt);
				Range.SetNudgeValue(Nudge);
				Range.bIntRange = bFormatAsInt != 0;

				FLOAT CurrentValue = Range.GetCurrentValue();
				Settings->GetRangedPropertyValue(Id, CurrentValue);
				Range.SetCurrentValue(CurrentValue, TRUE);
				return TRUE;
			}

			Text = Settings->GetPropertyAsStringByName(Tag);
			if (!Text.IsEmpty() && !bIsAListRow)
			{
				if (const UUIDataProvider_SettingsArray* Array = FindSettingArray(Tag))
				{
					const FName SelectedValue(*Text);
					for (INT Index = 0; Index < Array->Values.Num(); ++Index)
					{
						const FIdToStringMapping& Choice = Array->Values(Index);
						if (Choice.Name == SelectedValue)
						{
							ValueId = Choice.Id;
							break;
						}
					}
				}
			}
		}
	}

	if (Text.IsEmpty() && ValueId == INDEX_NONE)
	{
		return FALSE;
	}

	FieldValue.PropertyTag = Tag;
	FieldValue.StringValue = Text;
	if (ValueId != INDEX_NONE)
	{
		FieldValue.ArrayValue.AddItem(ValueId);
	}
	return TRUE;
}

UBOOL UUIDataProvider_Settings::SetFieldValue(const FString& FieldName,
	const FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	if (const UBOOL Result = Super::SetFieldValue(FieldName, FieldValue, ArrayIndex))
	{
		return Result;
	}

	const FName Tag(*FieldName);
	const UBOOL bHasArraySelection = FieldValue.StringValue.IsEmpty() && FieldValue.ArrayValue.Num() > 0;
	INT Id;
	if (bHasArraySelection)
	{
		if (Settings->GetStringSettingId(Tag, Id))
		{
			Settings->SetStringSettingValue(Id, FieldValue.ArrayValue(0), FALSE);
			return TRUE;
		}
	}
	else if (const UBOOL Result = Settings->SetStringSettingValueFromStringByName(Tag, FieldValue.StringValue))
	{
		return Result;
	}

	BYTE MappingType;
	if (!Settings->GetPropertyId(Tag, Id) || !Settings->GetPropertyMappingType(Id, MappingType))
	{
		return FALSE;
	}
	if (MappingType == PVMT_Ranged)
	{
		return Settings->SetRangedPropertyValue(Id, FieldValue.RangeValue.GetCurrentValue());
	}
	return bHasArraySelection ? FALSE : Settings->SetPropertyFromStringByName(Tag, FieldValue.StringValue);
}

FString UUIDataProvider_Settings::GenerateFillerData(const FString& Field)
{
	FString Result = Super::GenerateFillerData(Field);
	if (Result.IsEmpty())
	{
		const FName Tag(*Field);
		const FName SettingValue = Settings->GetStringSettingValueNameByName(Tag);
		if (SettingValue != NAME_None)
		{
			Result = SettingValue.ToString();
		}
		if (Result.IsEmpty())
		{
			Result = Settings->GetPropertyAsStringByName(Tag);
		}
	}
	return Result;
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
