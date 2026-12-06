class SeqAct_CastToInt extends SeqAct_SetSequenceVariable
	native
	hidecategories(Object);

var() bool bTruncate;
var float Value;
var int IntResult;

defaultproperties
{
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Float',LinkedVariables=(),LinkDesc="Int",LinkVar="None",PropertyName="Value",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=(),LinkDesc="Result",LinkVar="None",PropertyName="IntResult",bWriteable=true,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Cast To Int"
	ObjCategory="Math"
}
