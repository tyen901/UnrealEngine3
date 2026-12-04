// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimationCompressionAlgorithm extends Object
	abstract
	native(Anim)
	dependson(AnimSequence)
	hidecategories(Object);

var string Description;
var bool bNeedsSkeleton;
var AnimationCompressionFormat TranslationCompressionFormat;
var() AnimationCompressionFormat RotationCompressionFormat;

defaultproperties
{
	Description="None"
	RotationCompressionFormat=ACF_Fixed48NoW
}
