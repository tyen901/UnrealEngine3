class SeqAct_Switch extends SequenceAction
	native
	hidecategories(Object);

var() int LinkCount;
var() int IncrementAmount;
var() bool bLooping;
var() bool bAutoDisableLinks;
var() array<int> Indices;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return true;
}

defaultproperties
{
	LinkCount=1
	IncrementAmount=1
	Indices(0)=1
	OutputLinks(0)=(Links=none,LinkDesc="Link 1",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,ActivateDelay=0.0000000,DrawY=0,bHidden=false)
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="Index",LinkVar="None",PropertyName="Indices",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Switch"
	ObjCategory="Switch"
}
