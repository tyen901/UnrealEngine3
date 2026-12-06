// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodePlayCustomAnim extends AnimNodeBlend
	native(Anim)
	dependson(AnimNodeSequence);

var bool bIsPlayingCustomAnim;
var float CustomPendingBlendOutTime;

native final function float PlayCustomAnim(name AnimName, float Rate, optional float BlendInTime,
	optional float BlendOutTime, optional bool bLooping, optional bool bOverride);
native final function PlayCustomAnimByDuration(name AnimName, float Duration, optional float BlendInTime,
	optional float BlendOutTime, optional bool bLooping, optional bool bOverride);
native final function StopCustomAnim(float BlendOutTime);

final function SetCustomAnim(name AnimName)
{
	local AnimNodeSequence SeqNode;

	SeqNode = AnimNodeSequence(Children[1].Anim);
	if (SeqNode != None)
	{
		SeqNode.SetAnim(AnimName);
	}
}

final function SetActorAnimEndNotification(bool bNewStatus)
{
	local AnimNodeSequence SeqNode;

	SeqNode = AnimNodeSequence(Children[1].Anim);
	if (SeqNode != None)
	{
		SeqNode.bCauseActorAnimEnd = bNewStatus;
	}
}

final function AnimNodeSequence GetCustomAnimNodeSeq()
{
	return AnimNodeSequence(Children[1].Anim);
}

final function SetRootBoneAxisOption(optional AnimNodeSequence.ERootBoneAxis AxisX=RBA_Default,
	optional AnimNodeSequence.ERootBoneAxis AxisY=RBA_Default, optional AnimNodeSequence.ERootBoneAxis AxisZ=RBA_Default)
{
	local AnimNodeSequence AnimSeq;

	AnimSeq = GetCustomAnimNodeSeq();
	if (AnimSeq != None)
	{
		AnimSeq.RootBoneOption[0] = AxisX;
		AnimSeq.RootBoneOption[1] = AxisY;
		AnimSeq.RootBoneOption[2] = AxisZ;
	}
}

defaultproperties
{
	Children(0)=(Name="Normal",Weight=1.0)
	Children(1)=(Name="Custom")
	NodeName="CustomAnim"
}
