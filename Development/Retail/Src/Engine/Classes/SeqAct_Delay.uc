class SeqAct_Delay extends SeqAct_Latent
	native(Sequence);

var const bool bDelayActive;
var const float DefaultDuration;
var() float Duration;
var const float LastUpdateTime;
var const float RemainingTime;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return true;
}

defaultproperties
{
	DefaultDuration=1
	Duration=1
	InputLinks(0)=(LinkDesc="Start")
	InputLinks(1)=(LinkDesc="Stop")
	InputLinks(2)=(LinkDesc="Pause")
	VariableLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_Float',LinkDesc="Duration",PropertyName=Duration,MinVars=1,MaxVars=255)
	ObjName="Delay"
	ObjCategory="Misc"
}
