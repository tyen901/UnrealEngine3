class OnlineStats extends Object
	native
	abstract
	dependson(Settings);

struct native StatPeriodFlags
{
	var bool bIndefinite;
	var bool bDaily;
	var bool bWeekly;
	var bool bBiweekly;
	var bool bMonthly;
	var bool bQuarterly;
	var bool bYearly;
};

struct native IdToStatKeyMapping
{
	var int StatId;
	var string StatKey;

	structdefaultproperties
	{
		StatKey=""
	}
};

var const array<Settings.StringIdToStringMapping> ViewIdMappings;
var array<IdToStatKeyMapping> IdToStatKeyMappings;

native function bool GetViewId(name ViewName, out int ViewId);

native function name GetViewName(int ViewId);

event string GetStatKey(int Id)
{
	local int Idx;

	Idx = 0;
	while (Idx < IdToStatKeyMappings.Length)
	{
		if (IdToStatKeyMappings[Idx].StatId == Id)
		{
			return IdToStatKeyMappings[Idx].StatKey;
		}
		Idx++;
	}
	return "";
}
