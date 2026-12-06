class UIAction_AddDataField extends UIAction_DataStoreField
	native
	dependson(UIRoot);

var() bool bPersistentField;
var() UIRoot.EUIDataProviderFieldType FieldType;

defaultproperties
{
	OutputLinks(0)=(LinkDesc="Failure")
	OutputLinks(1)=(LinkDesc="Success")
	ObjName="Add Data Field"
}
