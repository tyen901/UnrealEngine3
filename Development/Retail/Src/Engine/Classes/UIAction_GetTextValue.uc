class UIAction_GetTextValue extends UIAction_GetValue;

var string StringValue;

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_String',LinkDesc="Text Value",PropertyName=StringValue,bWriteable=true,MinVars=1,MaxVars=255)
	ObjName="Get Text Value"
}
