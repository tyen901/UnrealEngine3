class UIAction_SetListIndex extends UIAction_SetValue;

var(UIAction_SetListIndex) int NewIndex;
var(UIAction_SetListIndex) bool bClampInvalidValues;
var(UIAction_SetListIndex) bool bActivateListChangeEvent;

defaultproperties
{
	NewIndex=INDEX_NONE
	bClampInvalidValues=true
	bActivateListChangeEvent=true
	bAutoActivateOutputLinks=false
	OutputLinks(0)=(LinkDesc="Success")
	OutputLinks(1)=(LinkDesc="Failed")
	VariableLinks(3)=(ExpectedType=class'SeqVar_Int',LinkDesc="New Index",PropertyName=NewIndex,MinVars=0,MaxVars=255)
	ObjName="Set List Index"
}
