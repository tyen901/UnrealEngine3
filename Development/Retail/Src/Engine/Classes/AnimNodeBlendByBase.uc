// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeBlendByBase extends AnimNodeBlendList
	native(Anim);

enum EBaseBlendType
{
	BBT_ByActorTag,
	BBT_ByActorClass,
};

var() EBaseBlendType Type;
var() name ActorTag;
var() class<Actor> ActorClass;
var() float BlendTime;
var transient Actor CachedBase;

defaultproperties
{
	BlendTime=0.2
	Children(0)=(Name="Normal")
	Children(1)=(Name="Based")
	bFixNumChildren=true
	bSkipTickWhenZeroWeight=true
}
