class InterpTrackInstVectorMaterialParam extends InterpTrackInst
	native(Interpolation);

var vector ResetVector;

cpptext
{
	virtual void SaveActorState(UInterpTrack* Track);
	virtual void RestoreActorState(UInterpTrack* Track);
}
