class SeqAct_SetClothFrozen extends SequenceAction
	native(Sequence);

var() bool ParamValue;

cpptext
{
	virtual void Activated();
}

defaultproperties
{
	ObjName="Set Cloth Frozen"
	ObjCategory="Physics"
}
