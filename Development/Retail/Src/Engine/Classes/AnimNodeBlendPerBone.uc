// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeBlendPerBone extends AnimNodeBlend
	native(Anim);

var() const bool bForceLocalSpaceBlend;
var() bool bOnlyJointsBelowParent;
var() array<name> BranchStartBoneName;
var array<float> Child2PerBoneWeight;
var array<byte> LocalToCompReqBones;

defaultproperties
{
	Children(0)=(Name="Source",Weight=1.0)
	Children(1)=(Name="Target")
}
