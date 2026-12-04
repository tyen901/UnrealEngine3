// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeBlendMultiBone extends AnimNodeBlendBase
	native(Anim)
	hidecategories(Object);

struct native ChildBoneBlendInfo
{
	var array<float> TargetPerBoneWeight;
	var() name InitTargetStartBone;
	var() float InitPerBoneIncrease;
	var const name OldStartBone;
	var const float OldBoneIncrease;
	var transient array<byte> TargetRequiredBones;

	structdefaultproperties
	{
		InitPerBoneIncrease=1.0
	}
};

var() array<ChildBoneBlendInfo> BlendTargetList;
var transient array<byte> SourceRequiredBones;

native final function SetTargetStartBone(int TargetIdx, name StartBoneName, optional float PerBoneIncrease);

defaultproperties
{
	Children(0)=(Name="Source",Weight=1.0)
	Children(1)=(Name="Target")
}
