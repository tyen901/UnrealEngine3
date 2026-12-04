class UIEvent_ListIndexChanged extends UIEvent_ValueChanged
	native(Sequence);

var transient int PreviousIndex;
var transient int CurrentIndex;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return TargetObject == None
		|| UIList(TargetObject) != None
		|| TargetObject.ContainsChildOfClass(class'UIList');
}

defaultproperties
{
	VariableLinks(3)=(ExpectedType=class'SeqVar_Int',LinkDesc="Old Index",PropertyName=PreviousIndex,bWriteable=true,MinVars=1,MaxVars=255)
	VariableLinks(4)=(ExpectedType=class'SeqVar_Int',LinkDesc="New Index",PropertyName=CurrentIndex,bWriteable=true,MinVars=1,MaxVars=255)
	ObjName="List Index Changed"
}
