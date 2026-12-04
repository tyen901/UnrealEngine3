class UIEvent_SubmitListData extends UIEvent_SubmitData
	native(UIPrivate)
	placeable;

var(UIEvent_SubmitListData) transient editconst int SelectedItem;

public event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	if (TargetObject != None && (UIList(TargetObject) != None
		|| TargetObject.ContainsChildOfClass(class'UIList', true)))
	{
		return true;
	}
	return false;
}

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_Int',LinkDesc="Selected Item",PropertyName=SelectedItem,bWriteable=true,MinVars=1,MaxVars=255)
	ObjName="Submit List Selection"
}
