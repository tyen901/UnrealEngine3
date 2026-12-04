class InterpTrackAnimControl extends InterpTrackFloatBase
	native(Interpolation);

struct native AnimControlTrackKey
{
	var float StartTime;
	var name AnimSeqName;
	var float AnimStartOffset;
	var float AnimEndOffset;
	var float AnimPlayRate;
	var bool bLooping;
	var bool bReverse;
};

var array<AnimSet> AnimSets;
var() editconst name SlotName;
var array<AnimControlTrackKey> AnimSeqs;

defaultproperties
{
	TrackInstClass=class'Engine.InterpTrackInstAnimControl'
	TrackTitle="Anim"
	bIsAnimControlTrack=true
}
