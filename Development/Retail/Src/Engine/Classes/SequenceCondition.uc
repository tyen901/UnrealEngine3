class SequenceCondition extends SequenceOp
	native(Sequence)
	abstract;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return true;
}

defaultproperties
{
	bAutoActivateOutputLinks=False
	ObjName="Undefined Condition"
	ObjColor=(B=255,G=0,R=0,A=255)
}
