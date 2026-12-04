class PostProcessEffect extends Object
	native
	hidecategories(Object)
	dependson(Scene);

var() bool bShowInEditor;
var() bool bShowInGame;
var() bool bUseWorldSettings;
var bool bAffectsLightingOnly;
var() name EffectName;
var int NodePosY;
var int NodePosX;
var int DrawWidth;
var int DrawHeight;
var int OutDrawY;
var int InDrawY;
var() Scene.ESceneDepthPriorityGroup SceneDPG;

cpptext
{
	virtual FPostProcessSceneProxy* CreateSceneProxy(const FPostProcessSettings* WorldSettings);
	virtual UBOOL IsShown(const FSceneView* View) const;
}

defaultproperties
{
	bShowInEditor=True
	bShowInGame=True
	SceneDPG=SDPG_PostProcess
}
