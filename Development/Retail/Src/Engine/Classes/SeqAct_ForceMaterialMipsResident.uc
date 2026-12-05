class SeqAct_ForceMaterialMipsResident extends SeqAct_Latent
	native(Sequence);

var() float ForceDuration;
var() array<MaterialInterface> ForceMaterials;
var float RemainingTime;
var array<Texture2D> ModifiedTextures;

cpptext
{
	virtual void Activated();
	virtual UBOOL UpdateOp(FLOAT DeltaTime);
}

defaultproperties
{
	ForceDuration=1.0
	InputLinks(0)=(LinkDesc="Start")
	VariableLinks.Empty
	ObjName="Force Material Mips Resident"
	ObjCategory="Misc"
}
