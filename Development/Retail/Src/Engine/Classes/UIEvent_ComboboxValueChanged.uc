class UIEvent_ComboboxValueChanged extends UIEvent_ValueChanged
	native(Sequence);

public event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return ((TargetObject == None) || (UIComboBox(TargetObject) != None)) || TargetObject.ContainsChildOfClass(class'UIComboBox');
}

defaultproperties
{
	OutputLinks(0)=(LinkDesc="Text Changed")
	OutputLinks(1)=(LinkDesc="Item Selected")
	VariableLinks(3)=(ExpectedType=class'SeqVar_String',LinkDesc="Text Value",MinVars=1,MaxVars=255)
	VariableLinks(4)=(ExpectedType=class'SeqVar_Int',LinkDesc="Current Item",MinVars=1,MaxVars=255)
	VariableLinks(5)=(ExpectedType=class'SeqVar_Int',LinkDesc="Current List Index",MinVars=1,MaxVars=255)
	ObjName="Combobox Value Changed"
}
