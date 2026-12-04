class UIDataStore_OnlineGameSettings extends UIDataStore_Settings
	native
	transient
	abstract;

struct native GameSettingsCfg
{
	var class<OnlineGameSettings> GameSettingsClass;
	var UIDataProvider_Settings Provider;
	var OnlineGameSettings GameSettings;
	var name SettingsName;
};

var const array<GameSettingsCfg> GameSettingsCfgList;
var int SelectedIndex;

event bool CreateGame(byte ControllerIndex)
{
	local OnlineSubsystem OnlineSub;
	local OnlineGameInterface GameInterface;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		GameInterface = OnlineSub.GameInterface;
		if (GameInterface != OnlineGameInterface(None))
		{
			return GameInterface.CreateOnlineGame(ControllerIndex, GameSettingsCfgList[SelectedIndex].GameSettings);
		}
	}
	return false;
}

event OnlineGameSettings GetCurrentGameSettings()
{
	return GameSettingsCfgList[SelectedIndex].GameSettings;
}

event UIDataProvider_Settings GetCurrentProvider()
{
	return GameSettingsCfgList[SelectedIndex].Provider;
}

event SetCurrentByIndex(int NewIndex)
{
	if ((NewIndex > 0) && (NewIndex < GameSettingsCfgList.Length))
	{
		SelectedIndex = NewIndex;
		NotifyPropertyChanged();
		RefreshSubscribers(, true, GetCurrentProvider());
	}
}

event SetCurrentByName(name SettingsName)
{
	local int Index;

	Index = 0;
	while (Index < GameSettingsCfgList.Length)
	{
		if (GameSettingsCfgList[Index].SettingsName == SettingsName)
		{
			SelectedIndex = Index;
			NotifyPropertyChanged();
			RefreshSubscribers(, true, GetCurrentProvider());
			return;
		}
		Index++;
	}
}

event MoveToNext()
{
	SelectedIndex = Min((SelectedIndex + 1), (GameSettingsCfgList.Length - 1));
	NotifyPropertyChanged();
	RefreshSubscribers(, true, GetCurrentProvider());
}

event MoveToPrevious()
{
	SelectedIndex = Max((SelectedIndex - 1), 0);
	NotifyPropertyChanged();
	RefreshSubscribers(, true, GetCurrentProvider());
}

defaultproperties
{
	Tag=OnlineGameSettings
	WriteAccessType=ACCESS_WriteAll
}
