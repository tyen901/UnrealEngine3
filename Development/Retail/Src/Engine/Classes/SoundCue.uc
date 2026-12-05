/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */
class SoundCue extends Object
	dependson( AudioDevice )
	hidecategories( object )
	native;

struct native export SoundNodeEditorData
{
	var	native const int NodePosX;
	var native const int NodePosY;
};

var name SoundGroup;

var							SoundNode								FirstNode;
var		native		  		const Map{USoundNode*,FSoundNodeEditorData}	EditorData;
var		transient			float									MaxAudibleDistance;
var()						float									VolumeMultiplier;
var()						float									PitchMultiplier;
var							float									Duration;

/** Reference to FaceFX AnimSet package the animation is in */
//var() editoronly notforconsole FaceFXAnimSet						FaceFXAnimSetRef;
var()						FaceFXAnimSet							FaceFXAnimSetRef;
/** Name of the FaceFX Group the animation is in */
var()						string									FaceFXGroupName;
/** Name of the FaceFX Animation */
var()						string									FaceFXAnimName;

/** Maximum number of times this cue can be played concurrently. */
var()						int										MaxConcurrentPlayCount;
/** Number of times this cue is currently being played. */
var() float timeToLive;
var() int AbsoluteMaxConcurrentPlayCount;
var native const transient duplicatetransient Map{UAudioComponent*,FLOAT} CurrentPlayInstances;

native final function float GetCueDuration();

defaultproperties
{
	VolumeMultiplier=0.75
	PitchMultiplier=1
	MaxConcurrentPlayCount=16
	timeToLive=0.5
	AbsoluteMaxConcurrentPlayCount=20
}
