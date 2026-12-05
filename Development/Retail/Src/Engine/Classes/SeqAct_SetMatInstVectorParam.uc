class SeqAct_SetMatInstVectorParam extends SequenceAction
	native(Sequence);

var() MaterialInstanceConstant MatInst;
var() name ParamName;
var() LinearColor VectorValue;

cpptext
{
	virtual void Activated();
}

defaultproperties
{
	ObjName="Set VectorParam"
	VectorValue=(A=1.0)
	ObjCategory="Material Instance"
	VariableLinks.Empty
}
