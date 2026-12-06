class InterpTrackMove extends InterpTrack
	native
	collapsecategories
	hidecategories(Object);

enum EInterpTrackMoveFrame
{
	IMF_World,
	IMF_RelativeToInitial
};

enum EInterpTrackMoveRotMode
{
	IMR_Keyframed,
	IMR_LookAtGroup
};

struct native InterpLookupPoint
{
	var name GroupName;
	var float Time;

	structdefaultproperties
	{
		GroupName="None"
		Time=0.0000000
	}
};

struct native InterpLookupTrack
{
	var array<InterpLookupPoint> Points;

	structdefaultproperties
	{
		Points=none
	}
};

var InterpCurveVector PosTrack;
var InterpCurveVector EulerTrack;
var InterpLookupTrack LookupTrack;
var() name LookAtGroupName;
var() float LinCurveTension;
var() float AngCurveTension;
var() bool bUseQuatInterpolation;
var() bool bShowArrowAtKeys;
var() bool bDisableMovement;
var() bool bShowTranslationOnCurveEd;
var() bool bShowRotationOnCurveEd;
var() bool bHide3DTrack;
var() editconst InterpTrackMove.EInterpTrackMoveFrame MoveFrame;
var() InterpTrackMove.EInterpTrackMoveRotMode RotMode;

defaultproperties
{
	bShowTranslationOnCurveEd=true
	TrackInstClass=Class'Engine.InterpTrackInstMove'
	TrackTitle="Movement"
	bOnePerGroup=true
}
