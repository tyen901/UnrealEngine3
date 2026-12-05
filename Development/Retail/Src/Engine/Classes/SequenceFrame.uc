class SequenceFrame extends SequenceObject
	native(Sequence);

var() int SizeX;
var() int SizeY;
var() int BorderWidth;
var() bool bDrawBox;
var() bool bFilled;
var() bool bTileFill;
var() color BorderColor;
var() color FillColor;
var() Texture2D FillTexture;
var() Material FillMaterial;

cpptext
{
#if WITH_EDITOR || UE3_RETAIL_TD
	void DrawFrameBox(FCanvas* Canvas, UBOOL bSelected);
	virtual void DrawSeqObj(FCanvas* Canvas, UBOOL bSelected, UBOOL bMouseOver, INT MouseOverConnType, INT MouseOverConnIndex, FLOAT MouseOverTime) override;
#endif
}

defaultproperties
{
	SizeX=128
	SizeY=64
	BorderWidth=1
	bFilled=True
	BorderColor=(R=0,G=0,B=0,A=255)
	FillColor=(R=255,G=255,B=255,A=16)
	ObjName="Sequence Comment"
	ObjComment="Comment"
	bDrawFirst=True
}
