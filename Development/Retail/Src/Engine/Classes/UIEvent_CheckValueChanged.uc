class UIEvent_CheckValueChanged extends UIEvent_ValueChanged
	native(Sequence);

public event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return ((TargetObject == None) || (UICheckbox(TargetObject) != None)) || TargetObject.ContainsChildOfClass(class'UICheckbox');
}

defaultproperties
{
	OutputLinks(0)=(LinkDesc="False")
	OutputLinks(1)=(LinkDesc="True")
	VariableLinks(3)=(ExpectedType=class'SeqVar_Bool',LinkDesc="Value",bWriteable=true,MinVars=1,MaxVars=255)
	ObjName="Checkbox Value Changed"
}
