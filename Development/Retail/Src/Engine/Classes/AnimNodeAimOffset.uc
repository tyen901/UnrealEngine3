// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNodeAimOffset extends AnimNodeBlendBase
	native(Anim)
	hidecategories(Object);

struct native AimTransform
{
	var() quat Quaternion;
	var() vector Translation;
};

struct native AimComponent
{
	var() name BoneName;
	var() AimTransform LU;
	var() AimTransform LC;
	var() AimTransform LD;
	var() AimTransform CU;
	var() AimTransform CC;
	var() AimTransform CD;
	var() AimTransform RU;
	var() AimTransform RC;
	var() AimTransform RD;
};

struct native AimOffsetProfile
{
	var() const editconst name ProfileName;
	var() Vector2D HorizontalRange;
	var() Vector2D VerticalRange;
	var array<AimComponent> AimComponents;
	var() name AnimName_LU;
	var() name AnimName_LC;
	var() name AnimName_LD;
	var() name AnimName_CU;
	var() name AnimName_CC;
	var() name AnimName_CD;
	var() name AnimName_RU;
	var() name AnimName_RC;
	var() name AnimName_RD;

	structdefaultproperties
	{
		ProfileName="Default"
		HorizontalRange=(X=-1,Y=1)
		VerticalRange=(X=-1,Y=1)
	}
};

enum EAnimAimDir
{
	ANIMAIM_LEFTUP,
	ANIMAIM_CENTERUP,
	ANIMAIM_RIGHTUP,
	ANIMAIM_LEFTCENTER,
	ANIMAIM_CENTERCENTER,
	ANIMAIM_RIGHTCENTER,
	ANIMAIM_LEFTDOWN,
	ANIMAIM_CENTERDOWN,
	ANIMAIM_RIGHTDOWN,
};

var() Vector2D Aim;
var() Vector2D AngleOffset;
var() bool bForceAimDir;
var() bool bBakeFromAnimations;
var() int PassThroughAtOrAboveLOD;
var() EAnimAimDir ForcedAimDir;
var transient array<byte> RequiredBones;
var transient array<int> BoneToAimCpnt;
var transient AnimNodeAimOffset TemplateNode;
var() editconst array<AimOffsetProfile> Profiles;
var() const editconst int CurrentProfileIndex;

native function SetActiveProfileByName(name ProfileName);
native function SetActiveProfileByIndex(int ProfileIndex);

defaultproperties
{
	PassThroughAtOrAboveLOD=1000
	ForcedAimDir=ANIMAIM_CENTERCENTER
	Children(0)=(Name="Input",Weight=1.0)
	bFixNumChildren=true
	bSkipTickWhenZeroWeight=true
}
