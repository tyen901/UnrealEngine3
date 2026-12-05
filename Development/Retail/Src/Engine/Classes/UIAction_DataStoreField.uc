class UIAction_DataStoreField extends UIAction_DataStore
	abstract
	native;

var() UIScene TargetScene;
var() string DataFieldMarkupString;

defaultproperties
{
	bCallHandler=False
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Failure")
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Target Scene",PropertyName=TargetScene,bHidden=True,MinVars=1,MaxVars=1)
	VariableLinks(3)=(ExpectedType=class'SeqVar_String',LinkDesc="Markup String",PropertyName=DataFieldMarkupString,MinVars=1,MaxVars=1)
}
