class SeqCond_CompareBool extends SequenceCondition
	native(Sequence);

defaultproperties
{
	OutputLinks(0)=(LinkDesc="True")
	OutputLinks(1)=(LinkDesc="False")
	VariableLinks(0)=(ExpectedType=class'SeqVar_Bool',LinkDesc="Bool",MinVars=1,MaxVars=255)
	ObjName="Compare Bool"
	ObjCategory="Comparison"
}
