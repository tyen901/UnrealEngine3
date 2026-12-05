class SequenceFrameWrapped extends SequenceFrame
	native(Sequence);

cpptext
{
#if WITH_EDITOR || UE3_RETAIL_TD
	virtual void DrawSeqObj(FCanvas* Canvas, UBOOL bSelected, UBOOL bMouseOver, INT MouseOverConnType, INT MouseOverConnIndex, FLOAT MouseOverTime) override;
#endif
}

defaultproperties
{
	bDrawBox=True
	ObjName="Sequence Comment Wrapped"
}
