class LocalPlayer extends Player within Engine
	transient
	native
	config(Engine)
	dependson(PostProcessVolume);

struct SynchronizedActorVisibilityHistory
{
	var Pointer State;
	var Pointer CriticalSection;

	structdefaultproperties
	{
		State=()
		CriticalSection=()
	}
};

struct native CurrentPostProcessVolumeInfo
{
	var PostProcessVolume.PostProcessSettings LastSettings;
	var PostProcessVolume LastVolumeUsed;
	var float BlendStartTime;
	var float LastBlendTime;

	structdefaultproperties
	{
		LastSettings=(bEnableBloom=true,bEnableDOF=false,bEnableMotionBlur=false,bEnableSceneEffect=true,Bloom_Scale=1.0000000,Bloom_InterpolationDuration=1.0000000,DOF_FalloffExponent=4.0000000,DOF_BlurKernelSize=16.0000000,DOF_MaxNearBlurAmount=0.0000000,DOF_MaxFarBlurAmount=0.0000000,DOF_ModulateBlurColor=(R=255,G=255,B=255,A=255),DOF_FocusType=Color.FOCUS_Distance,DOF_FocusInnerRadius=2000.0000000,DOF_FocusDistance=1600.0000000,DOF_FocusPosition=(X=0.0000000,Y=0.0000000,Z=0.0000000),DOF_InterpolationDuration=1.0000000,DOF_Autofocus=true,DOF_AutofocusMaxDistance=150.0000000,DOF_AutofocusSpeed=1.0000000,MotionBlur_MaxVelocity=1.0000000,MotionBlur_Amount=0.5000000,MotionBlur_FullMotionBlur=true,MotionBlur_CameraRotationThreshold=45.0000000,MotionBlur_CameraTranslationThreshold=10000.0000000,MotionBlur_InterpolationDuration=1.0000000,Scene_Desaturation=0.0000000,Scene_HighLights=(X=1.0000000,Y=1.0000000,Z=1.0000000),Scene_MidTones=(X=1.0000000,Y=1.0000000,Z=1.0000000),Scene_Shadows=(X=0.0000000,Y=0.0000000,Z=0.0000000),Scene_InterpolationDuration=1.0000000,HazeColor=(X=1.0000000,Y=1.0000000,Z=0.8000000),HazeAngleCurve=5.0000000,HazeAngleStart=0.5000000,HazeDistanceCurve=1.5000000,HazeDistanceDivider=7500.0000000,HazeAngleClampHigh=2.0000000,HazeTotalClampCloseHigh=10.0000000,HazeTotalClampFarHigh=10.0000000,HazeTotalClampFarDistance=1.0000000,HazeMultiplier=1.0000000,HazeTotalClampLow=0.0000000,HazeEnabled=false,HazeSunLocation=(X=0.0000000,Y=0.0000000,Z=0.0000000),Scene_ExposureManual=1.0000000,Scene_ExposureSpeedUp=3.5000000,Scene_ExposureSpeedDown=4.5000000,Scene_ExposureHigh=1.6500000,Scene_ExposureLow=0.8500000,Scene_ExposureReset=true,TdMotionBlurAmount=0.5000000,TdMotionBlurStartPlayerSpeed=400.0000000,TdMotionBlurEnabled=true,TdMotionBlurUseDistance=false,TdMotionBlurUseDirection=true,TdMotionBlurForce=false,TdMotionBlurForcedDirection=(X=0.0000000,Y=0.0000000,Z=0.0000000),TdMotionBlurForcedAmount=0.0000000,TdMotionBlurMask=none,SaturationMask=none,Curves=(Ms=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[1]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[2]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[3]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[4]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[5]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[6]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[7]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[8]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[9]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[10]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[11]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[12]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[13]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[14]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[15]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[1]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[2]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[3]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[4]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[5]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[6]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[7]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[8]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[9]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[10]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[11]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[12]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[13]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[14]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[15]=(X=0.0000000,Y=0.0000000,Z=0.0000000),ControlPointsR=(),ControlPointsG=(),ControlPointsB=(),ControlPointsA=()))
		LastVolumeUsed=none
		BlendStartTime=0.0000000
		LastBlendTime=0.0000000
	}
};

var int ControllerId;
var GameViewportClient ViewportClient;
var Vector2D Origin;
var Vector2D Size;
var const PostProcessChain PlayerPostProcess;
var const array<PostProcessChain> PlayerPostProcessChains;
var private native const Pointer ViewState;
var private native const transient SynchronizedActorVisibilityHistory ActorVisibilityHistory;
var transient Vector LastViewLocation;
var noimport const transient CurrentPostProcessVolumeInfo CurrentPPInfo;
var bool bOverridePostProcessSettings;
var const editconst transient bool bSentSplitJoin;
var PostProcessVolume.PostProcessSettings PostProcessSettingsOverride;
var float PPSettingsOverrideStartBlend;

