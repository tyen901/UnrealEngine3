// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeSequenceBlendBase extends AnimNodeSequence
	native(Anim)
	abstract;

struct native AnimInfo
{
	var const name AnimSeqName;
	var const transient AnimSequence AnimSeq;
	var const transient int AnimLinkupIndex;
};

struct native AnimBlendInfo
{
	var() name AnimName;
	var AnimInfo AnimInfo;
	var float Weight;
};

var(Animations) editfixedsize editinline export array<AnimBlendInfo> Anims;

defaultproperties
{
	Anims(0)=(Weight=1.0)
	Anims(1)=()
}
