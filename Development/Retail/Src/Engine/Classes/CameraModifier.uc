class CameraModifier extends Object
	native(Camera);

var protected bool bDisabled;
var bool bPendingDisable;
var(Debug) bool bDebug;
var Camera CameraOwner;

function Init();

function bool ModifyCamera(Camera Camera, float DeltaTime, out TPOV OutPOV)
{
	return false;
}

function bool AddCameraModifier(Camera Camera)
{
	CameraOwner = Camera;
	Camera.ModifierList[Camera.ModifierList.Length] = self;
	return true;
}

function bool RemoveCameraModifier(Camera Camera)
{
	local int ModifierIdx;
	for (ModifierIdx = 0; ModifierIdx < Camera.ModifierList.Length; ++ModifierIdx)
	{
		if (Camera.ModifierList[ModifierIdx] == self)
		{
			Camera.ModifierList.Remove(ModifierIdx, 1);
			return true;
		}
	}
	return false;
}

function bool IsDisabled() const
{
	return bDisabled;
}

function DisableModifier()
{
	bDisabled = true;
	bPendingDisable = false;
}

function EnableModifier()
{
	bDisabled = false;
	bPendingDisable = false;
}

function ToggleModifier()
{
	if (bDisabled)
	{
		EnableModifier();
	}
	else
	{
		DisableModifier();
	}
}

simulated function bool ProcessViewRotation(Actor ViewTarget, float DeltaTime, out Rotator out_ViewRotation, out Rotator out_DeltaRot)
{
	return false;
}
