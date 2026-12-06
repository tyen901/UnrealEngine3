class SeqAct_ToggleInput extends SeqAct_Toggle
	hidecategories(Object);

var() bool bToggleMovement;
var() bool bToggleTurning;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return false;
}

defaultproperties
{
	bToggleMovement=true
	bToggleTurning=true
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Target",LinkVar="None",PropertyName="Targets",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Toggle Input"
}
