class DOFEffect extends PostProcessEffect
	native
	abstract;

enum EFocusType
{
	FOCUS_Distance,
	FOCUS_Position
};

var() float FalloffExponent;
var() float BlurKernelSize;
var() float MaxNearBlurAmount;
var() float MaxFarBlurAmount;
var() color ModulateBlurColor;
var() bool bAutofocus;
var() float AutofocusSpeedUp;
var() float AutofocusSpeedDown;
var() float AutofocusMaxDistance;
var() EFocusType FocusType;
var() float FocusInnerRadius;
var() float FocusDistance;
var() vector FocusPosition;

cpptext
{
	virtual FPostProcessSceneProxy* CreateSceneProxy(const FPostProcessSettings* WorldSettings);
	virtual UBOOL IsShown(const FSceneView* View) const;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
}

defaultproperties
{
	FalloffExponent=2.0
	BlurKernelSize=2.0
	MaxNearBlurAmount=1.0
	MaxFarBlurAmount=1.0
	ModulateBlurColor=(R=255,G=255,B=255,A=255)
	bAutofocus=True
	AutofocusSpeedUp=0.5
	AutofocusSpeedDown=1.5
	AutofocusMaxDistance=400.0
	FocusInnerRadius=400.0
	FocusDistance=800.0
}
