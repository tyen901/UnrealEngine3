// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class SkeletalMeshSocket extends Object
	native(SkeletalMesh)
	hidecategories(Object, Actor);

var() const editconst name SocketName;
var() const editconst name BoneName;
var() vector RelativeLocation;
var() rotator RelativeRotation;
var() vector RelativeScale;
var() editoronly SkeletalMesh PreviewSkelMesh;
var() const editconst transient SkeletalMeshComponent PreviewSkelComp;
var() editoronly StaticMesh PreviewStaticMesh;

defaultproperties
{
	RelativeScale=(X=1,Y=1,Z=1)
}
