class UIAction_GetActivePage extends UIAction_GetPageReference
	hidecategories(Object);

event Activated()
{
	if(TabControl != none)
	{
		PageReference = TabControl.ActivePage;
	}
	super.Activated();
}

defaultproperties
{
	ObjName="Get Active Page"
}
