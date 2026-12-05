class UIAction_GetLastFocused extends UIAction
	native;

var() UIScreenObject Parent;
var() UIScreenObject LastFocused;

defaultproperties
{
	OutputLinks(0)=(LinkDesc="Success")
	OutputLinks(1)=(LinkDesc="Failed")
	VariableLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Parent",PropertyName=Parent,MinVars=1,MaxVars=1)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Object',LinkDesc="Last Focused",PropertyName=LastFocused,bWriteable=True,MinVars=1,MaxVars=255)
	ObjName="Get Last Focused"
}
