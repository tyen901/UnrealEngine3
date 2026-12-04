// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNotify_ViewShake extends AnimNotify_Scripted;

var() float ShakeRadius;
var() float Duration;
var() vector RotAmplitude;
var() vector RotFrequency;
var() vector LocAmplitude;
var() vector LocFrequency;
var() float FOVAmplitude;
var() float FOVFrequency;
var() bool bUseBoneLocation;
var() name BoneName;

event Notify(Actor Owner, AnimNodeSequence AnimSeqInstigator)
{
	local PlayerController PC;
	local float Pct;
	local float DistToOrigin;
	local vector ViewShakeOrigin;
	local vector CamLoc;
	local rotator CamRot;

	if (bUseBoneLocation && AnimSeqInstigator != None && AnimSeqInstigator.SkelComponent != None)
	{
		ViewShakeOrigin = AnimSeqInstigator.SkelComponent.GetBoneLocation(BoneName);
	}
	else
	{
		ViewShakeOrigin = Owner.Location;
	}

	if (Owner != None)
	{
		foreach Owner.WorldInfo.AllControllers(class'PlayerController', PC)
		{
			PC.GetPlayerViewPoint(CamLoc, CamRot);
			DistToOrigin = VSize(ViewShakeOrigin - CamLoc);

			if (DistToOrigin < ShakeRadius)
			{
				Pct = 1.0 - DistToOrigin / ShakeRadius;
				PC.CameraShake(Duration * Pct, RotAmplitude * Pct, RotFrequency * Pct,
					LocAmplitude * Pct, LocFrequency * Pct, FOVAmplitude * Pct, FOVFrequency * Pct);
			}
		}
	}
}

defaultproperties
{
	ShakeRadius=4096.0
	Duration=1.0
	RotAmplitude=(X=100,Y=100,Z=200)
	RotFrequency=(X=10,Y=10,Z=25)
	LocAmplitude=(X=0,Y=3,Z=6)
	LocFrequency=(X=1,Y=10,Z=20)
	FOVAmplitude=2.0
	FOVFrequency=5.0
}
