class UIAction_SetDatafieldValue extends UIAction_DataStoreField
	native
	dependson(UIRoot);

var() string DataFieldStringValue;
var() Surface DataFieldImageValue;
var() array<int> DataFieldArrayValue;
var() UIRoot.UIRangeData DataFieldRangeValue;
var() bool bCommitValueImmediately;

defaultproperties
{
	OutputLinks(1)=(LinkDesc="Success")
	VariableLinks(4)=(ExpectedType=class'SeqVar_String',LinkDesc="String Value",PropertyName=DataFieldStringValue,MinVars=1,MaxVars=1)
	VariableLinks(5)=(ExpectedType=class'SeqVar_Object',LinkDesc="Image Value",PropertyName=DataFieldImageValue,MinVars=1,MaxVars=1)
	VariableLinks(6)=(ExpectedType=class'SeqVar_UIRange',LinkDesc="Range Value",PropertyName=DataFieldRangeValue,MinVars=1,MaxVars=1)
	ObjClassVersion=5
	ObjName="Set Datastore Value"
}
