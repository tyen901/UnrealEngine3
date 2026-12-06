class SeqAct_DeactivateLOI extends SequenceAction
	hidecategories(Object);

var() float FadeOutSpeed;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return false;
}

defaultproperties
{
	FadeOutSpeed=4.0000000
	ObjName="Deactivate Level of Iteraction"
	ObjCategory="LOI"
}
