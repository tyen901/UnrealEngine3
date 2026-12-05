class SequenceFrameWrapped extends SequenceFrame
	native(Sequence);

cpptext
{
	virtual void DrawSeqObj(FCanvas* Canvas, UBOOL bSelected, UBOOL bMouseOver, INT MouseOverConnType, INT MouseOverConnIndex, FLOAT MouseOverTime) override;
}

defaultproperties
{
	bDrawBox=True
	ObjName="Sequence Comment Wrapped"
}
