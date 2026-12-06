class SeqAct_SetVector extends SeqAct_SetSequenceVariable
	hidecategories(Object);

var() Vector DefaultValue;

event Activated()
{
	local bool bIgnoreDefault;
	local SeqVar_Vector VectVar;
	local Vector Value;

	foreach LinkedVariables(Class'Engine.SeqVar_Vector', VectVar, "Value")
	{
		bIgnoreDefault = true;
		Value += VectVar.VectValue;
	}
	if(bIgnoreDefault!)
	{
		Value = DefaultValue;
	}
	foreach LinkedVariables(Class'Engine.SeqVar_Vector', VectVar, "Target")
	{
		VectVar.VectValue = Value;
	}
}

defaultproperties
{
	bCallHandler=false
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Vector',LinkedVariables=none,LinkDesc="Target",LinkVar="None",PropertyName="None",bWriteable=true,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Vector',LinkedVariables=none,LinkDesc="Value",LinkVar="None",PropertyName="None",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Vector"
}
