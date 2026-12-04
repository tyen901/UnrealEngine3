// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimationCompressionAlgorithm_RemoveTrivialKeys extends AnimationCompressionAlgorithm
	native(Anim);

var() float MaxPosDiff;
var() float MaxAngleDiff;

defaultproperties
{
	MaxPosDiff=0.0001
	MaxAngleDiff=0.0003
	Description="Remove Trivial Keys"
}
