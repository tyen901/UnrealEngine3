class GameInfoDataProvider extends UIDynamicDataProvider
	native(UIPrivate)
	transient
	hidecategories(Object,UIRoot);

var GameReplicationInfo GameDataSource;

event ProviderInstanceBound(Object DataSourceInstance)
{
	local GameReplicationInfo GRI;

	GRI = GameReplicationInfo(DataSourceInstance);
	if (GRI != None)
	{
		GameDataSource = GRI;
	}
}

defaultproperties
{
	DataClass=class'GameReplicationInfo'
}
