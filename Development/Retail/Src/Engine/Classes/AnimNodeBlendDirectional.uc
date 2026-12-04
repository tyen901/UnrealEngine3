// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeBlendDirectional extends AnimNodeBlendBase
	native(Anim)
	hidecategories(Object);

var() float DirDegreesPerSecond;
var float DirAngle;
var() int SingleAnimAtOrAboveLOD;

defaultproperties
{
	DirDegreesPerSecond=360.0
	SingleAnimAtOrAboveLOD=1000
	Children(0)=(Name="Forward",Weight=1.0)
	Children(1)=(Name="Backward")
	Children(2)=(Name="Left")
	Children(3)=(Name="Right")
	bFixNumChildren=true
}
