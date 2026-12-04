class SessionSettingsProvider extends UISettingsProvider
	within UIDataStore_SessionSettings
	native(UIPrivate)
	transient
	abstract
	hidecategories(Object,UIRoot);

var const class<UISettingsClient> ProviderClientClass;
var const class<Object> ProviderClientMetaClass;
var const transient class<Object> ProviderClient;

native final function bool BindProviderClient(class<Object> DataSourceClass);
native final function bool UnbindProviderClient();
event ProviderClientBound(class<Object> DataSourceClass);
event ProviderClientUnbound(class<Object> DataSourceClass);

event bool IsValidDataSourceClass(class<Object> PotentialDataSourceClass)
{
	return true;
}

function bool CleanupDataProvider()
{
	if (ProviderClient != None)
	{
		return UnbindProviderClient();
	}
	return false;
}

defaultproperties
{
	ProviderClientClass=class'UISettingsClient'
	ProviderTag=SessionSettingsProvider
}
