class UIDataStore_OnlineStats extends UIDataStore_Remote
	native
	implements(UIListElementProvider, UIListElementCellProvider)
	transient
	abstract
	dependson(OnlineSubsystem);

enum EStatsFetchType
{
	SFT_Player,
	SFT_CenteredOnPlayer,
	SFT_Friends,
	SFT_TopRankings
};

struct native PlayerNickMetaData
{
	var const name PlayerNickName;
	var const localized string PlayerNickColumnName;

	structdefaultproperties
	{
		PlayerNickColumnName=""
	}
};

struct native RankMetaData
{
	var const name RankName;
	var const localized string RankColumnName;

	structdefaultproperties
	{
		RankColumnName=""
	}
};

var array<class<OnlineStatsRead> > StatsReadClasses;
var const name StatsReadName;
var const PlayerNickMetaData PlayerNickData;
var const RankMetaData RankNameMetaData;
var const name TotalRowsName;
var array<OnlineStatsRead> StatsReadObjects;
var OnlineStatsRead StatsRead;
var EStatsFetchType CurrentReadType;
var OnlineStatsInterface StatsInterface;
var OnlinePlayerInterface PlayerInterface;

event Init()
{
	local OnlineSubsystem OnlineSub;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		StatsInterface = OnlineSub.StatsInterface;
		PlayerInterface = OnlineSub.PlayerInterface;
		StatsInterface.AddReadOnlineStatsCompleteDelegate(OnReadComplete);
	}
}

function SetStatsReadInfo()
{
	StatsRead = StatsReadObjects[0];
	CurrentReadType = SFT_Player;
}

event bool RefreshStats(byte ControllerIndex)
{
	local array<OnlineSubsystem.UniqueNetId> Players;
	local OnlineSubsystem.UniqueNetId PlayerId;

	SetStatsReadInfo();
	StatsInterface.FreeStats(StatsRead);
	OnReadComplete(true);
	switch (CurrentReadType)
	{
	case SFT_Player:
		PlayerInterface.GetUniquePlayerId(ControllerIndex, PlayerId);
		Players[0] = PlayerId;
		if (StatsInterface.ReadOnlineStats(Players, StatsRead) == false)
		{
			return false;
		}
		return true;
	case SFT_CenteredOnPlayer:
		if (StatsInterface.ReadOnlineStatsByRankAroundPlayer(ControllerIndex, StatsRead, 10) == false)
		{
			return false;
		}
		return true;
	case SFT_Friends:
		if (StatsInterface.ReadOnlineStatsForFriends(ControllerIndex, StatsRead) == false)
		{
			return false;
		}
		return true;
	case SFT_TopRankings:
		if (StatsInterface.ReadOnlineStatsByRank(StatsRead) == false)
		{
			return false;
		}
		return true;
	default:
	}
}

event bool ShowGamercard(byte ConrollerIndex, int ListIndex)
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterfaceEx PlayerExt;
	local OnlineSubsystem.UniqueNetId PlayerId;

	if ((ListIndex >= 0) && (ListIndex < StatsRead.Rows.Length))
	{
		OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
		if (OnlineSub != None)
		{
			PlayerExt = OnlineSub.PlayerInterfaceEx;
			if (PlayerExt != None)
			{
				PlayerId = StatsRead.Rows[ListIndex].PlayerId;
				return PlayerExt.ShowGamerCardUI(ConrollerIndex, PlayerId);
			}
		}
	}
}

function OnReadComplete(bool bWasSuccessful)
{
	if (bWasSuccessful)
	{
		SortResultsByRank();
	}
	NotifyPropertyChanged();
	RefreshSubscribers();
}

native function SortResultsByRank();

defaultproperties
{
	StatsReadName=StatsReadResults
	PlayerNickData=(PlayerNickName="Player Nick",PlayerNickColumnName="Player Nick")
	RankNameMetaData=(RankName=Rank,RankColumnName="Rank")
	TotalRowsName=TotalRows
	Tag=OnlineStats
}
