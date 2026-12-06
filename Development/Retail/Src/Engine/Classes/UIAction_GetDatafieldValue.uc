class UIAction_GetDatafieldValue extends UIAction_DataStoreField
	native
	dependson(UIRoot);

var string DataFieldStringValue;
var Surface DataFieldImageValue;
var array<int> DataFieldArrayValue;
var UIRoot.UIRangeData DataFieldRangeValue;

defaultproperties
{
	OutputLinks(1)=(LinkDesc="String Value")
	OutputLinks(2)=(LinkDesc="Image Value")
	OutputLinks(3)=(LinkDesc="Array Value")
	OutputLinks(4)=(LinkDesc="Range Value")
	VariableLinks(4)=(ExpectedType=class'SeqVar_String',LinkDesc="String Value",PropertyName=DataFieldStringValue,bWriteable=True,MinVars=1,MaxVars=255)
	VariableLinks(5)=(ExpectedType=class'SeqVar_Object',LinkDesc="Image Value",PropertyName=DataFieldImageValue,bWriteable=True,MinVars=1,MaxVars=255)
	VariableLinks(6)=(ExpectedType=class'SeqVar_UIRange',LinkDesc="Range Value",PropertyName=DataFieldRangeValue,bWriteable=True,MinVars=1,MaxVars=1)
	ObjClassVersion=5
	ObjName="Get Datastore Value"
}
