class DataStoreClient extends UIRoot
	native(inherit)
	config(Engine)
	hidecategories(Object,UIRoot);

struct native transient PlayerDataStoreGroup
{
	var const transient LocalPlayer PlayerOwner;
	var const transient array<UIDataStore> DataStores;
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

final function DebugDumpDataStoreInfo(bool bVerbose);
