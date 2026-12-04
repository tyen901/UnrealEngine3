// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeBlendList extends AnimNodeBlendBase
	native(Anim)
	hidecategories(Object);

var array<float> TargetWeight;
var float BlendTimeToGo;
var int ActiveChildIndex;
var() bool bPlayActiveChild;

native function SetActiveChild(int ChildIndex, float BlendTime);

defaultproperties
{
	Children(0)=(Name="Child1")
}
