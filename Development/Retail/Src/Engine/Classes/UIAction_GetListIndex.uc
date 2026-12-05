class UIAction_GetListIndex extends UIAction_GetValue
	native;

defaultproperties
{
	bAutoTargetOwner=True
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Valid")
	OutputLinks(1)=(LinkDesc="Invalid")
	VariableLinks(3)=(ExpectedType=class'SeqVar_Int',LinkDesc="Current Item",MinVars=1,MaxVars=255)
	VariableLinks(4)=(ExpectedType=class'SeqVar_Int',LinkDesc="Current Index",bWriteable=True,MinVars=1,MaxVars=255)
	ObjClassVersion=5
	ObjName="Selected List Item"
}
