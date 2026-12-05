class UIAction_Scene extends UIAction
	native
	abstract;

var() UIScene Scene;

event bool IsValidLevelSequenceObject()
{
	return true;
}

defaultproperties
{
	bCallHandler=False
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Success")
	OutputLinks(1)=(LinkDesc="Failed")
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Scene",PropertyName=Scene,MinVars=1,MaxVars=255)
}
