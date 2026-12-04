class UIEvent_TextValueChanged extends UIEvent_ValueChanged
	native(Sequence);

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return TargetObject == None
		|| UIEditBox(TargetObject) != None
		|| TargetObject.ContainsChildOfClass(class'UIEditBox');
}

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_String',LinkDesc="Value",MinVars=1,MaxVars=255)
	ObjName="Editbox Value Changed"
}
