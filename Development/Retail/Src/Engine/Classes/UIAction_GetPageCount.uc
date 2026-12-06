class UIAction_GetPageCount extends UIAction_TabControl
	hidecategories(Object);

event Activated()
{
	local int PageCount;
	local SeqVar_Int IntVar;
	local bool bSuccess;

	super(SequenceOp).Activated();
	if(TabControl != none)
	{
		PageCount = TabControl.GetPageCount();
		foreach LinkedVariables(Class'Engine.SeqVar_Int', IntVar, "Count")
		{
			IntVar.IntValue = PageCount;
			bSuccess = true;
		}
	}
	if(bSuccess)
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

defaultproperties
{
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Player Index",LinkVar="None",PropertyName="None",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Gamepad Id",LinkVar="None",PropertyName="GamepadID",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(2)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Tab Control",LinkVar="None",PropertyName="TabControl",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(3)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Count",LinkVar="None",PropertyName="None",bWriteable=true,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Get Page Count"
}
