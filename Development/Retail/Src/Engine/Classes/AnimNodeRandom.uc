// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeRandom extends AnimNodeBlendList
	native(Anim)
	hidecategories(Object);

struct native RandomAnimInfo
{
	var() float Chance;
	var() byte LoopCountMin;
	var() byte LoopCountMax;
	var() float BlendInTime;
	var() Vector2D PlayRateRange;
	var transient byte LoopCount;

	structdefaultproperties
	{
		Chance=1.0
		BlendInTime=0.25
		PlayRateRange=(X=1,Y=1)
	}
};

var() editfixedsize editinline array<RandomAnimInfo> RandomInfo;
var transient AnimNodeSequence PlayingSeqNode;
var transient int PendingChildIndex;

defaultproperties
{
	PendingChildIndex=-1
	ActiveChildIndex=-1
}
