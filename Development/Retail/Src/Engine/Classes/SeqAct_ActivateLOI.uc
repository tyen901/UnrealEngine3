class SeqAct_ActivateLOI extends SequenceAction
	hidecategories(Object);

var() float FadeInSpeed;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return false;
}

defaultproperties
{
	FadeInSpeed=1.0000000
	ObjName="Activate Level of Iteraction"
	ObjCategory="LOI"
}
