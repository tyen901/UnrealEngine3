class UIAnimation extends UIRoot
	native(UserInterface)
	abstract;

enum EUIAnimNotifyType
{
	EANT_WidgetFunction,
	EANT_SceneFunction,
	EANT_KismetEvent,
	EANT_Sound
};

enum EUIAnimType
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

struct native UIAnimationNotify
{
	var EUIAnimNotifyType NotifyType;
	var name NotifyName;
};

struct native UIAnimationRawData
{
	var float DestAsFloat;
	var LinearColor DestAsColor;
	var Rotator DestAsRotator;
	var Vector DestAsVector;
	var UIAnimationNotify DestAsNotify;
};

struct native UIAnimationKeyFrame
{
	var float TimeMark;
	var UIAnimationRawData Data;
};

struct native UIAnimTrack
{
	var EUIAnimType TrackType;
	var name TrackWidgetTag;
	var array<UIAnimationKeyFrame> KeyFrames;
	var transient UIObject TargetWidget;
};

struct native UIAnimSeqRef
{
	var UIAnimationSeq SeqRef;
	var float PlaybackRate, AnimTime;
	var bool bIsPlaying, bIsLooping;
	var int LoopCount;
	var Vector InitialRenderOffset;
	var Rotator InitialRotation;
};




struct native UIAnimationKeyFrame
{
	var float TimeMark;
	var UIAnimationRawData Data;
};

struct native UIAnimTrack
{
	var EUIAnimType TrackType;
	var name TrackWidgetTag;
	var array<UIAnimationKeyFrame> KeyFrames;
	var transient UIObject TargetWidget;
};

struct native UIAnimSeqRef
{
	var UIAnimationSeq SeqRef;
	var float PlaybackRate;
	var float AnimTime;
	var bool bIsPlaying;
	var bool bIsLooping;
	var int LoopCount;
	var Vector InitialRenderOffset;
	var Rotator InitialRotation;
};
