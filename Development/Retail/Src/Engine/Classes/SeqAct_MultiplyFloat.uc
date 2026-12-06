class SeqAct_MultiplyFloat extends SeqAct_SetSequenceVariable
	native
	hidecategories(Object);

var() float ValueA;
var() float ValueB;
var float FloatResult;
var int IntResult;

defaultproperties
{
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Float',LinkedVariables=(),LinkDesc="A",LinkVar="None",PropertyName="ValueA",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Float',LinkedVariables=(),LinkDesc="B",LinkVar="None",PropertyName="ValueB",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(2)=(ExpectedType=Class'Engine.SeqVar_Float',LinkedVariables=(),LinkDesc="FloatResult",LinkVar="None",PropertyName="FloatResult",bWriteable=true,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(3)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=(),LinkDesc="IntResult",LinkVar="None",PropertyName="IntResult",bWriteable=true,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Multiply Float"
	ObjCategory="Math"
}
