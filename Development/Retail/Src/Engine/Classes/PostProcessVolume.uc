class PostProcessVolume extends Volume
	native
	placeable
	hidecategories(Advanced, Attachment, Collision, Volume)
	dependson(DOFEffect);

cpptext
{
	virtual void ClearComponents();
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual void PostLoad();

protected:
	virtual void UpdateComponentsInternal(UBOOL bCollisionUpdate=FALSE);
public:
}

struct native CurveInfo
{
	var() editinline vector Ms[16];
	var() editinline vector Bs[16];
	var array<Vector2D> ControlPointsR;
	var array<Vector2D> ControlPointsG;
	var array<Vector2D> ControlPointsB;
	var array<Vector2D> ControlPointsA;

	structcpptext
	{
		FCurveInfo();
	}
};

struct native PostProcessSettings
{
	var() bool bEnableBloom;
	var() bool bEnableDOF;
	var() bool bEnableMotionBlur;
	var() bool bEnableSceneEffect;
	var() interp float Bloom_Scale;
	var() float Bloom_InterpolationDuration;
	var() interp float DOF_FalloffExponent;
	var() interp float DOF_BlurKernelSize;
	var() interp float DOF_MaxNearBlurAmount;
	var() interp float DOF_MaxFarBlurAmount;
	var() Color DOF_ModulateBlurColor;
	var() DOFEffect.EFocusType DOF_FocusType;
	var() interp float DOF_FocusInnerRadius;
	var() interp float DOF_FocusDistance;
	var() vector DOF_FocusPosition;
	var() float DOF_InterpolationDuration;
	var() bool DOF_Autofocus;
	var() float DOF_AutofocusMaxDistance;
	var() float DOF_AutofocusSpeed;
	var() interp float MotionBlur_MaxVelocity;
	var() interp float MotionBlur_Amount;
	var() bool MotionBlur_FullMotionBlur;
	var() interp float MotionBlur_CameraRotationThreshold;
	var() interp float MotionBlur_CameraTranslationThreshold;
	var() float MotionBlur_InterpolationDuration;
	var() interp float Scene_Desaturation;
	var() interp vector Scene_HighLights;
	var() interp vector Scene_MidTones;
	var() interp vector Scene_Shadows;
	var() float Scene_InterpolationDuration;
	var() interp vector HazeColor;
	var() interp float HazeAngleCurve;
	var() interp float HazeAngleStart;
	var() interp float HazeDistanceCurve;
	var() interp float HazeDistanceDivider;
	var() interp float HazeAngleClampHigh;
	var() interp float HazeTotalClampCloseHigh;
	var() interp float HazeTotalClampFarHigh;
	var() interp float HazeTotalClampFarDistance;
	var() interp float HazeMultiplier;
	var() interp float HazeTotalClampLow;
	var() bool HazeEnabled;
	var() vector HazeSunLocation;
	var() interp float Scene_ExposureManual;
	var() interp float Scene_ExposureSpeedUp;
	var() interp float Scene_ExposureSpeedDown;
	var() interp float Scene_ExposureHigh;
	var() interp float Scene_ExposureLow;
	var bool Scene_ExposureReset;
	var() interp float TdMotionBlurAmount;
	var() interp float TdMotionBlurStartPlayerSpeed;
	var() bool TdMotionBlurEnabled;
	var() bool TdMotionBlurUseDistance;
	var() bool TdMotionBlurUseDirection;
	var() bool TdMotionBlurForce;
	var() vector TdMotionBlurForcedDirection;
	var() float TdMotionBlurForcedAmount;
	var() Texture2D TdMotionBlurMask;
	var() Texture2D SaturationMask;
	var() editinline CurveInfo Curves;

