class UIAction_EnablePage extends UIAction_TabControl
	hidecategories(Object);

var UITabPage PageToEnable;
var() bool bEnable;

event Activated()
{
	super(SequenceOp).Activated();
	if((TabControl != none) && PageToEnable != none)
	{
		if(TabControl.EnableTabPage(PageToEnable, PlayerIndex, bEnable))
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
	bEnable=true
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Player Index",LinkVar="None",PropertyName="None",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Gamepad Id",LinkVar="None",PropertyName="GamepadID",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(2)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Tab Control",LinkVar="None",PropertyName="TabControl",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(3)=(ExpectedType=Class'Engine.SeqVar_Bool',LinkedVariables=none,LinkDesc="Enable?",LinkVar="None",PropertyName="bEnable",bWriteable=false,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(4)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Tab Page",LinkVar="None",PropertyName="PageToEnable",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Enable/Disable Page"
}
