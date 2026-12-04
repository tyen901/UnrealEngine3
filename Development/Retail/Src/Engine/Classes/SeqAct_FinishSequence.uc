class SeqAct_FinishSequence extends SequenceAction
	native(Sequence);

var() string OutputLabel;

cpptext
{
#if WITH_EDITOR
protected:
	FString GetDisplayTitle() const;
#endif
public:
	virtual void Activated() override;
	virtual void OnCreated() override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
}

defaultproperties
{
	OutputLabel="Default Output"
	OutputLinks.Empty
	VariableLinks.Empty
	ObjName="Finish Sequence"
	ObjCategory="Misc"
}
