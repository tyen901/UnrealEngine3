/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#include "EnginePrivate.h"

IMPLEMENT_CLASS(UOnlineProfileSettings);

#if UE3_RETAIL_TD
#include "UnCoreNative.h"

static_assert(sizeof(FOnlineProfileSetting) == 0x18);
static_assert(sizeof(UOnlineProfileSettings) == 0x80);
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UOnlineProfileSettings, ProfileSettings) == 0x4c);
static_assert(offsetof(UOnlineProfileSettings, DefaultSettings) == 0x58);
static_assert(offsetof(UOnlineProfileSettings, AsyncState) == 0x7c);
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

void UOnlineProfileSettings::eventScriptSetToDefaults()
{
	static const FName Callback(TEXT("ScriptSetToDefaults"));
	ProcessEvent(FindFunctionChecked(Callback), NULL);
}

void InitializeRetailOnlineProfileSettingsRegistrant(INT& Lookup)
{
	UOnlineProfileSettings::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, [](const TCHAR* Name) -> const Native*
	{
		static const struct { const TCHAR* Name; Native Callback; } Entries[] = {
#define UE3_PROFILE_NATIVE(Method) { TEXT("intUOnlineProfileSettingsexec" #Method), static_cast<Native>(&UOnlineProfileSettings::exec##Method) }
			UE3_PROFILE_NATIVE(GetRangedProfileSettingValue),
			UE3_PROFILE_NATIVE(SetRangedProfileSettingValue),
			UE3_PROFILE_NATIVE(GetProfileSettingRange),
			UE3_PROFILE_NATIVE(GetProfileSettingMappingType),
			UE3_PROFILE_NATIVE(SetDefaultVersionNumber),
			UE3_PROFILE_NATIVE(GetVersionNumber),
			UE3_PROFILE_NATIVE(AppendVersionToSettings),
			UE3_PROFILE_NATIVE(AppendVersionToReadIds),
			UE3_PROFILE_NATIVE(SetToDefaults),
			UE3_PROFILE_NATIVE(SetProfileSettingValueFloat),
			UE3_PROFILE_NATIVE(SetProfileSettingValueInt),
			UE3_PROFILE_NATIVE(SetProfileSettingValueId),
			UE3_PROFILE_NATIVE(GetProfileSettingValueFloat),
			UE3_PROFILE_NATIVE(GetProfileSettingValueInt),
			UE3_PROFILE_NATIVE(GetProfileSettingValueId),
			UE3_PROFILE_NATIVE(SetProfileSettingValue),
			UE3_PROFILE_NATIVE(SetProfileSettingValueByName),
			UE3_PROFILE_NATIVE(GetProfileSettingValueByName),
			UE3_PROFILE_NATIVE(GetProfileSettingValues),
			UE3_PROFILE_NATIVE(GetProfileSettingValueName),
			UE3_PROFILE_NATIVE(GetProfileSettingValue),
			UE3_PROFILE_NATIVE(IsProfileSettingIdMapped),
			UE3_PROFILE_NATIVE(GetProfileSettingColumnHeader),
			UE3_PROFILE_NATIVE(GetProfileSettingName),
			UE3_PROFILE_NATIVE(GetProfileSettingId),
#undef UE3_PROFILE_NATIVE
		};
		for (const auto& Entry : Entries)
			if (appStrcmp(Name, Entry.Name) == 0)
				return &Entry.Callback;
		return NULL;
	});
}
#endif


/**
 * Sets all of the profile settings to their default values
 */
void UOnlineProfileSettings::SetToDefaults(void)
{
	ProfileSettings.Empty();
	// Add all of the defaults for this user
	for (INT Index = 0; Index < DefaultSettings.Num(); Index++)
	{
		// Copy the default into that user's settings
		INT AddIndex = ProfileSettings.AddZeroed();
		// Deep copy the data
		ProfileSettings(AddIndex) = DefaultSettings(Index);
	}
	// Now append the version
	AppendVersionToSettings();
#if UE3_RETAIL_TD
	eventScriptSetToDefaults();
#endif
}

/**
 * Adds the version id to the read ids if it is not present
 */
void UOnlineProfileSettings::AppendVersionToReadIds(void)
{
	UBOOL bFound = FALSE;
	// Search the read ids for the version number
	for (INT Index = 0; Index < ProfileSettingIds.Num(); Index++)
	{
		if (ProfileSettingIds(Index) == PSI_ProfileVersionNum)
		{
			bFound = TRUE;
			break;
		}
	}
	// Add the version id if missing
	if (bFound == FALSE)
	{
		ProfileSettingIds.AddItem(PSI_ProfileVersionNum);
	}
}

