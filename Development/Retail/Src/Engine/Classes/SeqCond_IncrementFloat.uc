class SeqCond_IncrementFloat extends SequenceCondition
	native(Sequence);

var() float IncrementAmount;
var() float ValueA;
var() float ValueB;

defaultproperties
{
	IncrementAmount=1
	OutputLinks(0)=(LinkDesc="A <= B")
	OutputLinks(1)=(LinkDesc="A > B")
	OutputLinks(2)=(LinkDesc="A == B")
	OutputLinks(3)=(LinkDesc="A < B")
	OutputLinks(4)=(LinkDesc="A >= B")
	VariableLinks(0)=(ExpectedType=class'SeqVar_Float',LinkDesc="A",PropertyName=ValueA,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Float',LinkDesc="B",PropertyName=ValueB,MinVars=1,MaxVars=255)
	ObjName="Float Counter"
	ObjCategory="Counter"
}
