#include "EnginePrivate.h"
#include "UIWidgetAnimation.h"
#include "UnCoreNative.h"

#if UE3_RETAIL_TD
static_assert(sizeof(FUIAnimationNotify) == 0x0c);
static_assert(sizeof(FUIAnimationRawData) == 0x38);
static_assert(sizeof(FUIAnimationKeyFrame) == 0x3c);
static_assert(sizeof(FUIAnimTrack) == 0x1c);
static_assert(offsetof(FUIAnimTrack, KeyFrames) == 0x0c);
static_assert(offsetof(FUIAnimTrack, TargetWidget) == 0x18);
static_assert(sizeof(FUIAnimSeqRef) == 0x2c);
static_assert(sizeof(UUIAnimation) == 0x3c);
static_assert(sizeof(UUIAnimationSeq) == 0x58);
static_assert(offsetof(UUIAnimationSeq, SeqDuration) == 0x44);
static_assert(offsetof(UUIAnimationSeq, Tracks) == 0x48);

IMPLEMENT_CLASS(UUIAnimation)
IMPLEMENT_CLASS(UUIAnimationSeq)

void UUIObject::AnimSetOpacity(FLOAT NewOpacity)
{
	Opacity = NewOpacity;
}

void UUIObject::AnimSetVisibility(UBOOL bVisible)
{
	ProcessEvent(FindFunctionChecked(ENGINE_SetVisibility), &bVisible);
}

void UUIObject::AnimSetColor(FLinearColor)
{
	// The base widget has no tint. Image/text widgets can own their tint independently.
}

void UUIObject::AnimSetPosition(FVector NewPosition)
{
	AnimationPosition = NewPosition;
	if (UUIScreenObject* Parent = GetParent())
	{
		const FLOAT X = NewPosition.X * Parent->GetBounds(UIORIENT_Horizontal, EVALPOS_PixelViewport, FALSE);
		const FLOAT Y = NewPosition.Y * Parent->GetBounds(UIORIENT_Vertical, EVALPOS_PixelViewport, FALSE);
		if (X != RenderBounds[UIFACE_Left])
		{
			SetPositionFromScale(UIFACE_Left, X, EVALPOS_PixelOwner);
		}
		if (Y != RenderBounds[UIFACE_Top])
		{
			SetPositionFromScale(UIFACE_Top, Y, EVALPOS_PixelOwner);
		}
	}
}

void UUIObject::AnimSetRelPosition(FVector NewPosition, FVector InitialPosition)
{
	AnimationPosition = NewPosition;
	RenderOffset = InitialPosition + FVector(NewPosition.X * GetBounds(UIORIENT_Horizontal, EVALPOS_PixelViewport, FALSE),
		NewPosition.Y * GetBounds(UIORIENT_Vertical, EVALPOS_PixelViewport, FALSE), NewPosition.Z * ZDepth);
}

void UUIObject::AnimSetRotation(FRotator NewRotation)
{
	RotateWidget(NewRotation, FALSE);
}

void UUIObject::AnimSetScale(FLOAT)
{
	// The retail base animation slot does not scale the widget.
}

void UUIObject::AnimSetLeft(FLOAT Value)
{
	SetPositionFromScale(UIFACE_Left, Value, EVALPOS_PercentageOwner);
}

void UUIObject::AnimSetTop(FLOAT Value)
{
	SetPositionFromScale(UIFACE_Top, Value, EVALPOS_PercentageOwner);
}

void UUIObject::AnimSetRight(FLOAT Value)
{
	SetPositionFromScale(UIFACE_Right, Value, EVALPOS_PercentageOwner);
}

void UUIObject::AnimSetBottom(FLOAT Value)
{
	SetPositionFromScale(UIFACE_Bottom, Value, EVALPOS_PercentageOwner);
}

void UUIObject::TickAnimations(FLOAT DeltaTime)
{
	for (INT Index = 0; Index < AnimStack.Num(); ++Index)
	{
		if (AnimStack(Index).bIsPlaying && TickAnimation(DeltaTime, AnimStack(Index)))
		{
			ProcessEvent(FindFunctionChecked(ENGINE_UIAnimEnd), &Index);
		}
	}
}

