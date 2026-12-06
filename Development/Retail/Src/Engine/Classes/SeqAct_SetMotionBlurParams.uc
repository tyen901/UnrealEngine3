class SeqAct_SetMotionBlurParams extends SeqAct_Latent
	native
	hidecategories(Object);

var() float MotionBlurAmount;
var() float InterpolateSeconds;
var float InterpolateElapsed;
var float OldMotionBlurAmount;

defaultproperties
{
	MotionBlurAmount=0.1000000
	InterpolateSeconds=2.0000000
	InputLinks(0)=(LinkDesc="Enable",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(1)=(LinkDesc="Disable",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	ObjName="Motion Blur"
	ObjCategory="Camera"
}
