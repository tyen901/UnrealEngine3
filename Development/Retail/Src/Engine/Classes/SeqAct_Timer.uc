class SeqAct_Timer extends SequenceAction
	native(Sequence);

var transient float ActivationTime;
var() float Time;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return true;
}

defaultproperties
{
	bLatentExecution=True
	InputLinks(0)=(LinkDesc="Start")
	InputLinks(1)=(LinkDesc="Stop")
	VariableLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_Float',LinkDesc="Time",PropertyName=Time,MinVars=1,MaxVars=255)
	ObjName="Timer"
	ObjCategory="Misc"
}