UBOOL UUIObject::TickAnimation(FLOAT DeltaTime, FUIAnimSeqRef& Ref)
{
	UUIAnimationSeq* Sequence = Ref.SeqRef;
	if (!Ref.bIsPlaying || !Sequence || Sequence->SeqDuration <= 0.f)
	{
		return TRUE;
	}
	const FLOAT Time = Ref.AnimTime + DeltaTime * Ref.PlaybackRate;
	const FLOAT Position = Time / Sequence->SeqDuration;
	UBOOL bCompleted = FALSE;
	for (INT TrackIndex = 0; TrackIndex < Sequence->Tracks.Num(); ++TrackIndex)
	{
		FUIAnimTrack& Track = Sequence->Tracks(TrackIndex);
		const INT Count = Track.KeyFrames.Num();
		if (!Count)
		{
			continue;
		}
		UUIObject* Target = Track.TargetWidget ? Track.TargetWidget : this;
		INT Previous = 0;
		for (INT Frame = 0; Frame < Count && Track.KeyFrames(Frame).TimeMark <= Position; ++Frame)
		{
			Previous = Frame;
		}
		const INT Next = (Previous + 1) % Count;
		if (Position >= 1.f)
		{
			if (!Ref.bIsLooping || Count == 1)
			{
				Previous = Count - 1;
				if (Track.KeyFrames(Previous).TimeMark < 1.f)
				{
					Previous = 0;
				}
				Sequence->ApplyAnimation(Target, TrackIndex, 1.f, Previous, Previous, Ref);
				bCompleted = TRUE;
			}
			if (Ref.bIsLooping)
			{
				++Ref.LoopCount;
			}
			if (!Ref.bIsLooping || Count == 1)
			{
				continue;
			}
		}

		const FLOAT PreviousMark = Track.KeyFrames(Previous).TimeMark;
		const FLOAT NextMark = Next < Previous ? 1.f : Track.KeyFrames(Next).TimeMark;
		const FLOAT Alpha = NextMark != PreviousMark ? (Position - PreviousMark) / (NextMark - PreviousMark) : 0.f;
		Sequence->ApplyAnimation(Target, TrackIndex, Alpha, Previous, Next, Ref);
	}
	Ref.AnimTime = appFmod(Time, Sequence->SeqDuration);
	return bCompleted;
}

void UUIAnimationSeq::ApplyAnimation(UUIObject* Target, INT TrackIndex, FLOAT Position,
	INT PreviousFrame, INT NextFrame, FUIAnimSeqRef Ref)
{
	if (!Target || !Tracks.IsValidIndex(TrackIndex))
	{
		return;
	}
	const FUIAnimTrack& Track = Tracks(TrackIndex);
	if (!Track.KeyFrames.IsValidIndex(PreviousFrame) || !Track.KeyFrames.IsValidIndex(NextFrame))
	{
		return;
	}
	const FUIAnimationRawData& A = Track.KeyFrames(PreviousFrame).Data;
	const FUIAnimationRawData& B = Track.KeyFrames(NextFrame).Data;
	switch (Track.TrackType)
	{
	case EAT_Position:
		Target->AnimSetPosition(Lerp(A.DestAsVector, B.DestAsVector, Position));
		break;
	case EAT_RelPosition:
		Target->AnimSetRelPosition(Lerp(A.DestAsVector, B.DestAsVector, Position), Ref.InitialRenderOffset);
		break;
	case EAT_Rotation:
	case EAT_RelRotation:
	{
		const FRotator Rotation = SlerpQuat(FQuat(A.DestAsRotator), FQuat(B.DestAsRotator), Position).Rotator();
		Target->AnimSetRotation(Track.TrackType == EAT_RelRotation ? Ref.InitialRotation + Rotation : Rotation);
		break;
	}
	case EAT_Color:
		Target->AnimSetColor(Lerp(A.DestAsColor, B.DestAsColor, Position));
		break;
	case EAT_Opacity:
		Target->AnimSetOpacity(Lerp(A.DestAsFloat, B.DestAsFloat, Position));
		break;
	case EAT_Visibility:
		Target->AnimSetVisibility(A.DestAsFloat > 0.f);
		break;
	case EAT_Left:
		Target->AnimSetLeft(Lerp(A.DestAsFloat, B.DestAsFloat, Position));
		break;
	case EAT_Top:
		Target->AnimSetTop(Lerp(A.DestAsFloat, B.DestAsFloat, Position));
		break;
	case EAT_Right:
		Target->AnimSetRight(Lerp(A.DestAsFloat, B.DestAsFloat, Position));
		break;
	case EAT_Bottom:
		Target->AnimSetBottom(Lerp(A.DestAsFloat, B.DestAsFloat, Position));
		break;
	default:
		break;
	}
}

void UUIAnimationSeq::execApplyAnimation(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUIObject, Target);
	P_GET_INT(TrackIndex);
	P_GET_FLOAT(Position);
	P_GET_INT(PreviousFrame);
	P_GET_INT(NextFrame);
	P_GET_STRUCT(FUIAnimSeqRef, Ref);
	P_FINISH;
	ApplyAnimation(Target, TrackIndex, Position, PreviousFrame, NextFrame, Ref);
}

namespace UE3::RetailEngine
{
UClass* StaticClassUIAnimation()
{
	return UUIAnimation::StaticClass();
}
}

namespace
{
const Native* FindUIAnimationSeqNative(const TCHAR* Name)
{
	static const Native ApplyAnimation = static_cast<Native>(&UUIAnimationSeq::execApplyAnimation);
	return appStrcmp(Name, TEXT("intUUIAnimationSeqexecApplyAnimation")) == 0 ? &ApplyAnimation : NULL;
}
}

void InitializeRetailUIAnimationSeqRegistrant(INT& Lookup)
{
	UUIAnimationSeq::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUIAnimationSeqNative);
}
#endif
