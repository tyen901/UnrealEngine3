class UIAction_SetLabelText extends UIAction_SetValue;

var() string NewText;

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_String',LinkDesc="New Value",PropertyName=NewText,MinVars=1,MaxVars=255)
	ObjName="Set Text Value"
}
