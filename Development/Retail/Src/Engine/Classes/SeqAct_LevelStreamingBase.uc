class SeqAct_LevelStreamingBase extends SeqAct_Latent
	abstract
	native(Sequence);

var() bool bMakeVisibleAfterLoad;
var() bool bShouldBlockOnLoad;

cpptext
{
	void ActivateLevel(ULevelStreaming* LevelStreamingObject);
	UBOOL UpdateLevel(ULevelStreaming* LevelStreamingObject);
}

defaultproperties
{
	bMakeVisibleAfterLoad=true
	ObjCategory="Level"
	VariableLinks.Empty
	OutputLinks.Empty
	InputLinks(0)=(LinkDesc="Load")
	InputLinks(1)=(LinkDesc="Unload")
	OutputLinks(0)=(LinkDesc="Finished")
}
