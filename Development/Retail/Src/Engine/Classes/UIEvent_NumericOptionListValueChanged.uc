class UIEvent_NumericOptionListValueChanged extends UIEvent_ValueChanged
	native(Sequence);

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return TargetObject == None
		|| UINumericOptionList(TargetObject) != None
		|| TargetObject.ContainsChildOfClass(class'UINumericOptionList');
}

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_String',LinkDesc="Text Value",MinVars=1,MaxVars=255)
	VariableLinks(4)=(ExpectedType=class'SeqVar_Float',LinkDesc="Numeric Value",MinVars=1,MaxVars=255)
	ObjName="NumericOptionList Value Changed"
}