native final function bool SpawnPlayActor(string URL, out string OutError);

native final function SendSplitJoin();

native final function bool GetActorVisibility(Actor TestActor);

simulated function OverridePostProcessSettings(PostProcessVolume.PostProcessSettings OverrideSettings, float StartBlendTime)
{
	PostProcessSettingsOverride = OverrideSettings;
	bOverridePostProcessSettings = true;
	PPSettingsOverrideStartBlend = StartBlendTime;
}

simulated function UpdateOverridePostProcessSettings(PostProcessVolume.PostProcessSettings OverrideSettings)
{
	PostProcessSettingsOverride = OverrideSettings;
}

simulated function ClearPostProcessSettingsOverride()
{
	bOverridePostProcessSettings = false;
}

final function SetControllerId(int NewControllerId)
{
	local LocalPlayer OtherPlayer;
	local int CurrentControllerId;

	if(ControllerId != NewControllerId)
	{
		if(Actor != none)
		{
			Actor.UnregisterPlayerDataStores();
		}
		CurrentControllerId = ControllerId;
		ControllerId = -1;
		OtherPlayer = ViewportClient.FindPlayerByControllerId(NewControllerId);
		if(OtherPlayer != none)
		{
			OtherPlayer.super(LocalPlayer).SetControllerId(CurrentControllerId);
		}
		ControllerId = NewControllerId;
		if(Actor != none)
		{
			Actor.RegisterPlayerDataStores();
		}
	}
}

native function bool InsertPostProcessingChain(PostProcessChain InChain, int InIndex, bool bInClone);

native function bool RemovePostProcessingChain(int InIndex);

native function bool RemoveAllPostProcessingChains();

native function PostProcessChain GetPostProcessChain(int InIndex);

native function TouchPlayerPostProcessChain();

