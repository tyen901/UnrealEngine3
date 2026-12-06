class SeqAct_Log extends SequenceAction
	native
	hidecategories(Object);

var() bool bOutputToScreen;
var() bool bIncludeObjComment;
var() bool bIncludeTimeStamp;
var() float TargetDuration;
var() Vector TargetOffset;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return true;
}

defaultproperties
{
	bOutputToScreen=true
	bIncludeObjComment=true
	TargetDuration=-1.0000000
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_String',LinkedVariables=none,LinkDesc="String",LinkVar="None",PropertyName="None",bWriteable=false,bHidden=true,MinVars=0,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(1)=(ExpectedType=Class'Engine.SeqVar_Float',LinkedVariables=none,LinkDesc="Float",LinkVar="None",PropertyName="None",bWriteable=false,bHidden=true,MinVars=0,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(2)=(ExpectedType=Class'Engine.SeqVar_Bool',LinkedVariables=none,LinkDesc="Bool",LinkVar="None",PropertyName="None",bWriteable=false,bHidden=true,MinVars=0,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(3)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Object",LinkVar="None",PropertyName="None",bWriteable=false,bHidden=true,MinVars=0,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(4)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Int",LinkVar="None",PropertyName="None",bWriteable=false,bHidden=true,MinVars=0,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(5)=(ExpectedType=Class'Engine.SeqVar_Object',LinkedVariables=none,LinkDesc="Target",LinkVar="None",PropertyName="Targets",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	VariableLinks(6)=(ExpectedType=Class'Engine.SeqVar_Vector',LinkedVariables=none,LinkDesc="Vector",LinkVar="None",PropertyName="None",bWriteable=false,bHidden=true,MinVars=0,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjClassVersion=2
	ObjName="Log"
	ObjCategory="Misc"
}
