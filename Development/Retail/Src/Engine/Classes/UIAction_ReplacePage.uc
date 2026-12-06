class UIAction_ReplacePage extends UIAction_TabControl
	hidecategories(Object);

var() Class<UITabPage> TabPageClass;
var UITabPage PageToRemove;
var() bool bFocusPage;
var UITabPage PageToInsert;
var UITabPage PagePrefab;

event Activated()
{
	local bool bSuccess;
	local UITabPage NewPage;
	local SeqVar_Object ObjVar;

	super(SequenceOp).Activated();
	if(((TabControl != none) && PageToRemove != none) && (TabPageClass != none) || PageToInsert != none)
	{
		NewPage = PageToInsert;
		if(NewPage == none)
		{
			if(PagePrefab != none)
			{
				TabPageClass = PagePrefab.Class;
			}
			NewPage = TabControl.CreateTabPage(TabPageClass, PagePrefab);
		}
		if(NewPage != none)
		{
			bSuccess = TabControl.ReplacePage(PageToRemove, NewPage, PlayerIndex, bFocusPage);
			foreach LinkedVariables(Class'Engine.SeqVar_Object', ObjVar, "New Page")
			{
				ObjVar.SetObjectValue(NewPage);
			}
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
	TabPageClass=Class'Engine.UITabPage'
	bFocusPage=true
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Player Index",LinkVar="None",PropertyName="None",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Gamepad Id",LinkVar="None",PropertyName="GamepadID",bWriteable=true,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(2)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Tab Control",LinkVar="None",PropertyName="TabControl",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(3)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Page To Remove",LinkVar="None",PropertyName="PageToRemove",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(4)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Page To Insert",LinkVar="None",PropertyName="PageToInsert",bWriteable=false,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(5)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Page Prefab",LinkVar="None",PropertyName="PagePrefab",bWriteable=false,bHidden=true,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(6)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="New Page",LinkVar="None",PropertyName="None",bWriteable=true,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Replace Page"
}
