class SeqAct_WaitForLevelsVisible extends SeqAct_Latent
	native(Sequence);

var() array<name> LevelNames;
var() bool bShouldBlockOnLoad;

cpptext
{
	UBOOL CheckLevelsVisible();
	UBOOL UpdateOp(FLOAT DeltaTime);
}

defaultproperties
{
	bShouldBlockOnLoad=true
	ObjName="Wait for Levels to be visible"
	ObjCategory="Level"
	VariableLinks.Empty
	OutputLinks.Empty
	InputLinks(0)=(LinkDesc="Wait")
	OutputLinks(0)=(LinkDesc="Finished")
}
