// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimTree extends AnimNodeBlendBase
	native(Anim)
	hidecategories(Object);

struct native AnimGroup
{
	var const transient array<AnimNodeSequence> SeqNodes;
	var const transient AnimNodeSequence SynchMaster;
	var const transient AnimNodeSequence NotifyMaster;
	var() const name GroupName;
	var() const float RateScale;

	structdefaultproperties
	{
		RateScale=1.0
	}
};

struct native SkelControlListHead
{
	var name BoneName;
	var editinline export SkelControlBase ControlHead;
	var int DrawY;
};

var() array<AnimGroup> AnimGroups;
var() array<name> PrioritizedSkelBranches;
var array<byte> PriorityList;
var editinline export array<MorphNodeBase> RootMorphNodes;
var editinline export array<SkelControlListHead> SkelControlLists;
var int MorphConnDrawY;
var transient bool bBeingEdited;
var() float PreviewPlayRate;
var() editoronly SkeletalMesh PreviewSkelMesh;
var() editoronly array<SkeletalMesh> SocketSkelMesh;
var() editoronly array<StaticMesh> SocketStaticMesh;
var() array<name> SocketName;
var() editoronly array<AnimSet> PreviewAnimSets;
var() editoronly array<MorphTargetSet> PreviewMorphSets;
var vector PreviewCamPos;
var rotator PreviewCamRot;
var vector PreviewFloorPos;
var int PreviewFloorYaw;

native final function SkelControlBase FindSkelControl(name InControlName);
native final function MorphNodeBase FindMorphNode(name InNodeName);
native final function bool SetAnimGroupForNode(AnimNodeSequence SeqNode, name GroupName, optional bool bCreateIfNotFound);
native final function AnimNodeSequence GetGroupSynchMaster(name GroupName);
native final function AnimNodeSequence GetGroupNotifyMaster(name GroupName);
native final function ForceGroupRelativePosition(name GroupName, float RelativePosition);
native final function float GetGroupRelativePosition(name GroupName);
native final function SetGroupRateScale(name GroupName, float NewRateScale);
native final function int GetGroupIndex(name GroupName);

defaultproperties
{
	PreviewPlayRate=1.0
	Children(0)=(Name="Child",Weight=1.0)
	bFixNumChildren=true
}
