class SeqCond_CompareObject extends SequenceCondition
	native(Sequence);

defaultproperties
{
	OutputLinks(0)=(LinkDesc="A == B")
	OutputLinks(1)=(LinkDesc="A != B")
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="A",MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Object',LinkDesc="B",MinVars=1,MaxVars=255)
	ObjName="Compare Objects"
	ObjCategory="Comparison"
}
