class TeamInfo extends ReplicationInfo
	native(ReplicationInfo)
	nativereplication
	hidecategories(Navigation, Movement, Collision);

var const localized databinding string TeamName;
var databinding int Size;
var databinding float Score;
var databinding repnotify int TeamIndex;
var databinding Color TeamColor;

cpptext
{
	INT* GetOptimizedRepList(BYTE* Recent, FPropertyRetirement* Retire, INT* Ptr, UPackageMap* Map, UActorChannel* Channel);
}

replication
{
	if (bNetDirty && Role == ROLE_Authority)
		Score;

	if (bNetInitial && Role == ROLE_Authority)
		TeamName, TeamIndex;
}

simulated event ReplicatedEvent(name VarName)
{
	if (VarName == 'TeamIndex')
	{
		if (WorldInfo.GRI != None)
		{
			WorldInfo.GRI.SetTeam(TeamIndex, self);
		}
	}
	else
	{
		Super.ReplicatedEvent(VarName);
	}
}

simulated event Destroyed()
{
	local TeamInfo OtherTeam;

	Super.Destroyed();
	if (WorldInfo.GRI != None)
	{
		foreach DynamicActors(class'TeamInfo', OtherTeam)
		{
			if (OtherTeam != self && OtherTeam.TeamIndex == TeamIndex)
			{
				WorldInfo.GRI.SetTeam(TeamIndex, OtherTeam);
				break;
			}
		}
	}
}

function bool AddToTeam(Controller Other)
{
	local bool bSuccess;
	local Controller P;

	if (Other == None)
	{
		return false;
	}

	if (Other.PlayerReplicationInfo == None)
	{
		ScriptTrace();
		return false;
	}

	Size++;
	Other.PlayerReplicationInfo.Team = self;
	Other.PlayerReplicationInfo.bForceNetUpdate = true;
	bSuccess = false;
	if (Other.IsA('PlayerController'))
	{
		Other.PlayerReplicationInfo.TeamId = 0;
	}
	else
	{
		Other.PlayerReplicationInfo.TeamId = 1;
	}

	while (!bSuccess)
	{
		bSuccess = true;
		foreach WorldInfo.AllControllers(class'Controller', P)
		{
			if (P.bIsPlayer && P != Other && P.PlayerReplicationInfo != None
				&& P.PlayerReplicationInfo.Team == Other.PlayerReplicationInfo.Team
				&& P.PlayerReplicationInfo.TeamId == Other.PlayerReplicationInfo.TeamId)
			{
				bSuccess = false;
				break;
			}
		}

		if (!bSuccess)
		{
			Other.PlayerReplicationInfo.TeamId++;
		}
	}
	return true;
}

function RemoveFromTeam(Controller Other)
{
	Size--;
}

simulated function string GetHumanReadableName()
{
	return TeamName;
}

simulated function Color GetHUDColor()
{
	return TeamColor;
}

function Color GetTextColor()
{
	return TeamColor;
}

simulated native function byte GetTeamNum();

defaultproperties
{
	TeamName="Team"
	TeamIndex=-1
	TeamColor=(R=255,G=64,B=64,A=255)
	TickGroup=TG_DuringAsyncWork
	NetUpdateFrequency=2
}
