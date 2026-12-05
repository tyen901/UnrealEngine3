class SeqAct_SetMatInstTexParam extends SequenceAction
	native(Sequence);

var() MaterialInstanceConstant MatInst;
var() Texture NewTexture;
var() name ParamName;

cpptext
{
	virtual void Activated();
}

defaultproperties
{
	ObjName="Set TextureParam"
	ObjCategory="Material Instance"
	VariableLinks.Empty
}
