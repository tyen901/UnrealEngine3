// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeCrossfader extends AnimNodeBlend
	native(Anim)
	hidecategories(Object);

var() name DefaultAnimSeqName;
var const bool bDontBlendOutOneShot;
var const float PendingBlendOutTimeOneShot;

native final function PlayOneShotAnim(name AnimSeqName, optional float BlendInTime,
	optional float BlendOutTime, optional bool bDontBlendOut, optional float Rate);
native final function BlendToLoopingAnim(name AnimSeqName, optional float BlendInTime, optional float Rate);
native final function name GetAnimName();
native final function AnimNodeSequence GetActiveChild();
