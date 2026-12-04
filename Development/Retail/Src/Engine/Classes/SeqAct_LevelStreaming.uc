class SeqAct_LevelStreaming extends SeqAct_LevelStreamingBase
	native(Sequence);

var() const LevelStreaming Level;
var() const name LevelName;
var transient bool bStatusIsOk;

cpptext
{
	void Activated();
	UBOOL UpdateOp(FLOAT DeltaTime);
	virtual void UpdateStatus();
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual USequenceObject* ConvertObject();
#if WITH_EDITOR
	virtual void DrawExtraInfo(FCanvas* Canvas, const FVector& BoxCenter);
#endif
}

defaultproperties
{
	ObjName="Stream Level"
	bSuppressAutoComment=false
}
