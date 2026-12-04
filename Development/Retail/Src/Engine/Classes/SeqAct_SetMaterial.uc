class SeqAct_SetMaterial extends SequenceAction
	native(Sequence);

var() MaterialInterface NewMaterial;
var() int MaterialIndex;

defaultproperties
{
	ObjName="Set Material"
	ObjCategory="Actor"
}
