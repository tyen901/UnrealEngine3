class SeqAct_ActivateRemoteEvent extends SequenceAction
	native(Sequence);

var() Actor Instigator;
var() name EventName;
var transient bool bStatusIsOk;

cpptext
{
public:
	virtual void Activated() override;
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
	OutputLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_Object',LinkDesc="Instigator",PropertyName=Instigator,MinVars=1,MaxVars=255)
	ObjClassVersion=2
	ObjName="Activate Remote Event"
	ObjCategory="Event"
}
