class CurrentGameDataStore extends UIDataStore_GameState
	native(UIPrivate);

struct native GameDataProviderTypes
{
	var const class<GameInfoDataProvider> GameDataProviderClass;
	var const class<PlayerDataProvider> PlayerDataProviderClass;
	var const class<TeamDataProvider> TeamDataProviderClass;
};

var const GameDataProviderTypes ProviderTypes;
var GameInfoDataProvider GameData;
var array<PlayerDataProvider> PlayerData;
var array<TeamDataProvider> TeamData;

final function CreateGameDataProvider(GameReplicationInfo GRI)
{
	if (GRI != None)
	{
		GameData=new ProviderTypes.GameDataProviderClass;
		GameData.BindProviderInstance(GRI);
	}
}

final function AddPlayerDataProvider(PlayerReplicationInfo PRI)
{
	local int ExistingIndex;
	local PlayerDataProvider DataProvider;

	if (PRI != None && GameData != None)
	{
		ExistingIndex=FindPlayerDataProviderIndex(PRI);
		if (ExistingIndex == INDEX_NONE)
		{
			DataProvider=new ProviderTypes.PlayerDataProviderClass;
			if (DataProvider.BindProviderInstance(PRI))
			{
				PlayerData[PlayerData.Length]=DataProvider;
			}
		}
	}
}

final function RemovePlayerDataProvider(PlayerReplicationInfo PRI)
{
	local int ExistingIndex;

	if (PRI != None)
	{
		ExistingIndex=FindPlayerDataProviderIndex(PRI);
		if (ExistingIndex != INDEX_NONE)
		{
			if (PlayerData[ExistingIndex].CleanupDataProvider())
			{
				PlayerData.Remove(ExistingIndex, 1);
			}
		}
	}
}

final function AddTeamDataProvider(TeamInfo TI)
{
	local int ExistingIndex;
	local TeamDataProvider DataProvider;

	if (TI != None && GameData != None)
	{
		ExistingIndex=FindTeamDataProviderIndex(TI);
		if (ExistingIndex == INDEX_NONE)
		{
			DataProvider=new ProviderTypes.TeamDataProviderClass;
			if (DataProvider.BindProviderInstance(TI))
			{
				TeamData[TeamData.Length]=DataProvider;
			}
		}
	}
}

final function RemoveTeamDataProvider(TeamInfo TI)
{
	local int ExistingIndex;

	if (TI != None)
	{
		ExistingIndex=FindTeamDataProviderIndex(TI);
		if (ExistingIndex != INDEX_NONE)
		{
			if (TeamData[ExistingIndex].CleanupDataProvider())
			{
				TeamData.Remove(ExistingIndex, 1);
			}
		}
	}
}

final function int FindPlayerDataProviderIndex(PlayerReplicationInfo PRI)
{
	local int I, Result;

	Result=INDEX_NONE;
	for (I=0; I<PlayerData.Length; I++)
	{
		if (PlayerData[I].GetDataSource() == PRI)
		{
			Result=I;
			break;
		}
	}
	return Result;
}

final function int FindTeamDataProviderIndex(TeamInfo TI)
{
	local int I, Result;

	Result=INDEX_NONE;
	for (I=0; I<TeamData.Length; I++)
	{
		if (TeamData[I].GetDataSource() == TI)
		{
			Result=I;
			break;
		}
	}
	return Result;
}

final function PlayerDataProvider GetPlayerDataProvider(PlayerReplicationInfo PRI)
{
	local int Index;
	local PlayerDataProvider Provider;

	Index=FindPlayerDataProviderIndex(PRI);
	if (Index != INDEX_NONE)
	{
		Provider=PlayerData[Index];
	}
	return Provider;
}

final function TeamDataProvider GetTeamDataProvider(TeamInfo TI)
{
	local int Index;
	local TeamDataProvider Provider;

	Index=FindTeamDataProviderIndex(TI);
	if (Index != INDEX_NONE)
	{
		Provider=TeamData[Index];
	}
	return Provider;
}

final function ClearDataProviders()
{
	local int I;

	if (GameData != None)
	{
		GameData.CleanupDataProvider();
	}
	for (I=0; I<PlayerData.Length; I++)
	{
		PlayerData[I].CleanupDataProvider();
	}
	for (I=0; I<TeamData.Length; I++)
	{
		TeamData[I].CleanupDataProvider();
	}

	GameData=None;
	PlayerData.Length=0;
	TeamData.Length=0;
}

function bool NotifyGameSessionEnded()
{
	ClearDataProviders();
	return false;
}

defaultproperties
{
	Tag=CurrentGame
	ProviderTypes=(GameDataProviderClass=class'GameInfoDataProvider',PlayerDataProviderClass=class'PlayerDataProvider',TeamDataProviderClass=class'TeamDataProvider')
}
