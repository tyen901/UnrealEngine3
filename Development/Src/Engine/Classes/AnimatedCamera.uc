class AnimatedCamera extends Camera
	native(Camera);

const MAX_ACTIVE_CAMERA_ANIMS = 8;

var CameraAnimInst AnimInstPool[MAX_ACTIVE_CAMERA_ANIMS];
var array<CameraAnimInst> ActiveAnims;
var array<CameraAnimInst> FreeAnims;
var transient DynamicCameraActor AnimCameraActor;
var transient DynamicCameraActor AccumulatorCameraActor;

function PostBeginPlay()
{
	local int Index;

	Super(Actor).PostBeginPlay();
	for (Index = 0; Index < MAX_ACTIVE_CAMERA_ANIMS; ++Index)
	{
		AnimInstPool[Index] = new(self) class'CameraAnimInst';
		FreeAnims[Index] = AnimInstPool[Index];
	}
	AnimCameraActor = Spawn(class'DynamicCameraActor', self,,,,, TRUE);
	AccumulatorCameraActor = Spawn(class'DynamicCameraActor', self,,,,, TRUE);
}

event Destroyed()
{
	AnimCameraActor.Destroy();
	AccumulatorCameraActor.Destroy();
}

event ApplyCameraModifiers(float DeltaTime, out TPOV OutPOV)
{
	Super.ApplyCameraModifiers(DeltaTime, OutPOV);
	ApplyCameraModifiersNative(DeltaTime, OutPOV);
}

private final simulated native function ApplyCameraModifiersNative(float DeltaTime, out TPOV OutPOV);

simulated native function bool PlayCameraAnim(CameraAnim Anim, optional float Rate=1.f, optional float Scale=1.f, optional float BlendInTime, optional float BlendOutTime, optional bool bLoop, optional bool bRandomStartTime, optional float Duration);
simulated native function StopCameraAnim(CameraAnim Anim, optional bool bImmediate);
