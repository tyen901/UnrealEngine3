class SeqEvent_SequenceActivated extends SequenceEvent
	native(Sequence);

var() string InputLabel;

cpptext
{
#if WITH_EDITOR
protected:
	FString GetDisplayTitle() const;
#endif
public:
	virtual void OnCreated() override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	UBOOL CheckActivateSimple();
}

defaultproperties
{
	InputLabel="Default Input"
	MaxTriggerCount=0
	bPlayerOnly=False
	ObjName="Sequence Activated"
}