defaultproperties
{
	CurrentPPInfo=(LastSettings=(bEnableBloom=true,bEnableDOF=false,bEnableMotionBlur=false,bEnableSceneEffect=true,Bloom_Scale=1.0000000,Bloom_InterpolationDuration=1.0000000,DOF_FalloffExponent=4.0000000,DOF_BlurKernelSize=16.0000000,DOF_MaxNearBlurAmount=0.0000000,DOF_MaxFarBlurAmount=0.0000000,DOF_ModulateBlurColor=(R=255,G=255,B=255,A=255),DOF_FocusType=Color.FOCUS_Distance,DOF_FocusInnerRadius=2000.0000000,DOF_FocusDistance=1600.0000000,DOF_FocusPosition=(X=0.0000000,Y=0.0000000,Z=0.0000000),DOF_InterpolationDuration=1.0000000,DOF_Autofocus=true,DOF_AutofocusMaxDistance=150.0000000,DOF_AutofocusSpeed=1.0000000,MotionBlur_MaxVelocity=1.0000000,MotionBlur_Amount=0.5000000,MotionBlur_FullMotionBlur=true,MotionBlur_CameraRotationThreshold=45.0000000,MotionBlur_CameraTranslationThreshold=10000.0000000,MotionBlur_InterpolationDuration=1.0000000,Scene_Desaturation=0.0000000,Scene_HighLights=(X=1.0000000,Y=1.0000000,Z=1.0000000),Scene_MidTones=(X=1.0000000,Y=1.0000000,Z=1.0000000),Scene_Shadows=(X=0.0000000,Y=0.0000000,Z=0.0000000),Scene_InterpolationDuration=1.0000000,HazeColor=(X=1.0000000,Y=1.0000000,Z=0.8000000),HazeAngleCurve=5.0000000,HazeAngleStart=0.5000000,HazeDistanceCurve=1.5000000,HazeDistanceDivider=7500.0000000,HazeAngleClampHigh=2.0000000,HazeTotalClampCloseHigh=10.0000000,HazeTotalClampFarHigh=10.0000000,HazeTotalClampFarDistance=1.0000000,HazeMultiplier=1.0000000,HazeTotalClampLow=0.0000000,HazeEnabled=false,HazeSunLocation=(X=0.0000000,Y=0.0000000,Z=0.0000000),Scene_ExposureManual=1.0000000,Scene_ExposureSpeedUp=3.5000000,Scene_ExposureSpeedDown=4.5000000,Scene_ExposureHigh=1.6500000,Scene_ExposureLow=0.8500000,Scene_ExposureReset=true,TdMotionBlurAmount=0.5000000,TdMotionBlurStartPlayerSpeed=400.0000000,TdMotionBlurEnabled=true,TdMotionBlurUseDistance=false,TdMotionBlurUseDirection=true,TdMotionBlurForce=false,TdMotionBlurForcedDirection=(X=0.0000000,Y=0.0000000,Z=0.0000000),TdMotionBlurForcedAmount=0.0000000,TdMotionBlurMask=none,SaturationMask=none,Curves=(Ms=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[1]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[2]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[3]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[4]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[5]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[6]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[7]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[8]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[9]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[10]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[11]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[12]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[13]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[14]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[15]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[1]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[2]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[3]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[4]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[5]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[6]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[7]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[8]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[9]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[10]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[11]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[12]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[13]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[14]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[15]=(X=0.0000000,Y=0.0000000,Z=0.0000000),ControlPointsR=(),ControlPointsG=(),ControlPointsB=(),ControlPointsA=())),LastVolumeUsed=none,BlendStartTime=0.0000000,LastBlendTime=0.0000000)
	PostProcessSettingsOverride=(bEnableBloom=true,bEnableDOF=false,bEnableMotionBlur=false,bEnableSceneEffect=true,Bloom_Scale=1.0000000,Bloom_InterpolationDuration=1.0000000,DOF_FalloffExponent=4.0000000,DOF_BlurKernelSize=16.0000000,DOF_MaxNearBlurAmount=0.0000000,DOF_MaxFarBlurAmount=0.0000000,DOF_ModulateBlurColor=(R=255,G=255,B=255,A=255),DOF_FocusType=Color.FOCUS_Distance,DOF_FocusInnerRadius=2000.0000000,DOF_FocusDistance=1600.0000000,DOF_FocusPosition=(X=0.0000000,Y=0.0000000,Z=0.0000000),DOF_InterpolationDuration=1.0000000,DOF_Autofocus=true,DOF_AutofocusMaxDistance=150.0000000,DOF_AutofocusSpeed=1.0000000,MotionBlur_MaxVelocity=1.0000000,MotionBlur_Amount=0.5000000,MotionBlur_FullMotionBlur=true,MotionBlur_CameraRotationThreshold=45.0000000,MotionBlur_CameraTranslationThreshold=10000.0000000,MotionBlur_InterpolationDuration=1.0000000,Scene_Desaturation=0.0000000,Scene_HighLights=(X=1.0000000,Y=1.0000000,Z=1.0000000),Scene_MidTones=(X=1.0000000,Y=1.0000000,Z=1.0000000),Scene_Shadows=(X=0.0000000,Y=0.0000000,Z=0.0000000),Scene_InterpolationDuration=1.0000000,HazeColor=(X=1.0000000,Y=1.0000000,Z=0.8000000),HazeAngleCurve=5.0000000,HazeAngleStart=0.5000000,HazeDistanceCurve=1.5000000,HazeDistanceDivider=7500.0000000,HazeAngleClampHigh=2.0000000,HazeTotalClampCloseHigh=10.0000000,HazeTotalClampFarHigh=10.0000000,HazeTotalClampFarDistance=1.0000000,HazeMultiplier=1.0000000,HazeTotalClampLow=0.0000000,HazeEnabled=false,HazeSunLocation=(X=0.0000000,Y=0.0000000,Z=0.0000000),Scene_ExposureManual=1.0000000,Scene_ExposureSpeedUp=3.5000000,Scene_ExposureSpeedDown=4.5000000,Scene_ExposureHigh=1.6500000,Scene_ExposureLow=0.8500000,Scene_ExposureReset=true,TdMotionBlurAmount=0.5000000,TdMotionBlurStartPlayerSpeed=400.0000000,TdMotionBlurEnabled=true,TdMotionBlurUseDistance=false,TdMotionBlurUseDirection=true,TdMotionBlurForce=false,TdMotionBlurForcedDirection=(X=0.0000000,Y=0.0000000,Z=0.0000000),TdMotionBlurForcedAmount=0.0000000,TdMotionBlurMask=none,SaturationMask=none,Curves=(Ms=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[1]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[2]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[3]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[4]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[5]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[6]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[7]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[8]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[9]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[10]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[11]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[12]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[13]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[14]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Ms[15]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[1]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[2]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[3]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[4]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[5]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[6]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[7]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[8]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[9]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[10]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[11]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[12]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[13]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[14]=(X=0.0000000,Y=0.0000000,Z=0.0000000),Bs[15]=(X=0.0000000,Y=0.0000000,Z=0.0000000),ControlPointsR=(),ControlPointsG=(),ControlPointsB=(),ControlPointsA=()))
}
