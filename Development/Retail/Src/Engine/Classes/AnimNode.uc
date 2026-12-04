// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimNode extends Object
	native(Anim)
	abstract
	hidecategories(Object);

struct BoneAtom
{
	var quat Rotation;
	var vector Translation;
	var float Scale;
};

enum ESliderType
{
	ST_1D,
	ST_2D,
};

var(ClassProperties) editconst name ClassName;
var transient SkeletalMeshComponent SkelComponent;
var transient array<AnimNodeBlendBase> ParentNodes;
var() name NodeName;
var transient array<BoneAtom> CachedBoneAtoms;
var transient BoneAtom CachedRootMotionDelta;
var transient int bCachedHasRootMotion;
var const transient bool bRelevant;
var const transient bool bJustBecameRelevant;
var() bool bSkipTickWhenZeroWeight;
var() bool bTickDuringPausedAnims;
var const transient int NodeTickTag;
var const transient int NodeCachedAtomsTag;
var const float NodeTotalWeight;
var const transient float TotalWeightAccumulator;
var int DrawWidth;
var int DrawHeight;
var int NodePosX;
var int NodePosY;
var int OutDrawY;
var const int InstanceVersionNumber;
var const transient int SearchTag;

event OnInit();
event OnBecomeRelevant();
event OnCeaseRelevant();
event EditorProfileUpdated(name ProfileName);

native final function AnimNode FindAnimNode(name InNodeName);
native function PlayAnim(optional bool bLoop, optional float Rate, optional float StartTime);
native function StopAnim();
