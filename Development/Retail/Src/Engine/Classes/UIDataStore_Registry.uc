class UIDataStore_Registry extends UIDataStore
	native(UIPrivate)
	transient;

var UIDynamicFieldProvider RegistryDataProvider;

final function UIDynamicFieldProvider GetDataProvider()
{
	return RegistryDataProvider;
}

defaultproperties
{
	Tag=Registry
	WriteAccessType=ACCESS_WriteAll
}
