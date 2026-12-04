class UIEvent_SliderValueChanged extends UIEvent_ValueChanged
	native(Sequence);

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return TargetObject == None
		|| UISlider(TargetObject) != None
		|| TargetObject.ContainsChildOfClass(class'UISlider');
}

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_Float',LinkDesc="Value",MinVars=1,MaxVars=255)
	ObjName="Slider Value Changed"
}
