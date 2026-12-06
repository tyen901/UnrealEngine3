class SeqAct_CrossFadeMusicTracks extends SeqAct_Latent
	native
	dependson(MusicTrackDataStructures)
	hidecategories(Object);

var() name TrackBankName;
var name CurrTrackType;
var export editinline AudioComponent CurrPlayingTrack;
var float AdjustVolumeDuration;
var float AdjustVolumeLevel;
var float NextTrackToPlayAt;
var MusicTrackDataStructures.MusicTrackStruct NextTrackToPlay;

native final function CrossFadeTrack(const out MusicTrackDataStructures.MusicTrackStruct TrackToPlay);

native final function ClientSideCrossFadeTrackImmediately(const out MusicTrackDataStructures.MusicTrackStruct TrackToPlay);

native static function StopAllMusicManagerSounds();

defaultproperties
{
	NextTrackToPlay=(Params=(FadeInTime=5,FadeInVolumeLevel=1,DelayBetweenOldAndNewTrack=0,FadeOutTime=5,FadeOutVolumeLevel=0),TrackType=None,TheSoundCue=None,bAutoPlay=False)
	InputLinks(0)=(LinkDesc="CrossFade",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,DrawY=0,bHidden=False,ActivateDelay=0)
	InputLinks(1)=(LinkDesc="CrossFade To Custom",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,DrawY=0,bHidden=False,ActivateDelay=0)
	InputLinks(2)=(LinkDesc="CrossFade To Track's FadeOutVolumeLevel",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,DrawY=0,bHidden=False,ActivateDelay=0)
	InputLinks(3)=(LinkDesc="Adjust Volume of Currently Playing Track",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,DrawY=0,bHidden=False,ActivateDelay=0)
	OutputLinks(0)=(Links=(),LinkDesc="Out",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,ActivateDelay=0,DrawY=0,bHidden=False)
	OutputLinks(1)=(Links=(),LinkDesc="Aborted",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,ActivateDelay=0,DrawY=0,bHidden=False)
	VariableLinks(0)=(ExpectedType=class'SeqVar_String',LinkedVariables=(),LinkDesc="TrackTypeToFadeTo",LinkVar=None,PropertyName=None,bWriteable=False,bHidden=False,MinVars=1,MaxVars=1,DrawX=0,CachedProperty=None)
	VariableLinks(1)=(ExpectedType=class'SeqVar_MusicTrackBank',LinkedVariables=(),LinkDesc="MusicTrackBank",LinkVar=None,PropertyName=None,bWriteable=False,bHidden=False,MinVars=1,MaxVars=1,DrawX=0,CachedProperty=None)
	VariableLinks(2)=(ExpectedType=class'SeqVar_MusicTrack',LinkedVariables=(),LinkDesc="CustomMusicTrack",LinkVar=None,PropertyName=None,bWriteable=False,bHidden=False,MinVars=1,MaxVars=1,DrawX=0,CachedProperty=None)
	VariableLinks(3)=(ExpectedType=class'SeqVar_Float',LinkedVariables=(),LinkDesc="AdjustVolumeDuration",LinkVar=None,PropertyName=None,bWriteable=False,bHidden=False,MinVars=1,MaxVars=1,DrawX=0,CachedProperty=None)
	VariableLinks(4)=(ExpectedType=class'SeqVar_Float',LinkedVariables=(),LinkDesc="AdjustVolumeLevel",LinkVar=None,PropertyName=None,bWriteable=False,bHidden=False,MinVars=1,MaxVars=1,DrawX=0,CachedProperty=None)
	ObjClassVersion=5
	ObjName="CrossFadeMusicTracks"
	ObjCategory="Sound"
}
