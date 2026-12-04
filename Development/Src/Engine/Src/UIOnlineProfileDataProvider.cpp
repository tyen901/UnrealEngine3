#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIDataProvider_OnlinePlayerDataBase);
IMPLEMENT_CLASS(UUIDataProvider_OnlineProfileSettings);
IMPLEMENT_CLASS(UUIDataProvider_OnlineProfileSettingsArray);

static_assert(sizeof(UUIDataProvider_OnlinePlayerDataBase) == 0x5c);
static_assert(sizeof(UUIDataProvider_OnlineProfileSettings) == 0x78);
static_assert(sizeof(FProfileSettingsArrayProvider) == 0x10);
static_assert(offsetof(UUIDataProvider_OnlineProfileSettings, ProfileSettingsArrayProviders) == 0x6c);
static_assert(sizeof(UUIDataProvider_OnlineProfileSettingsArray) == 0x88);
static_assert(offsetof(UUIDataProvider_OnlineProfileSettingsArray, ProfileSettings) == 0x60);

void UUIDataProvider_OnlineProfileSettings::BindProfile(UOnlineProfileSettings* InProfile)
{
	Profile = InProfile;
	for (INT Index = 0; Index < Profile->ProfileMappings.Num(); ++Index)
	{
		const FSettingsPropertyPropertyMetaData& Mapping = Profile->ProfileMappings(Index);
		if (Mapping.MappingType != PVMT_IdMapped && Mapping.MappingType != PVMT_PredefinedValues)
			continue;
		UUIDataProvider_OnlineProfileSettingsArray* Provider =
			ConstructObject<UUIDataProvider_OnlineProfileSettingsArray>(UUIDataProvider_OnlineProfileSettingsArray::StaticClass());
		Provider->BindProfileSetting(Profile, Mapping);
		ProfileSettingsArrayProviders.AddItem(FProfileSettingsArrayProvider{Mapping.Id, Provider->ProfileSettingsName, Provider});
	}
}

UBOOL UUIDataProvider_OnlineProfileSettings::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	const FName Field(*FieldName, FNAME_Find);
	INT SettingId;
	if (!Profile->GetProfileSettingId(Field, SettingId))
		return FALSE;

	BYTE MappingType = PVMT_RawValue;
	Profile->GetProfileSettingMappingType(SettingId, MappingType);
	UBOOL bFound = FALSE;
	if (MappingType == PVMT_Ranged)
	{
		BYTE FormatAsInt = FALSE;
		FLOAT MinValue = 0.0f, MaxValue = 0.0f, NudgeValue = 0.0f, CurrentValue = 0.0f;
		Profile->GetProfileSettingRange(SettingId, MinValue, MaxValue, NudgeValue, FormatAsInt);
		Profile->GetRangedProfileSettingValue(SettingId, CurrentValue);
		FieldValue.RangeValue = FUIRangeData(CurrentValue, MinValue, MaxValue, NudgeValue, FormatAsInt);
		FieldValue.PropertyType = DATATYPE_RangeProperty;
		FieldValue.PropertyTag = Field;
		bFound = TRUE;
	}
	else if (Profile->GetProfileSettingValueByName(Field, FieldValue.StringValue))
	{
		FieldValue.PropertyTag = Field;
		FieldValue.PropertyType = DATATYPE_Property;
		bFound = TRUE;
	}

	for (INT Index = 0; Index < ProfileSettingsArrayProviders.Num(); ++Index)
	{
		const FProfileSettingsArrayProvider& Mapping = ProfileSettingsArrayProviders(Index);
		if (Mapping.ProfileSettingsId == SettingId)
		{
			Mapping.Provider->GetFieldValue(Field.ToString(), FieldValue, ArrayIndex);
			return TRUE;
		}
	}
	return bFound;
}

