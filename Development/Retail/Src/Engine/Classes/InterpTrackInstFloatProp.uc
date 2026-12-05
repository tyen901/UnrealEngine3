class InterpTrackInstFloatProp extends InterpTrackInstProperty
	native(Interpolation);

var pointer FloatProp;
var float ResetFloat;

cpptext
{
	virtual void SaveActorState(UInterpTrack* Track);
	virtual void RestoreActorState(UInterpTrack* Track);
	virtual void InitTrackInst(UInterpTrack* Track);
}
