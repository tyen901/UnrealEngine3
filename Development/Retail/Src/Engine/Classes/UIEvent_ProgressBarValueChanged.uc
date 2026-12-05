class UIEvent_ProgressBarValueChanged extends UIEvent_ValueChanged
	native(Sequence);

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return TargetObject == None
		|| UIProgressBar(TargetObject) != None
		|| TargetObject.ContainsChildOfClass(class'UIProgressBar');
}

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_Float',LinkDesc="Value",MinVars=1,MaxVars=255)
	ObjName="ProgressBar Value Changed"
}
