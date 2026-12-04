class SceneCaptureComponent extends ActorComponent
	native
	abstract
	hidecategories(Object);

enum ESceneCaptureViewMode
{
	SceneCapView_Lit,
	SceneCapView_Unlit,
	SceneCapView_LitNoShadows,
	SceneCapView_Wire
};

var(Capture) bool bEnablePostProcess, bEnableFog;
var bool bSkipUpdateIfOwnerOccluded;
var const native transient bool bNeedsSceneUpdate;
var(Capture) Color ClearColor;
var(Capture) ESceneCaptureViewMode ViewMode;
var(Capture) int SceneLOD;
var(Capture) const float FrameRate;
var(Capture) PostProcessChain PostProcess;
var(Capture) float MaxUpdateDist, MaxStreamingUpdateDist;
var const native transient Pointer CaptureInfo{FCaptureSceneInfo};
var const native transient Pointer ViewState{FSceneViewStateInterface};

native final function SetFrameRate(float NewFrameRate);

defaultproperties
{
	ClearColor=(R=0,G=0,B=0,A=255)
	ViewMode=SceneCapView_LitNoShadows
	FrameRate=30.0
}
