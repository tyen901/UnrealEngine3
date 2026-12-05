class UIEvent_OptionListValueChanged extends UIEvent_ValueChanged
	native(Sequence);

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return TargetObject == None
		|| UIOptionList(TargetObject) != None
		|| TargetObject.ContainsChildOfClass(class'UIOptionList');
}

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_String',LinkDesc="Text Value",MinVars=1,MaxVars=255)
	VariableLinks(4)=(ExpectedType=class'SeqVar_Int',LinkDesc="Current Item",MinVars=1,MaxVars=255)
	VariableLinks(5)=(ExpectedType=class'SeqVar_Int',LinkDesc="Current List Index",MinVars=1,MaxVars=255)
	ObjName="OptionList Value Changed"
}
