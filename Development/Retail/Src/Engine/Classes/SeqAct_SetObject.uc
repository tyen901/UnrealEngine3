class SeqAct_SetObject extends SeqAct_SetSequenceVariable
	native
	hidecategories(Object);

var() Object DefaultValue;
var Object Value;

defaultproperties
{
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=(),LinkDesc="Target",LinkVar="None",PropertyName="Targets",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=(),LinkDesc="Value",LinkVar="None",PropertyName="Value",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjClassVersion=2
	ObjName="Object"
}
