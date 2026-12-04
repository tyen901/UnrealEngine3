// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNotify_Sound extends AnimNotify
	native(Anim);

var() SoundCue SoundCue;
var() bool bFollowActor;
var() name BoneName;

defaultproperties
{
	bFollowActor=true
}
