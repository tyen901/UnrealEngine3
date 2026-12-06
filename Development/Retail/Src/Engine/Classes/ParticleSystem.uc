class ParticleSystem extends Object
	native
	hidecategories(Object);

enum EParticleSystemUpdateMode
{
	EPSUM_RealTime,
	EPSUM_FixedTime
};

enum ParticleSystemLODMethod
{
	PARTICLESYSTEMLODMETHOD_Automatic,
	PARTICLESYSTEMLODMETHOD_DirectSet
};

var() ParticleSystem.EParticleSystemUpdateMode SystemUpdateMode;
var(LOD) ParticleSystem.ParticleSystemLODMethod LODMethod;
var() float UpdateTime_FPS;
var float UpdateTime_Delta;
var() float WarmupTime;
var export editinline array<export editinline ParticleEmitter> Emitters;
var export editinline transient ParticleSystemComponent PreviewComponent;
var Rotator ThumbnailAngle;
var float ThumbnailDistance;
var(Thumbnail) float ThumbnailWarmup;
var bool bLit;
var bool bRegenerateLODDuplicate;
var(Bounds) bool bUseFixedRelativeBoundingBox;
var bool bShouldResetPeakCounts;
var transient bool bHasPhysics;
var(Thumbnail) bool bUseRealtimeThumbnail;
var bool ThumbnailImageOutOfDate;
var export InterpCurveEdSetup CurveEdSetup;
var(LOD) float LODDistanceCheckTime;
var(LOD) editfixedsize array<float> LODDistances;
var int EditorLODSetting;
var(Bounds) Box FixedRelativeBoundingBox;
var() float SecondsBeforeInactive;
var string FloorMesh;
var Vector FloorPosition;
var Rotator FloorRotation;
var float FloorScale;
var Vector FloorScale3D;
var Texture2D ThumbnailImage;

native function ParticleSystem.ParticleSystemLODMethod GetCurrentLODMethod();

native function int GetLODLevelCount();

native function float GetLODDistance(int LODLevelIndex);

native function SetCurrentLODMethod(ParticleSystem.ParticleSystemLODMethod InMethod);

native function bool SetLODDistance(int LODLevelIndex, float InDistance);

defaultproperties
{
	UpdateTime_FPS=60.0000000
	UpdateTime_Delta=1.0000000
	ThumbnailDistance=200.0000000
	ThumbnailWarmup=1.0000000
	bLit=true
	ThumbnailImageOutOfDate=true
	LODDistanceCheckTime=5.0000000
	FixedRelativeBoundingBox=(Min=(X=-1.0000000,Y=-1.0000000,Z=-1.0000000),Max=(X=1.0000000,Y=1.0000000,Z=1.0000000),IsValid=0)
	FloorMesh="EditorMeshes.AnimTreeEd_PreviewFloor"
	FloorScale=1.0000000
	FloorScale3D=(X=1.0000000,Y=1.0000000,Z=1.0000000)
}
