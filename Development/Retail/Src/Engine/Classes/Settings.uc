class Settings extends Object
	native
	abstract;

enum EOnlineDataAdvertisementType
{
	ODAT_DontAdvertise,
	ODAT_OnlineService,
	ODAT_QoS
};

enum ESettingsDataType
{
	SDT_Empty,
	SDT_Int32,
	SDT_Int64,
	SDT_Double,
	SDT_String,
	SDT_Float,
	SDT_Blob,
	SDT_DateTime
};

enum EPropertyValueMappingType
{
	PVMT_RawValue,
	PVMT_PredefinedValues,
	PVMT_Ranged,
	PVMT_IdMapped
};

struct native LocalizedStringSetting
{
	var int Id;
	var int ValueIndex;
	var EOnlineDataAdvertisementType AdvertisementType;

	structdefaultproperties
	{
		AdvertisementType=ODAT_DontAdvertise
	}
};

struct native SettingsData
{
	var const ESettingsDataType Type;
	var const int Value1;
	var const native transient Pointer Value2;

	structdefaultproperties
	{
		Type=SDT_Empty
	}
};

struct native SettingsProperty
{
	var int PropertyId;
	var SettingsData Data;
	var EOnlineDataAdvertisementType AdvertisementType;

	structdefaultproperties
	{
		AdvertisementType=ODAT_DontAdvertise
	}
};

struct native StringIdToStringMapping
{
	var const int Id;
	var const localized name Name;
	var const bool bIsWildcard;
};

struct native LocalizedStringSettingMetaData
{
	var const int Id;
	var const name Name;
	var const localized string ColumnHeaderText;
	var const array<StringIdToStringMapping> ValueMappings;

	structdefaultproperties
	{
		ColumnHeaderText=""
	}
};

struct native IdToStringMapping
{
	var const int Id;
	var const localized name Name;
};

struct native SettingsPropertyPropertyMetaData
{
	var const int Id;
	var const name Name;
	var const localized string ColumnHeaderText;
	var const EPropertyValueMappingType MappingType;
	var const array<IdToStringMapping> ValueMappings;
	var const array<SettingsData> PredefinedValues;
	var const float MinVal;
	var const float MaxVal;
	var const float RangeIncrement;

	structdefaultproperties
	{
		ColumnHeaderText=""
		MappingType=PVMT_RawValue
	}
};

var array<LocalizedStringSetting> LocalizedSettings;
var array<SettingsProperty> Properties;
var array<LocalizedStringSettingMetaData> LocalizedSettingsMappings;
var array<SettingsPropertyPropertyMetaData> PropertyMappings;

native static function SetSettingsDataString(out SettingsData Data, string InString);

native static function SetSettingsDataFloat(out SettingsData Data, float InFloat);

native static function SetSettingsDataInt(out SettingsData Data, int InInt);

native static function SetSettingsDataDateTime(out SettingsData Data, int InInt1, int InInt2);

native static function SetSettingsDataBlob(out SettingsData Data, out array<byte> InBlob);

native static function SetSettingsData(out SettingsData Data, out SettingsData Data2Copy);

native static function EmptySettingsData(out SettingsData Data);

native static function string GetSettingsDataString(out SettingsData Data);

native static function float GetSettingsDataFloat(out SettingsData Data);

native static function int GetSettingsDataInt(out SettingsData Data);

native static function GetSettingsDataBlob(out SettingsData Data, out array<byte> OutBlob);

native static function GetSettingsDataDateTime(out SettingsData Data, out int OutInt1, out int OutInt2);

native function SetStringSettingValue(int StringSettingId, int ValueIndex, bool bShouldAutoAdd);

native function bool GetStringSettingValue(int StringSettingId, out int ValueIndex);

native function bool GetStringSettingValueNames(int StringSettingId, out array<IdToStringMapping> Values);

native function SetStringSettingValueByName(name StringSettingName, int ValueIndex, bool bShouldAutoAdd);

native function bool GetStringSettingValueByName(name StringSettingName, out int ValueIndex);

native function bool GetStringSettingId(name StringSettingName, out int StringSettingId);

native function name GetStringSettingName(int StringSettingId);

native function string GetStringSettingColumnHeader(int StringSettingId);

native function bool IsWildcardStringSetting(int StringSettingId);

native function name GetStringSettingValueName(int StringSettingId, int ValueIndex);

native function name GetStringSettingValueNameByName(name StringSettingName);

native function bool SetStringSettingValueFromStringByName(name StringSettingName, const out string NewValue);

native function bool GetPropertyId(name PropertyName, out int PropertyId);

native function name GetPropertyName(int PropertyId);

native function string GetPropertyColumnHeader(int PropertyId);

native function string GetPropertyAsString(int PropertyId);

native function string GetPropertyAsStringByName(name PropertyName);

native function bool SetPropertyFromStringByName(name PropertyName, const out string NewValue);

native function SetFloatProperty(int PropertyId, float Value);

native function bool GetFloatProperty(int PropertyId, out float Value);

native function SetIntProperty(int PropertyId, int Value);

native function bool GetIntProperty(int PropertyId, out int Value);

native function SetStringProperty(int PropertyId, string Value);

native function bool GetStringProperty(int PropertyId, out string Value);

native function ESettingsDataType GetPropertyType(int PropertyId);

native function UpdateStringSettings(
	const out array<LocalizedStringSetting> Settings,
	optional bool bShouldAddIfMissing
);

native function UpdateProperties(const out array<SettingsProperty> Props, optional bool bShouldAddIfMissing);

native function bool HasProperty(int PropertyId);

native function bool HasStringSetting(int SettingId);

native function bool GetPropertyMappingType(int PropertyId, out EPropertyValueMappingType OutType);

native function bool GetPropertyRange(
	int PropertyId,
	out float OutMinValue,
	out float OutMaxValue,
	out float RangeIncrement,
	out byte bFormatAsInt
);

native function bool SetRangedPropertyValue(int PropertyId, float NewValue);

native function bool GetRangedPropertyValue(int PropertyId, out float OutValue);

native function GetQoSAdvertisedProperties(out array<SettingsProperty> QoSProps);

native function GetQoSAdvertisedStringSettings(out array<LocalizedStringSetting> QoSSettings);

native function AppendDataBindingsToURL(out string URL);

native function AppendPropertiesToURL(out string URL);

native function AppendContextsToURL(out string URL);

native function BuildURL(out string URL);

native function UpdateFromURL(const out string URL, GameInfo Game);
