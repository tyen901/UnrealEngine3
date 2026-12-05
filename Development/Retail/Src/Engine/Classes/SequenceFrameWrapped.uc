class SequenceFrameWrapped extends SequenceFrame
	native(Sequence);

cpptext
{
#if WITH_EDITOR
	virtual void DrawSeqObj(FCanvas* Canvas, UBOOL bSelected, UBOOL bMouseOver, INT MouseOverConnType, INT MouseOverConnIndex, FLOAT MouseOverTime);
#endif
}

defaultproperties
{
	bDrawBox=True
	ObjName="Sequence Comment Wrapped"
}
