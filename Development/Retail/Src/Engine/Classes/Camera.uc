// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class Camera extends Actor
	notplaceable
	native(Camera)
	dependson(EngineBaseTypes, PostProcessVolume);

struct native TCameraCache
{
	var float TimeStamp;
	var TPOV POV;
};

struct native TViewTarget
{
	var Actor Target;
	var Controller Controller;
	var TPOV POV;
	var float AspectRatio;
	var PlayerReplicationInfo PRI;
};

enum EViewTargetBlendFunction
{
	VTBlend_Linear,
	VTBlend_Cubic,
	VTBlend_EaseIn,
	VTBlend_EaseOut,
	VTBlend_EaseInOut
};

struct native ViewTargetTransitionParams
{
	var float BlendTime;
	var EViewTargetBlendFunction BlendFunction;
	var float BlendExp;

	structdefaultproperties
	{
		BlendFunction=VTBlend_Cubic
		BlendExp=2.f
	}
};

var PlayerController PCOwner;
var name CameraStyle;
var float DefaultFOV;
var bool bLockedFOV;
var bool bConstrainAspectRatio;
var bool bEnableFading;
var bool bCamOverridePostProcess;
var bool bEnableColorScaling;
var bool bEnableColorScaleInterp;
var float LockedFOV;
var float ConstrainedAspectRatio;
var float DefaultAspectRatio;
var color FadeColor;
var float FadeAmount;
var PostProcessSettings CamPostProcessSettings;
var vector ColorScale;
var vector DesiredColorScale;
var vector OriginalColorScale;
var float ColorScaleInterpDuration;
var float ColorScaleInterpStartTime;
var TCameraCache CameraCache;
var TViewTarget ViewTarget;
var TViewTarget PendingViewTarget;
var float BlendTimeToGo;
var ViewTargetTransitionParams BlendParams;
var array<CameraModifier> ModifierList;
var float FreeCamDistance;
var vector FreeCamOffset;

cpptext
{
	virtual void ModifyPostProcessSettings(FPostProcessSettings& PPSettings) const;
	void AssignViewTarget(AActor* NewTarget, FTViewTarget& VT, FViewTargetTransitionParams TransitionParams=FViewTargetTransitionParams(EC_EventParm));
	AActor* GetViewTarget();
	virtual UBOOL PlayerControlled();
}

function InitializeFor(PlayerController PC)
{
	CameraCache.POV.FOV = DefaultFOV;
	PCOwner = PC;
	SetViewTarget(PC.ViewTarget);
	SetDesiredColorScale(WorldInfo.DefaultColorScale, 5.f);
	UpdateCamera(0.f);
}

function float GetFOVAngle()
{
	return bLockedFOV ? LockedFOV : CameraCache.POV.FOV;
}

function SetFOV(float NewFOV)
{
	if (NewFOV < 1.f || NewFOV > 170.f)
	{
		bLockedFOV = FALSE;
		return;
	}
	bLockedFOV = TRUE;
	LockedFOV = NewFOV;
}

final function GetCameraViewPoint(out vector OutCamLoc, out rotator OutCamRot)
{
	OutCamLoc = CameraCache.POV.Location;
	OutCamRot = CameraCache.POV.Rotation;
}

simulated function SetDesiredColorScale(vector NewColorScale, float InterpTime)
{
	if (!bEnableColorScaling)
	{
		bEnableColorScaling = TRUE;
		ColorScale = vect(1,1,1);
	}
	if (NewColorScale != ColorScale)
	{
		OriginalColorScale = ColorScale;
		DesiredColorScale = NewColorScale;
		ColorScaleInterpStartTime = WorldInfo.TimeSeconds;
		ColorScaleInterpDuration = InterpTime;
		bEnableColorScaleInterp = TRUE;
	}
}

