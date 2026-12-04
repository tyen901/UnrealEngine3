// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeBlend extends AnimNodeBlendBase
	native(Anim)
	hidecategories(Object);

var float Child2Weight;
var float Child2WeightTarget;
var float BlendTimeToGo;

native final function SetBlendTarget(float BlendTarget, float BlendTime);

defaultproperties
{
	Children(0)=(Name="Child1",Weight=1.0)
	Children(1)=(Name="Child2")
	bFixNumChildren=true
}
