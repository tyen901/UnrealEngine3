// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimationCompressionAlgorithm_RemoveEverySecondKey extends AnimationCompressionAlgorithm
	native(Anim);

var() int MinKeys;
var() bool bStartAtSecondKey;

defaultproperties
{
	MinKeys=10
	Description="Remove Every Second Key"
}
