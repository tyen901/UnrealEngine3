class UIAnimationSeq extends UIAnimation
	native(UserInterface);

var name SeqName;
var float SeqDuration;
var array<UIAnimation.UIAnimTrack> Tracks;
var bool bAbsolutePositioning;

native public function ApplyAnimation(
	UIObject TargetWidget,
	int TrackIndex,
	float Position,
	int LFI,
	int NFI,
	UIAnimation.UIAnimSeqRef AnimRefInst
);
