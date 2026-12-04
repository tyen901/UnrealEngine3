class DataStoreClient extends UIRoot
	native(inherit)
	config(Engine)
	hidecategories(Object,UIRoot);

struct native transient PlayerDataStoreGroup
{
	var const transient alwaysinit LocalPlayer PlayerOwner;
	var const transient alwaysinit array<UIDataStore> DataStores;
};

var config array<string> GlobalDataStoreClasses;
var const array<UIDataStore> GlobalDataStores;
var config array<string> PlayerDataStoreClassNames;
var const private array<class<UIDataStore> > PlayerDataStoreClasses;
var const array<PlayerDataStoreGroup> PlayerDataStores;

cpptext
{
	virtual void InitializeDataStores();
}

native final function UIDataStore FindDataStore(name DataStoreTag, optional LocalPlayer PlayerOwner);
native final function coerce UIDataStore CreateDataStore(class<UIDataStore> DataStoreClass);
native final function bool RegisterDataStore(UIDataStore DataStore, optional LocalPlayer PlayerOwner);
native final function bool UnregisterDataStore(UIDataStore DataStore);
native final function GetAvailableDataStores(UIScene CurrentScene, out array<UIDataStore> out_DataStores);
native final function int FindPlayerDataStoreIndex(LocalPlayer PlayerOwner) const;

final function class<UIDataStore> FindDataStoreClass(class<UIDataStore> RequiredMetaClass)
{
	local int I;
	local class<UIDataStore> Result;

	for (I = 0; I < GlobalDataStores.Length; I++)
	{
		if (GlobalDataStores[I].IsA(RequiredMetaClass.Name))
		{
			Result = GlobalDataStores[I].Class;
			break;
		}
	}

	if (Result == None)
	{
		for (I = 0; I < PlayerDataStoreClasses.Length; I++)
		{
			if (ClassIsChildOf(PlayerDataStoreClasses[I], RequiredMetaClass))
			{
				Result = PlayerDataStoreClasses[I];
				break;
			}
		}
	}

	return Result;
}

final event NotifyGameSessionEnded()
{
	local int I, DataStoreIndex;
	local array<UIDataStore> DataStoreArray;

	DataStoreArray = GlobalDataStores;
	for (DataStoreIndex = 0; DataStoreIndex < DataStoreArray.Length; DataStoreIndex++)
	{
		if (DataStoreArray[DataStoreIndex].NotifyGameSessionEnded())
		{
			UnregisterDataStore(DataStoreArray[DataStoreIndex]);
		}
	}

	for (I = PlayerDataStores.Length - 1; I >= 0; I--)
	{
		DataStoreArray = PlayerDataStores[I].DataStores;
		for (DataStoreIndex = 0; DataStoreIndex < DataStoreArray.Length; DataStoreIndex++)
		{
			DataStoreArray[DataStoreIndex].NotifyGameSessionEnded();
			UnregisterDataStore(DataStoreArray[DataStoreIndex]);
		}
	}
}

final function DebugDumpDataStoreInfo(bool bVerbose)
{
	// The retail cooked body omits the debug-only dump.
	return;
}

defaultproperties
{
	GlobalDataStoreClasses(0)="Engine.UIDataStore_Strings"
	GlobalDataStoreClasses(1)="Engine.UIDataStore_Images"
	GlobalDataStoreClasses(2)="Engine.UIDataStore_GameResource"
	GlobalDataStoreClasses(3)="Engine.CurrentGameDataStore"
	GlobalDataStoreClasses(4)="Engine.UIDataStore_SessionSettings"
	GlobalDataStoreClasses(5)="Engine.UIDataStore_Fonts"
	GlobalDataStoreClasses(6)="Engine.UIDataStore_Color"
	GlobalDataStoreClasses(7)="Engine.UIDataStore_Gamma"
	GlobalDataStoreClasses(8)="Engine.UIDataStore_Registry"
	GlobalDataStoreClasses(9)="TdGame.UIDataStore_TdMPData"
	GlobalDataStoreClasses(10)="TdGame.UIDataStore_TdGameData"
	GlobalDataStoreClasses(11)="TdGame.UIDataStore_TdMiniMenuData"
	GlobalDataStoreClasses(12)="TdGame.UIDataStore_TdGameSearch_Pursuit"
	GlobalDataStoreClasses(13)="TdGame.UIDataStore_TdMenuItems"
	GlobalDataStoreClasses(14)="TdGame.UIDataStore_TdOnlineStats"
	GlobalDataStoreClasses(15)="TdGame.UIDataStore_TdTimeTrialData"
	GlobalDataStoreClasses(16)="TdGame.UIDataStore_TdLoginData"
	GlobalDataStoreClasses(17)="TdGame.UIDataStore_TdStringAliasMap"
	GlobalDataStoreClasses(18)="TdGame.UIDataStore_TdStringList"
	GlobalDataStoreClasses(19)="TdGame.UIDataStore_TdGameObjectivesData"
	GlobalDataStoreClasses(20)="TdGame.UIDataStore_TdUnlocksData"
	PlayerDataStoreClassNames(0)="Engine.PlayerOwnerDataStore"
	PlayerDataStoreClassNames(1)="Engine.UIDataStore_PlayerSettings"
	PlayerDataStoreClassNames(2)="TdGame.UIDataStore_TdTutorialData"
	PlayerDataStoreClassNames(3)="Engine.UIDataStore_OnlinePlayerData"
	PlayerDataStoreClassNames(4)="TdGame.UIDataStore_TdStringAliasBindingsMap"
}
