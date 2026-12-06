class UIAction_GetCellValue extends UIAction_DataStore
	native
	dependson(UIRoot);

var() int CollectionIndex;
var() name CellFieldName;
var string CellFieldMarkup;
var string CellFieldStringValue;
var Surface CellFieldImageValue;
var UIRoot.UIRangeData CellFieldRangeValue;

defaultproperties
{
	CollectionIndex=INDEX_NONE
	bCallHandler=False
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Success")
	OutputLinks(1)=(LinkDesc="Failure")
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Target",PropertyName=Targets,MinVars=1,MaxVars=1)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Int',LinkDesc="Player Index",bWriteable=True,bHidden=True,MinVars=1,MaxVars=255)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Int',LinkDesc="Gamepad Id",PropertyName=GamepadID,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255)
	VariableLinks(3)=(ExpectedType=class'SeqVar_Int',LinkDesc="Index",PropertyName=CollectionIndex,MinVars=1,MaxVars=1)
	VariableLinks(4)=(ExpectedType=class'SeqVar_String',LinkDesc="Markup",PropertyName=CellFieldMarkup,bWriteable=True,MinVars=1,MaxVars=255)
	VariableLinks(5)=(ExpectedType=class'SeqVar_String',LinkDesc="String Value",PropertyName=CellFieldStringValue,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255)
	VariableLinks(6)=(ExpectedType=class'SeqVar_Object',LinkDesc="Image Value",PropertyName=CellFieldImageValue,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255)
	VariableLinks(7)=(ExpectedType=class'SeqVar_UIRange',LinkDesc="Range Value",PropertyName=CellFieldRangeValue,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255)
	ObjClassVersion=5
	ObjName="Get Cell Value"
}
