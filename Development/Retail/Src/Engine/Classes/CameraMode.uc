class CameraMode extends Object
	native(Camera);

simulated function ProcessViewRotation(float DeltaTime, Actor ViewTarget, out Rotator out_ViewRotation, out Rotator out_DeltaRot)
{
}

function bool AllowPawnRotation()
{
	return true;
}
