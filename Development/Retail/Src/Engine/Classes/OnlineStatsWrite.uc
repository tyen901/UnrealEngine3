class OnlineStatsWrite extends OnlineStats
	native
	abstract;

var const array<Settings.StringIdToStringMapping> StatMappings;
var const array<Settings.SettingsProperty> Properties;
var const array<int> ViewIds;
var const array<int> ArbitratedViewIds;
var const int RatingId;
var OnlineStats.StatPeriodFlags PeriodFlags;

delegate OnStatsWriteComplete();

native function bool GetStatId(name StatName, out int StatId);

native function name GetStatName(int StatId);

native function SetFloatStat(int StatId, float Value);

native function SetIntStat(int StatId, int Value);

native function IncrementFloatStat(int StatId, optional float IncBy);

native function IncrementIntStat(int StatId, optional int IncBy);

native function DecrementFloatStat(int StatId, optional float DecBy);

native function DecrementIntStat(int StatId, optional int DecBy);
