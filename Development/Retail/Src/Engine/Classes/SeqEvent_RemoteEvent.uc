class SeqEvent_RemoteEvent extends SequenceEvent
	native(Sequence);

var() name EventName;
var transient bool bStatusIsOk;

cpptext
{
public:
	virtual void UpdateStatus();
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

#if WITH_EDITOR
	virtual void DrawExtraInfo(FCanvas* Canvas, const FVector& BoxCenter);
protected:
	FString GetDisplayTitle() const;
#endif
}

defaultproperties
{
	EventName=DefaultEvent
	bPlayerOnly=False
	ObjName="Remote Event"
}
