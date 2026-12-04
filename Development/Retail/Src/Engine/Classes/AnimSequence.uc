// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class AnimSequence extends Object
	native(Anim)
	hidecategories(Object);

struct native AnimNotifyEvent
{
	var() float Time;
	var() instanced AnimNotify Notify;
	var() name Comment;
};

struct native RawAnimSequenceTrack
{
	var array<vector> PosKeys;
	var array<quat> RotKeys;
	var array<float> KeyTimes;
};

struct native TranslationTrack
{
	var array<vector> PosKeys;
	var array<float> Times;
};

struct native RotationTrack
{
	var array<quat> RotKeys;
	var array<float> Times;
};

enum AnimationCompressionFormat
{
	ACF_None,
	ACF_Float96NoW,
	ACF_Fixed48NoW,
	ACF_IntervalFixed32NoW,
	ACF_Fixed32NoW,
	ACF_Float32NoW,
};

struct native CompressedTrack
{
	var array<byte> ByteStream;
	var array<float> Times;
	var float Mins[3];
	var float Ranges[3];
};

var name SequenceName;
var() editinline array<AnimNotifyEvent> Notifies;
var float SequenceLength;
var int NumFrames;
var() float RateScale;
var() bool bNoLoopingInterpolation;
var() transient bool bIgnoreInitialRootOffset;
var const native transient bool bUsesHiMem;

var const array<RawAnimSequenceTrack> RawAnimData;
var const transient array<TranslationTrack> TranslationData;
var const transient array<RotationTrack> RotationData;

var() editinline editconst editoronly AnimationCompressionAlgorithm CompressionScheme;
var const AnimationCompressionFormat TranslationCompressionFormat;
var const AnimationCompressionFormat RotationCompressionFormat;
var array<int> CompressedTrackOffsets;
var native array<byte> CompressedByteStream;
var const native transient pointer CompressedOffsetPtr;
var const native transient pointer CompressedStreamPtr;
var const native transient int CompressedStreamSize;
var const native transient int LapsMirror;

defaultproperties
{
	RateScale=1.0
}