UBOOL UUIDataProvider_OnlineProfileSettings::SetFieldValue(const FString& FieldName,
	const FUIProviderFieldValue& FieldValue, INT ArrayIndex)
{
	const FName Field(*FieldName, FNAME_Find);
	INT SettingId;
	if (!Profile->GetProfileSettingId(Field, SettingId))
		return FALSE;

	UBOOL bSet = FALSE;
	UBOOL bChanged = FALSE;
	if (FieldValue.PropertyType == DATATYPE_Collection)
	{
		for (INT Index = 0; Index < ProfileSettingsArrayProviders.Num(); ++Index)
		{
			const FProfileSettingsArrayProvider& Mapping = ProfileSettingsArrayProviders(Index);
			if (Mapping.ProfileSettingsId != SettingId)
				continue;

			FUIProviderFieldValue OldValue;
			Mapping.Provider->GetFieldValue(FieldName, OldValue, ArrayIndex);
			if (Mapping.Provider->SetFieldValue(FieldName, FieldValue, ArrayIndex))
			{
				bChanged = !(OldValue.ArrayValue == FieldValue.ArrayValue)
					|| OldValue.StringValue != FieldValue.StringValue
					|| OldValue.RangeValue.GetCurrentValue() != FieldValue.RangeValue.GetCurrentValue();
			}
			bSet = TRUE;
			break;
		}
	}
	if (!bSet)
	{
		BYTE MappingType;
		if (Profile->GetProfileSettingMappingType(SettingId, MappingType))
		{
			if (MappingType == PVMT_Ranged)
			{
				FLOAT OldValue = 0.0f;
				Profile->GetRangedProfileSettingValue(SettingId, OldValue);
				const FLOAT NewValue = FieldValue.RangeValue.GetCurrentValue();
				bSet = Profile->SetRangedProfileSettingValue(SettingId, NewValue);
				bChanged = bSet && OldValue != NewValue;
			}
			else
			{
				FString OldValue;
				Profile->GetProfileSettingValueByName(Field, OldValue);
				bSet = Profile->SetProfileSettingValueByName(Field, FieldValue.StringValue);
				bChanged = bSet && OldValue != FieldValue.StringValue;
			}
		}
	}

	if (bChanged)
	{
		static const FName NotifyPropertyChanged(TEXT("NotifyPropertyChanged"));
		FName ChangedField = Field;
		ProcessEvent(FindFunctionChecked(NotifyPropertyChanged), &ChangedField);
	}
	return bSet;
}

void UUIDataProvider_OnlineProfileSettings::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	for (INT Index = 0; Index < ProfileSettingsArrayProviders.Num(); ++Index)
	{
		const FProfileSettingsArrayProvider& Mapping = ProfileSettingsArrayProviders(Index);
		OutFields.AddItem(FUIDataProviderField{Mapping.ProfileSettingsName, DATATYPE_Collection, {}});
	}
	for (INT Index = 0; Index < Profile->DefaultSettings.Num(); ++Index)
	{
		const INT SettingId = Profile->DefaultSettings(Index).ProfileSetting.PropertyId;
		BYTE MappingType;
		if (Profile->GetProfileSettingMappingType(SettingId, MappingType)
			&& MappingType != PVMT_PredefinedValues && MappingType != PVMT_IdMapped)
		{
			const BYTE FieldType = MappingType == PVMT_Ranged ? DATATYPE_RangeProperty : DATATYPE_Property;
			OutFields.AddItem(FUIDataProviderField{Profile->GetProfileSettingName(SettingId), FieldType, {}});
		}
	}
}

TScriptInterface<IUIListElementProvider> UUIDataProvider_OnlineProfileSettings::ResolveListElementProvider(
	const FString& PropertyName)
{
	const FName Field(*PropertyName, FNAME_Find);
	for (INT Index = 0; Index < ProfileSettingsArrayProviders.Num(); ++Index)
	{
		const FProfileSettingsArrayProvider& Mapping = ProfileSettingsArrayProviders(Index);
		if (Mapping.ProfileSettingsName == Field)
			return TScriptInterface<IUIListElementProvider>(Mapping.Provider);
	}
	return TScriptInterface<IUIListElementProvider>();
}

void UUIDataProvider_OnlineProfileSettingsArray::BindProfileSetting(UOnlineProfileSettings* Profile,
	const FSettingsPropertyPropertyMetaData& Mapping)
{
	ProfileSettings = Profile;
	ProfileSettingId = Mapping.Id;
	ProfileSettingsName = Profile->GetProfileSettingName(ProfileSettingId);
	ColumnHeaderText = Profile->GetProfileSettingColumnHeader(ProfileSettingId);
	if (Mapping.MappingType == PVMT_IdMapped)
	{
		Profile->GetProfileSettingValues(ProfileSettingId, Values);
	}
	else
	{
		Values.Empty(Mapping.PredefinedValues.Num());
		for (INT Index = 0; Index < Mapping.PredefinedValues.Num(); ++Index)
			Values.AddItem(FName(*Mapping.PredefinedValues(Index).ToString()));
	}
}

UBOOL UUIDataProvider_OnlineProfileSettingsArray::MatchesTag(const FString& FieldName) const
{
	FString Remainder = FieldName;
	FString FirstTag;
	if (!ParseNextDataTag(Remainder, FirstTag))
		Remainder = FirstTag;
	return FName(*Remainder, FNAME_Find) == ProfileSettingsName;
}

