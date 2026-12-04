// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimSet extends Object
	native(Anim)
	hidecategories(Object);

struct native AnimSetMeshLinkup
{
	var Guid SkelMeshLinkupGUID;
	var array<int> BoneToTrackTable;
	var array<byte> BoneUseAnimTranslation;
};

var() bool bAnimRotationOnly;
var array<name> TrackBoneNames;
var array<AnimSequence> Sequences;
var transient array<AnimSetMeshLinkup> LinkupCache;
var() array<name> UseTranslationBoneNames;
var name PreviewSkelMeshName;

defaultproperties
{
	bAnimRotationOnly=true
}
