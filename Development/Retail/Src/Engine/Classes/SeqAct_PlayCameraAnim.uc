class SeqAct_PlayCameraAnim extends SeqAct_Latent
	native
	hidecategories(Object);

var() CameraAnim CameraAnim;
var() bool bLoop;
var() bool bRandomStartTime;
var protected transient bool bStopped;
var() float BlendInTime;
var() float BlendOutTime;
var() float Rate;
var() float IntensityScale;
var protected transient float AnimTimeRemaining;

defaultproperties
{
	BlendInTime=0.2000000
	BlendOutTime=0.2000000
	Rate=1.0000000
	IntensityScale=1.0000000
	InputLinks(0)=(LinkDesc="Play",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(1)=(LinkDesc="Stop",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	OutputLinks(0)=(Links=none,LinkDesc="Out",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,ActivateDelay=0.0000000,DrawY=0,bHidden=false)
	OutputLinks(1)=(Links=none,LinkDesc="Finished",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,ActivateDelay=0.0000000,DrawY=0,bHidden=false)
	OutputLinks(2)=(Links=none,LinkDesc="Stopped",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,ActivateDelay=0.0000000,DrawY=0,bHidden=false)
	ObjName="Play CameraAnim"
	ObjCategory="Camera"
}
