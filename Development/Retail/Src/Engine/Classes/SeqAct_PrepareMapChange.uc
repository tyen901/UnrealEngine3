class SeqAct_PrepareMapChange extends SeqAct_Latent
	native(Sequence);

var() name MainLevelName;
var() array<name> InitiallyLoadedSecondaryLevelNames;
var() bool bIsHighPriority;
var transient bool bStatusIsOk;

cpptext
{
	void Activated();
	void DeActivated();
	UBOOL UpdateOp(FLOAT DeltaTime);
	virtual void UpdateStatus();
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
#if WITH_EDITOR
	virtual void DrawExtraInfo(FCanvas* Canvas, const FVector& BoxCenter);
#endif
}

defaultproperties
{
	ObjName="Prepare Map Change"
	ObjCategory="Level"
	VariableLinks.Empty
	OutputLinks.Empty
	InputLinks(0)=(LinkDesc="PrepareLoad")
	OutputLinks(0)=(LinkDesc="Finished")
}
