class SeqCond_Increment extends SequenceCondition
	native(Sequence);

var() int IncrementAmount;
var() int ValueA;
var() int ValueB;

defaultproperties
{
	IncrementAmount=1
	OutputLinks(0)=(LinkDesc="A <= B")
	OutputLinks(1)=(LinkDesc="A > B")
	OutputLinks(2)=(LinkDesc="A == B")
	OutputLinks(3)=(LinkDesc="A < B")
	OutputLinks(4)=(LinkDesc="A >= B")
	VariableLinks(0)=(ExpectedType=class'SeqVar_Int',LinkDesc="A",PropertyName=ValueA,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Int',LinkDesc="B",PropertyName=ValueB,MinVars=1,MaxVars=255)
	ObjName="Int Counter"
	ObjCategory="Counter"
}