#if !UE3_RETAIL_TD
/**
 * Searches for the profile setting by id and gets the default value index
 *
 * @param ProfileSettingId the id of the profile setting to return
 * @param DefaultId the out value of the default id
 * @param ListIndex the out value of the index where that value lies in the ValueMappings list
 *
 * @return true if the profile setting was found and retrieved the default id, false otherwise
 */
UBOOL UOnlineProfileSettings::GetProfileSettingDefaultId(INT ProfileSettingId, INT& DefaultId, INT& ListIndex)
{
	// Search for the profile setting id in the mappings
	for (INT Index = 0; Index < ProfileMappings.Num(); Index++)
	{
		const FSettingsPropertyPropertyMetaData& MetaData = ProfileMappings(Index);
		if (MetaData.Id == ProfileSettingId)
		{
			// Find the default setting that matches this id
			for (INT Index2 = 0; Index2 < DefaultSettings.Num(); Index2++)
			{
				FOnlineProfileSetting& Setting = DefaultSettings(Index2);
				if (Setting.ProfileSetting.PropertyId == ProfileSettingId)
				{
					// If this is ID mapped, then read the ID
					if (MetaData.MappingType == PVMT_IdMapped)
					{
						Setting.ProfileSetting.Data.GetData(DefaultId);

						// Found the default value, now find that value in the ValueMappings list
						for (INT MapIdx = 0; MapIdx < MetaData.ValueMappings.Num(); MapIdx++)
						{
							if (MetaData.ValueMappings(MapIdx).Id == DefaultId)
							{
								ListIndex = MapIdx;
								break;
							}
						}
						return TRUE;
					}
					else
					{
						return FALSE;
					}
				}
			}
		}
	}
	return FALSE;
}

/**
 * Searches for the profile setting by id and gets the default value int
 *
 * @param ProfileSettingId the id of the profile setting to return the default of
 * @param Value the out value of the default setting
 *
 * @return true if the profile setting was found and retrieved the default int, false otherwise
 */
UBOOL UOnlineProfileSettings::GetProfileSettingDefaultInt(INT ProfileSettingId, INT& DefaultInt)
{
	// Search for the profile setting id in the mappings
	for (INT Index = 0; Index < ProfileMappings.Num(); Index++)
	{
		const FSettingsPropertyPropertyMetaData& MetaData = ProfileMappings(Index);
		if (MetaData.Id == ProfileSettingId)
		{
			// Find the default setting that matches this id
			for (INT Index2 = 0; Index2 < DefaultSettings.Num(); Index2++)
			{
				FOnlineProfileSetting& Setting = DefaultSettings(Index2);
				if (Setting.ProfileSetting.PropertyId == ProfileSettingId)
				{
					// If this is a raw value, then read it
					if (MetaData.MappingType == PVMT_RawValue)
					{
						Setting.ProfileSetting.Data.GetData(DefaultInt);
						return TRUE;
					}
					else
					{
						return FALSE;
					}
				}
			}
		}
	}
	return FALSE;
}

/**
 * Searches for the profile setting by id and gets the default value float
 *
 * @param ProfileSettingId the id of the profile setting to return the default of
 * @param Value the out value of the default setting
 *
 * @return true if the profile setting was found and retrieved the default float, false otherwise
 */
UBOOL UOnlineProfileSettings::GetProfileSettingDefaultFloat(INT ProfileSettingId, FLOAT& DefaultFloat)
{
	// Search for the profile setting id in the mappings
	for (INT Index = 0; Index < ProfileMappings.Num(); Index++)
	{
		const FSettingsPropertyPropertyMetaData& MetaData = ProfileMappings(Index);
		if (MetaData.Id == ProfileSettingId)
		{
			// Find the default setting that matches this id
			for (INT Index2 = 0; Index2 < DefaultSettings.Num(); Index2++)
			{
				FOnlineProfileSetting& Setting = DefaultSettings(Index2);
				if (Setting.ProfileSetting.PropertyId == ProfileSettingId)
				{
					// If this is a raw value, then read it
					if (MetaData.MappingType == PVMT_RawValue)
					{
						Setting.ProfileSetting.Data.GetData(DefaultFloat);
						return TRUE;
					}
					else
					{
						return FALSE;
					}
				}
			}
		}
	}
	return FALSE;
}


#endif
