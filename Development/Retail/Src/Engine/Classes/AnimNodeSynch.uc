// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeSynch extends AnimNodeBlendBase
	native(Anim);

struct native SynchGroup
{
	var array<AnimNodeSequence> SeqNodes;
	var transient AnimNodeSequence MasterNode;
	var() name GroupName;
	var() bool bFireSlaveNotifies;
	var() float RateScale;
	var() bool bUseSharedMasterControlNode;
	var float SharedMasterRelativePosition;
	var float SharedMasterMoveDelta;

	structdefaultproperties
	{
		RateScale=1.0
	}
};

var() array<SynchGroup> Groups;

native final function AddNodeToGroup(AnimNodeSequence SeqNode, name GroupName);
native final function RemoveNodeFromGroup(AnimNodeSequence SeqNode, name GroupName);
native final function AnimNodeSequence GetMasterNodeOfGroup(name GroupName);
native final function ForceRelativePosition(name GroupName, float RelativePosition);
native final function float GetRelativePosition(name GroupName);
native final function SetGroupRateScale(name GroupName, float NewRateScale);

defaultproperties
{
	Children(0)=(Name="Input",Weight=1.0)
	bFixNumChildren=true
}
