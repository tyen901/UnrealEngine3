class SeqAct_SetDOFParams extends SeqAct_Latent
	native
	hidecategories(Object);

var() float FalloffExponent;
var() float BlurKernelSize;
var() float MaxNearBlurAmount;
var() float MaxFarBlurAmount;
var() Color ModulateBlurColor;
var() float FocusInnerRadius;
var() float FocusDistance;
var() Vector FocusPosition;
var() float InterpolateSeconds;
var float InterpolateElapsed;
var float OldFalloffExponent;
var float OldBlurKernelSize;
var float OldMaxNearBlurAmount;
var float OldMaxFarBlurAmount;
var Color OldModulateBlurColor;
var float OldFocusInnerRadius;
var float OldFocusDistance;
var Vector OldFocusPosition;

defaultproperties
{
	FalloffExponent=4.0000000
	BlurKernelSize=5.0000000
	MaxNearBlurAmount=1.0000000
	MaxFarBlurAmount=1.0000000
	ModulateBlurColor=(R=255,G=255,B=255,A=255)
	FocusInnerRadius=600.0000000
	FocusDistance=600.0000000
	InterpolateSeconds=2.0000000
	InputLinks(0)=(LinkDesc="Enable",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	InputLinks(1)=(LinkDesc="Disable",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,DrawY=0,bHidden=false,ActivateDelay=0.0000000)
	ObjName="Depth Of Field"
	ObjCategory="Camera"
}