UBOOL UUIDataProvider_OnlineProfileSettingsArray::GetFieldValue(const FString& FieldName,
	FUIProviderFieldValue& FieldValue, INT)
{
	if (!MatchesTag(FieldName))
		return FALSE;
	const FName ValueName = ProfileSettings->GetProfileSettingValueName(ProfileSettingId);
	if (ValueName == NAME_None)
		return FALSE;
	FieldValue.PropertyTag = ProfileSettingsName;
	FieldValue.PropertyType = DATATYPE_Collection;
	FieldValue.StringValue = ValueName.ToString();
	FieldValue.ArrayValue.AddUniqueItem(Values.FindItemIndex(ValueName));
	return TRUE;
}

UBOOL UUIDataProvider_OnlineProfileSettingsArray::SetFieldValue(const FString& FieldName,
	const FUIProviderFieldValue& FieldValue, INT)
{
	if (!MatchesTag(FieldName))
		return FALSE;
	const FString Value = (FieldValue.PropertyType == DATATYPE_Collection || !FieldValue.StringValue.Len())
		&& FieldValue.ArrayValue.Num() > 0 ? Values(FieldValue.ArrayValue(0)).ToString() : FieldValue.StringValue;
	return ProfileSettings->SetProfileSettingValueByName(ProfileSettingsName, Value);
}

void UUIDataProvider_OnlineProfileSettingsArray::GetSupportedDataFields(TArray<FUIDataProviderField>& OutFields)
{
	OutFields.AddItem(FUIDataProviderField{ProfileSettingsName, DATATYPE_Collection, {}});
}

TScriptInterface<IUIListElementProvider> UUIDataProvider_OnlineProfileSettingsArray::ResolveListElementProvider(
	const FString& PropertyName)
{
	return TScriptInterface<IUIListElementProvider>(MatchesTag(PropertyName) ? this : NULL);
}

TArray<FName> UUIDataProvider_OnlineProfileSettingsArray::GetElementProviderTags()
{
	TArray<FName> Tags;
	Tags.AddItem(ProfileSettingsName);
	return Tags;
}

INT UUIDataProvider_OnlineProfileSettingsArray::GetElementCount(FName FieldName)
{
	return MatchesTag(FieldName.ToString()) ? Values.Num() : 0;
}

UBOOL UUIDataProvider_OnlineProfileSettingsArray::GetListElements(FName FieldName, TArray<INT>& OutElements)
{
	if (!MatchesTag(FieldName.ToString()))
		return FALSE;
	for (INT Index = 0; Index < Values.Num(); ++Index)
		OutElements.AddItem(Index);
	return TRUE;
}

TScriptInterface<IUIListElementCellProvider> UUIDataProvider_OnlineProfileSettingsArray::GetElementCellSchemaProvider(
	FName FieldName)
{
	return TScriptInterface<IUIListElementCellProvider>(MatchesTag(FieldName.ToString()) ? this : NULL);
}

TScriptInterface<IUIListElementCellProvider> UUIDataProvider_OnlineProfileSettingsArray::GetElementCellValueProvider(
	FName FieldName, INT)
{
	return GetElementCellSchemaProvider(FieldName);
}

void UUIDataProvider_OnlineProfileSettingsArray::GetElementCellTags(FName FieldName, TMap<FName, FString>& OutTags)
{
	OutTags.Empty();
	OutTags.Set(ProfileSettingsName, ColumnHeaderText);
}

UBOOL UUIDataProvider_OnlineProfileSettingsArray::GetCellFieldType(
	FName FieldName, const FName& CellTag, BYTE& OutFieldType)
{
	if (!MatchesTag(CellTag.ToString()))
		return FALSE;
	OutFieldType = DATATYPE_Property;
	return TRUE;
}

UBOOL UUIDataProvider_OnlineProfileSettingsArray::GetCellFieldValue(FName FieldName, const FName& CellTag,
	INT ListIndex, FUIProviderFieldValue& OutValue, INT ArrayIndex)
{
	if (!MatchesTag(CellTag.ToString()) || !Values.IsValidIndex(ListIndex))
		return FALSE;
	OutValue.PropertyTag = ProfileSettingsName;
	OutValue.PropertyType = DATATYPE_Property;
	OutValue.StringValue = Values(ListIndex).ToString();
	return TRUE;
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIDataProvider_OnlinePlayerDataBase() { return UUIDataProvider_OnlinePlayerDataBase::StaticClass(); }
UClass* StaticClassUIDataProvider_OnlineProfileSettings() { return UUIDataProvider_OnlineProfileSettings::StaticClass(); }
UClass* StaticClassUIDataProvider_OnlineProfileSettingsArray() { return UUIDataProvider_OnlineProfileSettingsArray::StaticClass(); }
}
#endif
