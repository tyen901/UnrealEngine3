class SeqAct_MultiLevelStreaming extends SeqAct_LevelStreamingBase
	native(Sequence);

struct native LevelStreamingNameCombo
{
	var const LevelStreaming Level;
	var() const name LevelName;

	structdefaultproperties
	{
		Level=None
		LevelName=None
	}
};

var() array<LevelStreamingNameCombo> Levels;
var() bool bUnloadAllOtherLevels;
var transient bool bStatusIsOk;
var transient bool bUnloading;

cpptext
{
	void Activated();
	UBOOL UpdateOp(FLOAT DeltaTime);
	virtual UBOOL UpdateLevel(ULevelStreaming* LevelStreamingObject);
	virtual void UpdateStatus();
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
#if WITH_EDITOR
	virtual void DrawExtraInfo(FCanvas* Canvas, const FVector& BoxCenter);
#endif
}

defaultproperties
{
	ObjName="Stream Multiple Levels"
}
