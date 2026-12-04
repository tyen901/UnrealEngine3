class PlayerOwnerDataProvider extends PlayerDataProvider
	native(UIPrivate)
	transient
	hidecategories(Object,UIRoot);

var transient PlayerDataProvider PlayerData;

function SetPlayerDataProvider(PlayerDataProvider NewPlayerData)
{
	local Object PRI;
	if (NewPlayerData != None)
	{
		PRI = NewPlayerData.GetDataSource();
		if (PRI != None)
		{
			BindProviderInstance(PRI);
		}
	}
	PlayerData = NewPlayerData;
}

function bool CleanupDataProvider()
{
	if (Super.CleanupDataProvider())
	{
		PlayerData = None;
		return true;
	}
	return false;
}
