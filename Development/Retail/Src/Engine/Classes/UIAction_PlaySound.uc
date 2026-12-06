class UIAction_PlaySound extends SeqAct_PlaySound
	hidecategories(Object);

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return true;
}

defaultproperties
{
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Player',LinkedVariables=none,LinkDesc="Target",LinkVar="None",PropertyName="Targets",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Play Sound UI"
}
