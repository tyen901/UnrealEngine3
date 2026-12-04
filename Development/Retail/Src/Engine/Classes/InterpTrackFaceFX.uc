class InterpTrackFaceFX extends InterpTrack
	native(Interpolation);

struct native FaceFXTrackKey
{
	var float StartTime;
	var string FaceFXGroupName;
	var string FaceFXSeqName;
};

var() array<FaceFXAnimSet> FaceFXAnimSets;
var array<FaceFXTrackKey> FaceFXSeqs;
var transient FaceFXAsset CachedActorFXAsset;

defaultproperties
{
	TrackInstClass=class'Engine.InterpTrackInstFaceFX'
	TrackTitle="FaceFX"
	bOnePerGroup=true
}