simulated event UpdateCamera(float DeltaTime)
{
	local TPOV NewPOV;
	local float DurationPct, BlendPct;

	if (bEnableColorScaleInterp)
	{
		BlendPct = FClamp(TimeSince(ColorScaleInterpStartTime) / ColorScaleInterpDuration, 0.f, 1.f);
		ColorScale = VLerp(OriginalColorScale, DesiredColorScale, BlendPct);
		if (BlendPct == 1.f)
		{
			bEnableColorScaleInterp = FALSE;
		}
	}

	bConstrainAspectRatio = TRUE;
	bCamOverridePostProcess = FALSE;
	CheckViewTarget(ViewTarget);
	UpdateViewTarget(ViewTarget, DeltaTime);
	NewPOV = ViewTarget.POV;
	ConstrainedAspectRatio = 1.7778;

	if (PendingViewTarget.Target != None)
	{
		BlendTimeToGo -= DeltaTime;
		CheckViewTarget(PendingViewTarget);
		UpdateViewTarget(PendingViewTarget, DeltaTime);

		if (BlendTimeToGo > 0.f)
		{
			DurationPct = 1.f - BlendTimeToGo / BlendParams.BlendTime;
			switch (BlendParams.BlendFunction)
			{
			case VTBlend_Linear:
				BlendPct = Lerp(0.f, 1.f, DurationPct);
				break;
			case VTBlend_Cubic:
				BlendPct = FCubicInterp(0.f, 0.f, 1.f, 0.f, DurationPct);
				break;
			case VTBlend_EaseIn:
				BlendPct = FInterpEaseIn(0.f, 1.f, DurationPct, BlendParams.BlendExp);
				break;
			case VTBlend_EaseOut:
				BlendPct = FInterpEaseOut(0.f, 1.f, DurationPct, BlendParams.BlendExp);
				break;
			case VTBlend_EaseInOut:
				BlendPct = FInterpEaseInOut(0.f, 1.f, DurationPct, BlendParams.BlendExp);
				break;
			}
			NewPOV = BlendViewTargets(ViewTarget, PendingViewTarget, BlendPct);
			ConstrainedAspectRatio = Lerp(ViewTarget.AspectRatio, PendingViewTarget.AspectRatio, BlendPct);
		}
		else
		{
			ViewTarget = PendingViewTarget;
			PendingViewTarget.Target = None;
			PendingViewTarget.Controller = None;
			BlendTimeToGo = 0.f;
			NewPOV = PendingViewTarget.POV;
			ConstrainedAspectRatio = PendingViewTarget.AspectRatio;
		}
	}
	FillCameraCache(NewPOV);
}

final function TPOV BlendViewTargets(out TViewTarget A, out TViewTarget B, float Alpha)
{
	local TPOV POV;

	POV.Location = VLerp(A.POV.Location, B.POV.Location, Alpha);
	POV.FOV = Lerp(A.POV.FOV, B.POV.FOV, Alpha);
	POV.Rotation = RLerp(A.POV.Rotation, B.POV.Rotation, Alpha, TRUE);
	return POV;
}

final function FillCameraCache(out TPOV NewPOV)
{
	CameraCache.TimeStamp = WorldInfo.TimeSeconds;
	CameraCache.POV = NewPOV;
}

native function CheckViewTarget(out TViewTarget VT);
final native function SetViewTarget(Actor NewViewTarget, optional ViewTargetTransitionParams TransitionParams);

