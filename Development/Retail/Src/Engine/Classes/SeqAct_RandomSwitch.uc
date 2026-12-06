class SeqAct_RandomSwitch extends SeqAct_Switch
	native
	hidecategories(Object);

var array<int> AutoDisabledIndices;

defaultproperties
{
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Active Link",LinkVar="None",PropertyName="Indices",bWriteable=true,bHidden=false,MinVars=0,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Random"
}