	structdefaultproperties
	{
		bEnableBloom=True
		bEnableSceneEffect=True
		Bloom_Scale=1.0
		Bloom_InterpolationDuration=1.0
		DOF_FalloffExponent=4.0
		DOF_BlurKernelSize=16.0
		DOF_ModulateBlurColor=(R=255,G=255,B=255,A=255)
		DOF_FocusType=FOCUS_Distance
		DOF_FocusInnerRadius=2000.0
		DOF_FocusDistance=1600.0
		DOF_InterpolationDuration=1.0
		DOF_Autofocus=True
		DOF_AutofocusMaxDistance=150.0
		DOF_AutofocusSpeed=1.0
		MotionBlur_MaxVelocity=1.0
		MotionBlur_Amount=0.5
		MotionBlur_FullMotionBlur=True
		MotionBlur_CameraRotationThreshold=45.0
		MotionBlur_CameraTranslationThreshold=10000.0
		MotionBlur_InterpolationDuration=1.0
		Scene_HighLights=(X=1.0,Y=1.0,Z=1.0)
		Scene_MidTones=(X=1.0,Y=1.0,Z=1.0)
		Scene_InterpolationDuration=1.0
		HazeColor=(X=1.0,Y=1.0,Z=0.8)
		HazeAngleCurve=5.0
		HazeAngleStart=0.5
		HazeDistanceCurve=1.5
		HazeDistanceDivider=7500.0
		HazeAngleClampHigh=2.0
		HazeTotalClampCloseHigh=10.0
		HazeTotalClampFarHigh=10.0
		HazeTotalClampFarDistance=1.0
		HazeMultiplier=1.0
		Scene_ExposureManual=1.0
		Scene_ExposureSpeedUp=3.5
		Scene_ExposureSpeedDown=4.5
		Scene_ExposureHigh=1.65
		Scene_ExposureLow=0.85
		Scene_ExposureReset=True
		TdMotionBlurAmount=0.5
		TdMotionBlurStartPlayerSpeed=400.0
		TdMotionBlurEnabled=True
		TdMotionBlurUseDirection=True
	}
};

struct native TdPostProcessModifier
{
	var() float Bloom_Scale;
	var() float DOF_FalloffExponent;
	var() float DOF_BlurKernelSize;
	var() float DOF_MaxNearBlurAmount;
	var() float DOF_MaxFarBlurAmount;
	var() float DOF_FocusInnerRadius;
	var() float DOF_FocusDistance;
	var() float DOF_AutofocusMaxDistance;
	var() float DOF_AutofocusSpeed;
	var() float MotionBlur_MaxVelocity;
	var() float MotionBlur_Amount;
	var() float MotionBlur_CameraRotationThreshold;
	var() float MotionBlur_CameraTranslationThreshold;
	var() float Scene_Desaturation;
	var() vector Scene_HighLights;
	var() vector Scene_MidTones;
	var() vector Scene_Shadows;
	var() vector HazeColor;
	var() float HazeAngleCurve;
	var() float HazeAngleStart;
	var() float HazeDistanceCurve;
	var() float HazeDistanceDivider;
	var() float HazeAngleClampHigh;
	var() float HazeTotalClampCloseHigh;
	var() float HazeTotalClampFarHigh;
	var() float HazeTotalClampFarDistance;
	var() float HazeMultiplier;
	var() float HazeTotalClampLow;
	var() float Scene_ExposureManual;
	var() float Scene_ExposureSpeedUp;
	var() float Scene_ExposureSpeedDown;
	var() float Scene_ExposureHigh;
	var() float Scene_ExposureLow;
	var() float TdMotionBlurAmount;
	var() float TdMotionBlurStartPlayerSpeed;
	var() editinline CurveInfo Curves;

	structcpptext
	{
		void Apply(const FPostProcessSettings& Base, FPostProcessSettings& Result,
			const FTdPostProcessModifier* Fallback=NULL, UBOOL bOverrideCurves=FALSE) const;
	}
};

var() float Priority;
var() PostProcessSettings Settings;
var() bool bOverrideSKUSpecificCurveModifier;
var() bool bEnabled;
var() TdPostProcessModifier PostProcessSettingsModifierXbox360;
var() TdPostProcessModifier PostProcessSettingsModifierPS3;
var() TdPostProcessModifier PostProcessSettingsModifierPC;
var const transient noimport PostProcessVolume NextLowerPriorityVolume;

replication
{
	if (bNetDirty)
		bEnabled;
}

simulated function OnToggle(SeqAct_Toggle Action)
{
	if (Action.InputLinks[0].bHasImpulse)
	{
		bEnabled = true;
	}
	else if (Action.InputLinks[1].bHasImpulse)
	{
		bEnabled = false;
	}
	else if (Action.InputLinks[2].bHasImpulse)
	{
		bEnabled = !bEnabled;
	}

	ForceNetRelevant();
	SetForcedInitialReplicatedProperty(Property'Engine.PostProcessVolume.bEnabled', bEnabled == default.bEnabled);
}

`include(Engine\Classes\PostProcessDefaults.uci)

defaultproperties
{
	Begin Object Name=BrushComponent0
		CollideActors=False
		BlockNonZeroExtent=False
	End Object

	bCollideActors=False
	SupportedEvents.Empty
	SupportedEvents[0]=class'SeqEvent_Touch'
	bEnabled=True
	bStatic=False
	bStasis=True
	PostProcessSettingsModifierXbox360=`RETAIL_NEUTRAL_POST_PROCESS_MODIFIER
	PostProcessSettingsModifierPS3=`RETAIL_NEUTRAL_POST_PROCESS_MODIFIER
	PostProcessSettingsModifierPC=`RETAIL_NEUTRAL_POST_PROCESS_MODIFIER
}
