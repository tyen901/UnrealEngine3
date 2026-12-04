class InterpTrack extends Object
	native
	noexport
	collapsecategories
	hidecategories(Object)
	inherits(FInterpEdInputInterface)
	abstract;

var private native noexport pointer CurveEdVTable;
var class<InterpTrackInst> TrackInstClass;
var string TrackTitle;
var bool bOnePerGroup;
var bool bDirGroupOnly;
var bool bDisableTrack;
var bool bIsAnimControlTrack;

defaultproperties
{
	TrackInstClass=class'Engine.InterpTrackInst'
	TrackTitle="Track"
}
