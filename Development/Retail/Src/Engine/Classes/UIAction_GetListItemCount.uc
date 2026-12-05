class UIAction_GetListItemCount extends UIAction
	native;

var int ItemCount;

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_Int',LinkDesc="Item Count",PropertyName=ItemCount,bWriteable=True,MinVars=1,MaxVars=255)
	ObjName="Get List Item Count"
}
