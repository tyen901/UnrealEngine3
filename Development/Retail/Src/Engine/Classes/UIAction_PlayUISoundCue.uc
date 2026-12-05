class UIAction_PlayUISoundCue extends UIAction
	native;

var() string SoundCueName;

defaultproperties
{
	bAutoTargetOwner=True
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Success")
	OutputLinks(1)=(LinkDesc="Failure")
	VariableLinks(3)=(ExpectedType=class'SeqVar_String',LinkDesc="Cue Name",PropertyName=SoundCueName,MinVars=1,MaxVars=255)
	ObjName="Play UI Sound Cue"
	ObjCategory="Sound"
}
