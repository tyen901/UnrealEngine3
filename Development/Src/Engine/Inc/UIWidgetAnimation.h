#pragma once

#if UE3_RETAIL_TD
#include "UIObject.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

enum EUIAnimType : BYTE
{
	EAT_None,
	EAT_Position,
	EAT_RelPosition,
	EAT_Rotation,
	EAT_RelRotation,
	EAT_Color,
	EAT_Opacity,
	EAT_Visibility,
	EAT_Scale,
	EAT_Left,
	EAT_Top,
	EAT_Right,
	EAT_Bottom
};

struct FUIAnimationNotify
{
	BYTE NotifyType;
	FName NotifyName;
};

struct FUIAnimationRawData
{
	FLOAT DestAsFloat;
	FLinearColor DestAsColor;
	FRotator DestAsRotator;
	FVector DestAsVector;
	FUIAnimationNotify DestAsNotify;
};

struct FUIAnimationKeyFrame
{
	FLOAT TimeMark;
	FUIAnimationRawData Data;
};

struct FUIAnimTrack
{
	EUIAnimType TrackType;
	FName TrackWidgetTag;
	TArray<FUIAnimationKeyFrame> KeyFrames;
	UUIObject* TargetWidget;
};

class UUIAnimation : public UUIRoot
{
public:
	DECLARE_ABSTRACT_CLASS(UUIAnimation, UUIRoot, 0, Engine)
};

class UUIAnimationSeq : public UUIAnimation
{
public:
	FName SeqName;
	FLOAT SeqDuration;
	TArrayNoInit<FUIAnimTrack> Tracks;
	BITFIELD bAbsolutePositioning:1;

	virtual void ApplyAnimation(UUIObject* Target, INT TrackIndex, FLOAT Position,
		INT PreviousFrame, INT NextFrame, FUIAnimSeqRef Ref);
	DECLARE_FUNCTION(execApplyAnimation);
	DECLARE_CLASS(UUIAnimationSeq, UUIAnimation, 0, Engine)
};
#endif
