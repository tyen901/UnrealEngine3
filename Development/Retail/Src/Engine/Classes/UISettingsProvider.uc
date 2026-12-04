class UISettingsProvider extends UIPropertyDataProvider
	native(UIPrivate)
	transient
	abstract
	hidecategories(Object,UIRoot);

var const name ProviderTag;

function LoadPropertyValue(name PropertyName, UIObject Widget);
function SavePropertyValue(name PropertyName, UIObject Widget);
function bool OnModifiedProperty(name PropertyName, UIObject Widget);

function bool CleanupDataProvider()
{
	return true;
}

defaultproperties
{
	ProviderTag=SettingsProvider
}
