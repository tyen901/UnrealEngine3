class UIEvent_SubmitTextData extends UIEvent_SubmitData
	native(Sequence);

var() string Value;
var() bool bClearValue;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return TargetObject == None
		|| UIEditBox(TargetObject) != None
		|| TargetObject.ContainsChildOfClass(class'UIEditBox');
}

defaultproperties
{
	bClearValue=true
	VariableLinks(3)=(ExpectedType=class'SeqVar_String',LinkDesc="Value",PropertyName=Value,MinVars=1,MaxVars=255)
	ObjName="Submit Text"
}
