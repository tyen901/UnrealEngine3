class SeqAct_SetMusicTrack extends SequenceAction
	native
	hidecategories(Object);

var() name TrackBankName;

defaultproperties
{
	InputLinks(0)=(LinkDesc="Set Music Track",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,DrawY=0,bHidden=False,ActivateDelay=0)
	VariableLinks(0)=(ExpectedType=class'SeqVar_MusicTrackBank',LinkedVariables=(),LinkDesc="MusicTrackBank",LinkVar=None,PropertyName=Targets,bWriteable=True,bHidden=False,MinVars=1,MaxVars=1,DrawX=0,CachedProperty=None)
	VariableLinks(1)=(ExpectedType=class'SeqVar_MusicTrack',LinkedVariables=(),LinkDesc="MusicTrack",LinkVar=None,PropertyName=None,bWriteable=False,bHidden=False,MinVars=1,MaxVars=1,DrawX=0,CachedProperty=None)
	ObjName="Set Music Track"
	ObjCategory="Sound"
}
