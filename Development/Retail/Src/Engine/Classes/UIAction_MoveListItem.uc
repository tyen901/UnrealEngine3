class UIAction_MoveListItem extends UIAction
	native;

var() int ElementIndex;
var() int MoveCount;

defaultproperties
{
	ElementIndex=INDEX_NONE
	bAutoTargetOwner=True
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Failure")
	OutputLinks(1)=(LinkDesc="Success")
	VariableLinks(3)=(ExpectedType=class'SeqVar_Int',LinkDesc="Element Index",PropertyName=ElementIndex,MinVars=1,MaxVars=255)
	VariableLinks(4)=(ExpectedType=class'SeqVar_Int',LinkDesc="Count",PropertyName=MoveCount,MinVars=1,MaxVars=255)
	ObjName="Move Element"
	ObjCategory="List"
}
