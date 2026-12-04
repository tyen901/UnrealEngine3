class UIEvent_TabControl extends UIEvent
	native(UIPrivate)
	abstract
	placeable;

var UITabControl OwnerTabControl;

public event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	if (TargetObject == None)
	{
		return true;
	}
	if ((UITabControl(TargetObject) != None) || TargetObject.ContainsChildOfClass(class'UITabControl'))
	{
		return true;
	}
	if ((UITabButton(TargetObject) != None) || (UITabPage(TargetObject) != None))
	{
		return true;
	}
	return false;
}

defaultproperties
{
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Tab Page",bWriteable=true,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Int',LinkDesc="Player Index",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Int',LinkDesc="Gamepad Id",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255)
	VariableLinks(3)=(ExpectedType=class'SeqVar_Object',LinkDesc="Owner Tab Control",PropertyName=OwnerTabControl,bWriteable=true,bHidden=true,MinVars=1,MaxVars=255)
	ObjName="Tab Control Event"
	ObjCategory="Tab Control"
}
