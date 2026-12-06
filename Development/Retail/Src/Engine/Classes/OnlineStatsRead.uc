class OnlineStatsRead extends OnlineStats
	native
	abstract
	dependson(OnlineSubsystem);

struct native OnlineStatsColumn
{
	var const int ColumnNo;
	var const Settings.SettingsData StatValue;
};

struct native OnlineStatsRow
{
	var const OnlineSubsystem.UniqueNetId PlayerId;
	var const Settings.SettingsData Rank;
	var const string NickName;
	var const array<OnlineStatsColumn> Columns;

	structdefaultproperties
	{
		NickName=""
	}
};

struct native ColumnMetaData
{
	var const int Id;
	var const name Name;
	var const localized string ColumnName;

	structdefaultproperties
	{
		ColumnName=""
	}
};

var const int ViewId;
var const int SortColumnId;
var const array<int> ColumnIds;
var const int TotalRowsInView;
var const array<OnlineStatsRow> Rows;
var const array<ColumnMetaData> ColumnMappings;
var const string ViewName;
var OnlineStats.StatPeriodFlags PeriodFlags;
var int PeriodPast;
var array<Settings.ESettingsDataType> ColumnTypes;
var bool SortAscending;

delegate OnStatsReadComplete();
