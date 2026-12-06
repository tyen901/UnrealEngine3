class UIAction_ActivatePage extends UIAction_TabControl
	hidecategories(Object);

var UITabPage PageToActivate;
var() bool bActivate;

event Activated()
{
	super(SequenceOp).Activated();
	if((TabControl != none) && PageToActivate != none)
	{
		if(TabControl.ActivatePage(PageToActivate, PlayerIndex, bActivate))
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
	bActivate=true
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Player Index",LinkVar="None",PropertyName="None",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Gamepad Id",LinkVar="None",PropertyName="GamepadID",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(2)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Tab Control",LinkVar="None",PropertyName="TabControl",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(3)=(ExpectedType=Class'Engine.SeqVar_Bool',LinkedVariables=none,LinkDesc="Activate?",LinkVar="None",PropertyName="bActivate",bWriteable=false,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(4)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Tab Page",LinkVar="None",PropertyName="PageToActivate",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Activate/Deactivate Page"
}
