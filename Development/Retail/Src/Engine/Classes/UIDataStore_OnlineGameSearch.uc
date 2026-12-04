class UIDataStore_OnlineGameSearch extends UIDataStore_Remote
	native(UIPrivate)
	implements(UIListElementProvider, UIListElementCellProvider)
	transient
	abstract
	dependson(OnlineGameSearch);

var const name SearchResultsName;
var OnlineSubsystem OnlineSub;
var OnlineGameInterface GameInterface;

struct native GameSearchCfg
{
	var class<OnlineGameSearch> GameSearchClass;
	var class<OnlineGameSettings> DefaultGameSettingsClass;
	var class<UIDataProvider_Settings> SearchResultsProviderClass;
	var UIDataProvider_Settings DesiredSettingsProvider;
	var array<UIDataProvider_Settings> SearchResults;
	var OnlineGameSearch Search;
	var name SearchName;
};

var const array<GameSearchCfg> GameSearchCfgList;
var int SelectedIndex;
var int ActiveSearchIndex;

event Init()
{
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		GameInterface = OnlineSub.GameInterface;
		if (GameInterface != None)
		{
			GameInterface.AddFindOnlineGamesCompleteDelegate(OnSearchComplete);
		}
	}
}

function bool InvalidateCurrentSearchResults()
{
	local bool bResult;
	local OnlineGameSearch ActiveSearch;

	ActiveSearch = GetActiveGameSearch();
	if (ActiveSearch != None)
	{
		if (GameInterface.FreeSearchResults(ActiveSearch))
		{
			BuildSearchResults();
			RefreshSubscribers(SearchResultsName, true, GameSearchCfgList[SelectedIndex].DesiredSettingsProvider);
			bResult = true;
		}
	}
	return bResult;
}

event bool SubmitGameSearch(byte ControllerIndex, optional bool bInvalidateExistingSearchResults=true)
{
	if (OnlineSub != None && GameInterface != None)
	{
		if (bInvalidateExistingSearchResults || ActiveSearchIndex == SelectedIndex)
			InvalidateCurrentSearchResults();

		if (ActiveSearchIndex == INDEX_NONE || !GameSearchCfgList[ActiveSearchIndex].Search.bIsSearchInProgress)
			ActiveSearchIndex = SelectedIndex;

		if (OverrideQuerySubmission(ControllerIndex, GameSearchCfgList[ActiveSearchIndex].Search))
			return true;

		InvalidateCurrentSearchResults();
		return GameInterface.FindOnlineGames(ControllerIndex, GameSearchCfgList[ActiveSearchIndex].Search);
	}

	return false;
}

protected function bool OverrideQuerySubmission(byte ControllerId, OnlineGameSearch Search)
{
	return false;
}

function OnSearchComplete(bool bWasSuccessful)
{
	if (bWasSuccessful == true)
	{
		BuildSearchResults();
		NotifyPropertyChanged(SearchResultsName);
		RefreshSubscribers(SearchResultsName, false, GameSearchCfgList[ActiveSearchIndex].DesiredSettingsProvider);
	}
}

event bool GetSearchResultFromIndex(int ListIndex, out OnlineGameSearchResult Result)
{
	if (ListIndex >= 0 && ListIndex < GameSearchCfgList[SelectedIndex].Search.Results.Length)
	{
		Result = GameSearchCfgList[SelectedIndex].Search.Results[ListIndex];
		return true;
	}
	return false;
}

event bool ShowHostGamercard(byte ControllerIndex, int ListIndex)
{
	local OnlinePlayerInterfaceEx PlayerExt;
	local OnlineGameSettings Game;

	if (ListIndex >= 0 && ListIndex < GameSearchCfgList[SelectedIndex].Search.Results.Length)
	{
		if (OnlineSub != None)
		{
			PlayerExt = OnlineSub.PlayerInterfaceEx;
			if (PlayerExt != None)
			{
				Game = GameSearchCfgList[SelectedIndex].Search.Results[ListIndex].GameSettings;
				return PlayerExt.ShowGamerCardUI(ControllerIndex, Game.OwningPlayerId);
			}
		}
	}
}

native function BuildSearchResults();

event OnlineGameSearch GetCurrentGameSearch()
{
	if (SelectedIndex >= 0 && SelectedIndex < GameSearchCfgList.Length)
	{
		return GameSearchCfgList[SelectedIndex].Search;
	}
	return None;
}

event OnlineGameSearch GetActiveGameSearch()
{
	if (ActiveSearchIndex >= 0 && ActiveSearchIndex < GameSearchCfgList.Length)
	{
		return GameSearchCfgList[ActiveSearchIndex].Search;
	}
	return None;
}

function int FindSearchConfigurationIndex(name SearchTag)
{
	local int Index;

	for (Index = 0; Index < GameSearchCfgList.Length; Index++)
	{
		if (GameSearchCfgList[Index].SearchName == SearchTag)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

event SetCurrentByIndex(int NewIndex, optional bool bInvalidateExistingSearchResults=true)
{
	if (NewIndex >= 0 && NewIndex < GameSearchCfgList.Length)
	{
		SelectedIndex = NewIndex;
		if (!bInvalidateExistingSearchResults || !InvalidateCurrentSearchResults())
		{
			RefreshSubscribers(SearchResultsName, true, GameSearchCfgList[SelectedIndex].DesiredSettingsProvider);
		}
	}
}

event SetCurrentByName(name SearchName, optional bool bInvalidateExistingSearchResults=true)
{
	local int Index;

	Index = FindSearchConfigurationIndex(SearchName);
	if (Index != INDEX_NONE)
	{
		SelectedIndex = Index;
		if (!bInvalidateExistingSearchResults || !InvalidateCurrentSearchResults())
		{
			RefreshSubscribers(SearchResultsName, true, GameSearchCfgList[SelectedIndex].DesiredSettingsProvider);
		}
	}
}

event MoveToNext(optional bool bInvalidateExistingSearchResults=true)
{
	SelectedIndex = Min(SelectedIndex + 1, GameSearchCfgList.Length - 1);
	if (!bInvalidateExistingSearchResults || !InvalidateCurrentSearchResults())
	{
		RefreshSubscribers(SearchResultsName, true, GameSearchCfgList[SelectedIndex].DesiredSettingsProvider);
	}
}

event MoveToPrevious(optional bool bInvalidateExistingSearchResults=true)
{
	SelectedIndex = Max(SelectedIndex - 1, 0);
	if (!bInvalidateExistingSearchResults || !InvalidateCurrentSearchResults())
	{
		RefreshSubscribers(SearchResultsName, true, GameSearchCfgList[SelectedIndex].DesiredSettingsProvider);
	}
}

function ClearAllSearchResults()
{
	local int OriginalActiveIndex, GameTypeIndex;

	OriginalActiveIndex = ActiveSearchIndex;
	if (GameInterface != None)
	{
		for (GameTypeIndex = 0; GameTypeIndex < GameSearchCfgList.Length; GameTypeIndex++)
		{
			ActiveSearchIndex = GameTypeIndex;
			if (GameInterface.FreeSearchResults(GameSearchCfgList[GameTypeIndex].Search))
			{
				BuildSearchResults();
			}
		}
	}
	ActiveSearchIndex = OriginalActiveIndex;
}

defaultproperties
{
	SearchResultsName=SearchResults
	ActiveSearchIndex=INDEX_NONE
	Tag=OnlineGameSearch
	WriteAccessType=ACCESS_WriteAll
}