function UpdateViewTarget(out TViewTarget OutVT, float DeltaTime)
{
	local vector Loc, Pos, HitLocation, HitNormal;
	local rotator Rot;
	local Actor HitActor;
	local CameraActor CamActor;
	local bool bDoNotApplyModifiers;
	local TPOV OriginalPOV;

	OriginalPOV = OutVT.POV;
	OutVT.POV.FOV = DefaultFOV;
	CamActor = CameraActor(OutVT.Target);

	if (CamActor != None)
	{
		CamActor.GetCameraView(DeltaTime, OutVT.POV);
		bConstrainAspectRatio = bConstrainAspectRatio || CamActor.bConstrainAspectRatio;
		OutVT.AspectRatio = CamActor.AspectRatio;
		bCamOverridePostProcess = CamActor.bCamOverridePostProcess;
		CamPostProcessSettings = CamActor.CamOverridePostProcess;
	}
	else if (Pawn(OutVT.Target) == None || !Pawn(OutVT.Target).CalcCamera(DeltaTime, OutVT.POV.Location, OutVT.POV.Rotation, OutVT.POV.FOV))
	{
		bDoNotApplyModifiers = TRUE;
		switch (CameraStyle)
		{
		case 'Fixed':
			OutVT.POV = OriginalPOV;
			break;
		case 'ThirdPerson':
		case 'FreeCam':
			Loc = OutVT.Target.Location;
			Rot = OutVT.Target.Rotation;
			if (CameraStyle == 'FreeCam')
			{
				Rot = PCOwner.Rotation;
			}
			Loc += FreeCamOffset >> Rot;
			Pos = Loc - vector(Rot) * FreeCamDistance;
			HitActor = Trace(HitLocation, HitNormal, Pos, Loc, FALSE, vect(12,12,12));
			OutVT.POV.Location = HitActor == None ? Pos : HitLocation;
			OutVT.POV.Rotation = Rot;
			break;
		case 'FirstPerson':
		default:
			OutVT.Target.GetActorEyesViewPoint(OutVT.POV.Location, OutVT.POV.Rotation);
			break;
		}
	}

	if (!bDoNotApplyModifiers)
	{
		ApplyCameraModifiers(DeltaTime, OutVT.POV);
	}
}

function ProcessViewRotation(float DeltaTime, out rotator OutViewRotation, out rotator OutDeltaRot)
{
	local int Index;
	for (Index = 0; Index < ModifierList.Length; ++Index)
	{
		if (ModifierList[Index] != None &&
			ModifierList[Index].ProcessViewRotation(ViewTarget.Target, DeltaTime, OutViewRotation, OutDeltaRot))
		{
			break;
		}
	}
}

event ApplyCameraModifiers(float DeltaTime, out TPOV OutPOV)
{
	local int Index;
	for (Index = 0; Index < ModifierList.Length; ++Index)
	{
		if (ModifierList[Index] != None && !ModifierList[Index].IsDisabled() &&
			ModifierList[Index].ModifyCamera(self, DeltaTime, OutPOV))
		{
			break;
		}
	}
}

function bool AllowPawnRotation()
{
	return TRUE;
}

simulated function DisplayDebug(HUD HUD, out float out_YL, out float out_YPos)
{
	local vector EyesLoc;
	local rotator EyesRot;
	local Canvas Canvas;

	Canvas = HUD.Canvas;
	Canvas.SetDrawColor(255, 255, 255);
	Canvas.DrawText("	Camera Style:" $ CameraStyle @ "main ViewTarget:" $ ViewTarget.Target);
	out_YPos += out_YL;
	Canvas.SetPos(4.f, out_YPos);
	Canvas.DrawText("   CamLoc:" $ CameraCache.POV.Location @ "CamRot:" $ CameraCache.POV.Rotation @ "FOV:" $ CameraCache.POV.FOV);
	out_YPos += out_YL;
	Canvas.SetPos(4.f, out_YPos);
	Canvas.DrawText("   AspectRatio:" $ ConstrainedAspectRatio);
	out_YPos += out_YL;
	Canvas.SetPos(4.f, out_YPos);
	if (ViewTarget.Target != None)
	{
		ViewTarget.Target.GetActorEyesViewPoint(EyesLoc, EyesRot);
		Canvas.DrawText("   EyesLoc:" $ EyesLoc @ "EyesRot:" $ EyesRot);
		out_YPos += out_YL;
		Canvas.SetPos(4.f, out_YPos);
	}
}

defaultproperties
{
	DefaultFOV=90.f
	DefaultAspectRatio=1.3333334
	FreeCamDistance=256.f
	bHidden=TRUE
}
