// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNotify_PlayFaceFXAnim extends AnimNotify_Scripted;

var() FaceFXAnimSet FaceFXAnimSetRef;
var() string GroupName;
var() string AnimName;
var() bool bOverridePlayingAnim;
var() float PlayFrequency;

event Notify(Actor Owner, AnimNodeSequence AnimSeqInstigator)
{
	if (PlayFrequency < 1.0 && FRand() > PlayFrequency)
	{
		return;
	}

	if (Owner != None)
	{
		if (!bOverridePlayingAnim && Owner.IsActorPlayingFaceFXAnim())
		{
			return;
		}

		Owner.PlayActorFaceFXAnim(FaceFXAnimSetRef, GroupName, AnimName);
	}
}

defaultproperties
{
	bOverridePlayingAnim=true
	PlayFrequency=1.0
}
