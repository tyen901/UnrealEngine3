class InterpTrackVectorMaterialParam extends InterpTrackVectorBase
	native(Interpolation);

var() name ParamName;

cpptext
{
	virtual INT AddKeyframe(FLOAT Time, UInterpTrackInst* TrInst, EInterpCurveMode InitInterpMode);
	virtual void PreviewUpdateTrack(FLOAT NewPosition, UInterpTrackInst* TrInst);
	virtual void UpdateTrack(FLOAT NewPosition, UInterpTrackInst* TrInst, UBOOL bJump);
}

defaultproperties
{
	TrackInstClass=class'Engine.InterpTrackInstVectorMaterialParam'
	TrackTitle="Vector Material Param"
}
