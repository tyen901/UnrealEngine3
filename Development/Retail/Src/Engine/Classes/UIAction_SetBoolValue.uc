class UIAction_SetBoolValue extends UIAction_SetValue;

var() bool bNewValue;

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_Bool',LinkDesc="New Value",PropertyName=bNewValue,MinVars=1,MaxVars=255)
	ObjName="Set Bool Value"
}
