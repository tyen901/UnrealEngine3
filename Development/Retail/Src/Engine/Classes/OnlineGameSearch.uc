class OnlineGameSearch extends Settings
	native;

enum EOnlineGameSearchEntryType
{
	OGSET_Property,
	OGSET_LocalizedSetting,
	OGSET_ObjectProperty
};

enum EOnlineGameSearchComparisonType
{
	OGSCT_Equals,
	OGSCT_NotEquals,
	OGSCT_GreaterThan,
	OGSCT_GreaterThanEquals,
	OGSCT_LessThan,
	OGSCT_LessThanEquals
};

enum EOnlineGameSearchSortType
{
	OGSSO_Ascending,
	OGSSO_Descending
};

struct native NamedObjectProperty
{
	var name ObjectPropertyName;
	var string ObjectPropertyValue;

	structdefaultproperties
	{
		ObjectPropertyValue=""
	}
};

struct native OnlineGameSearchParameter
{
	var int EntryId;
	var name ObjectPropertyName;
	var EOnlineGameSearchEntryType EntryType;
	var EOnlineGameSearchComparisonType ComparisonType;

	structdefaultproperties
	{
		EntryType=OGSET_Property
		ComparisonType=OGSCT_Equals
	}
};

struct native OnlineGameSearchSortClause
{
	var int EntryId;
	var name ObjectPropertyName;
	var EOnlineGameSearchEntryType EntryType;
	var EOnlineGameSearchSortType SortType;

	structdefaultproperties
	{
		EntryType=OGSET_Property
		SortType=OGSSO_Ascending
	}
};

struct native OnlineGameSearchORClause
{
	var array<OnlineGameSearchParameter> OrParams;
};

struct native OnlineGameSearchQuery
{
	var array<OnlineGameSearchORClause> OrClauses;
	var array<OnlineGameSearchSortClause> SortClauses;
};

struct native OnlineGameSearchResult
{
	var const OnlineGameSettings GameSettings;
	var const native pointer PlatformData{void};
};

var int MaxSearchResults;
var Settings.LocalizedStringSetting Query;
var databinding bool bIsLanQuery;
var databinding bool bIsListPlayQuery;
var databinding bool bUsesArbitration;
var const bool bIsSearchInProgress;
var const bool bIsListPlaySearchInProgress;
var databinding int NumListPlayServersAvailable;
var databinding int NumGoldOnlyListPlayServersAvailable;
var databinding int NumJoinableListPlayServersAvailable;
var class<OnlineGameSettings> GameSettingsClass;
var const array<OnlineGameSearchResult> Results;
var array<NamedObjectProperty> NamedProperties;
var const OnlineGameSearchQuery FilterQuery;
var string AdditionalSearchCriteria;

defaultproperties
{
	MaxSearchResults=25
	GameSettingsClass=class'OnlineGameSettings'
}
