// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeSequence extends AnimNode
	native(Anim)
	hidecategories(Object);

enum ERootBoneAxis
{
	RBA_Default,
	RBA_Discard,
	RBA_Translate,
};

enum ERootRotationOption
{
	RRO_Default,
	RRO_Discard,
	RRO_Extract,
};

var() const name AnimSeqName;
var() float Rate;
var() bool bPlaying;
var() bool bLooping;
var() bool bCauseActorAnimEnd;
var() bool bCauseActorAnimPlay;
var bool bUseLegRotationHack2;
var() bool bZeroRootRotation;
var() bool bZeroRootTranslation;
var() bool bDisableWarningWhenAnimNotFound;
var() bool bNoNotifies;
var() bool bForceRefposeWhenNotPlaying;
var() bool bIgnoreRootOffset;
var bool bIsIssuingNotifies;
var(Group) bool bForceAlwaysSlave;
var(Group) bool bForceAlwaysMaster;
var(Group) const bool bSynchronize;
var(Display) bool bShowTimeLineSlider;
var Matrix AdjustForLegRotationSpaceHack;
var() const float CurrentTime;
var const transient float PreviousTime;
var const transient AnimSequence AnimSeq;
var const transient int AnimLinkupIndex;
var() float NotifyWeightThreshold;
var(Group) const name SynchGroupName;
var(Group) float SynchPosOffset;
var Texture2D DebugTrack;
var Texture2D DebugCarat;
var() ERootBoneAxis RootBoneOption[3];
var() ERootRotationOption RootRotationOption[3];

native function SetAnim(name Sequence);
native function PlayAnim(optional bool bLoop, optional float InRate, optional float StartTime);
native function StopAnim();
native function SetPosition(float NewTime, bool bFireNotifies);
native function float GetNormalizedPosition();
native function float FindNormalizedPositionFromGroupRelativePosition(float GroupRelativePosition);
native function float GetGlobalPlayRate();
native function float GetAnimPlaybackLength();
native function float GetTimeLeft();

defaultproperties
{
	Rate=1.0
	bSynchronize=true
	DebugTrack=Texture2D'EngineResources.AnimPlayerTrack'
	DebugCarat=Texture2D'EngineResources.AnimPlayerCarat'
}
