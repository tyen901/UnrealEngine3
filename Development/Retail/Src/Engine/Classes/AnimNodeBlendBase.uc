// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeBlendBase extends AnimNode
	native(Anim)
	abstract
	hidecategories(Object);

struct native AnimBlendChild
{
	var() name Name;
	var editinline export AnimNode Anim;
	var float Weight;
	var const float TotalWeight;
	var const transient int bHasRootMotion;
	var const transient BoneAtom RootMotion;
	var bool bMirrorSkeleton;
	var int DrawY;
};

var editfixedsize editinline export array<AnimBlendChild> Children;
var bool bFixNumChildren;

native function PlayAnim(optional bool bLoop, optional float Rate, optional float StartTime);
native function StopAnim();
