class UIEvent_TabPageInserted extends UIEvent_TabControl
	placeable;

var int InsertedIndex;

defaultproperties
{
	VariableLinks(4)=(ExpectedType=class'SeqVar_Int',LinkDesc="Page Location",PropertyName=InsertedIndex,bWriteable=true,MinVars=1,MaxVars=255)
	ObjName="Page Added"
}
