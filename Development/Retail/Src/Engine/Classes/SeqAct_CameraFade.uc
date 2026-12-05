// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class SeqAct_CameraFade extends SequenceAction
	native(Sequence);

var() Color FadeColor;
var() Vector2D FadeAlpha;
var() float FadeTime;
var() bool bPersistFade;
var transient float FadeTimeRemaining;
var transient array<Camera> CachedCameras;

cpptext
{
	virtual void Activated();
	virtual UBOOL UpdateOp(FLOAT DeltaTime);
}

defaultproperties
{
	FadeAlpha=(X=0.f,Y=1.f)
	FadeTime=1.f
	bPersistFade=true
	bLatentExecution=true
	bAutoActivateOutputLinks=false
	OutputLinks(0)=(LinkDesc="Out")
	OutputLinks(1)=(LinkDesc="Finished")
	ObjName="Fade"
	ObjCategory="Camera"
}
