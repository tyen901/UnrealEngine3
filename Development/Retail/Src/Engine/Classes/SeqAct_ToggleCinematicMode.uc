class SeqAct_ToggleCinematicMode extends SequenceAction
	hidecategories(Object);

var() bool bDisableMovement;
var() bool bDisableTurning;
var() bool bHidePlayer;
var() bool bDisableInput;
var() bool bHideHUD;
var() bool bSwitchSoundMode;

event bool IsValidUISequenceObject(optional UIScreenObject TargetObject)
{
	return true;
}

defaultproperties
{
	bDisableMovement=true
	bDisableTurning=true
	bHidePlayer=true
	bDisableInput=true
	bHideHUD=true
	bSwitchSoundMode=true
	InputLinks(0)=(LinkDesc="Enable",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(1)=(LinkDesc="Disable",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(2)=(LinkDesc="Toggle",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	ObjName="Toggle Cinematic Mode"
	ObjCategory="Toggle"
}
