class InterpTrackInstFloatMaterialParam extends InterpTrackInst
	native(Interpolation);

var float ResetFloat;

cpptext
{
	virtual void SaveActorState(UInterpTrack* Track);
	virtual void RestoreActorState(UInterpTrack* Track);
}
