class UIAction_RemovePage extends UIAction_TabControl
	hidecategories(Object);

var UITabPage PageToRemove;

event Activated()
{
	super(SequenceOp).Activated();
	if((TabControl != none) && PageToRemove != none)
	{
		if(TabControl.RemovePage(PageToRemove, PlayerIndex))
		{
			if(OutputLinks[0].bDisabled!)
			{
				OutputLinks[0].bHasImpulse = true;
			}
		}
		else
		{
			if(OutputLinks[1].bDisabled!)
			{
				OutputLinks[1].bHasImpulse = true;
			}
		}
	}
}

defaultproperties
{
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Player Index",LinkVar="None",PropertyName="None",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Gamepad Id",LinkVar="None",PropertyName="GamepadID",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(2)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Tab Control",LinkVar="None",PropertyName="TabControl",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(3)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Tab Page",LinkVar="None",PropertyName="PageToRemove",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Remove Page"
}
