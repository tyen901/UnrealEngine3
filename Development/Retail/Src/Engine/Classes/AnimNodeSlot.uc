// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeSlot extends AnimNodeBlendBase
	native(Anim)
	hidecategories(Object)
	dependson(AnimNodeSequence);

var const bool bIsPlayingCustomAnim;
var const float PendingBlendOutTime;
var const int CustomChildIndex;
var const int TargetChildIndex;
var array<float> TargetWeight;
var const float BlendTimeToGo;
var const transient AnimNodeSynch SynchNode;

native final function float PlayCustomAnim(name AnimName, float Rate, optional float BlendInTime,
	optional float BlendOutTime, optional bool bLooping, optional bool bOverride);
native final function PlayCustomAnimByDuration(name AnimName, float Duration, optional float BlendInTime,
	optional float BlendOutTime, optional bool bLooping, optional bool bOverride);
native final function name GetPlayedAnimation();
native final function StopCustomAnim(float BlendOutTime);
native final function SetCustomAnim(name AnimName);
native final function SetActorAnimEndNotification(bool bNewStatus);
native final function AnimNodeSequence GetCustomAnimNodeSeq();
native final function SetRootBoneAxisOption(optional AnimNodeSequence.ERootBoneAxis AxisX,
	optional AnimNodeSequence.ERootBoneAxis AxisY, optional AnimNodeSequence.ERootBoneAxis AxisZ);
native final function AddToSynchGroup(name GroupName);

defaultproperties
{
	TargetWeight(0)=1.0
	Children(0)=(Name="Source",Weight=1.0)
	Children(1)=(Name="Channel 01")
	NodeName="SlotName"
}
